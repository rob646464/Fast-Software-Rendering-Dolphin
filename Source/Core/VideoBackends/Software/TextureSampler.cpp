// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/TextureSampler.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>
#include <numeric>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Common/CPUDetect.h"
#include "Common/CommonTypes.h"
#include "Common/Inline.h"
#include "Common/Intrinsics.h"
#include "Common/MsgHandler.h"
#include "Common/SpanUtils.h"
#include "Common/Swap.h"
#include "Core/DSPEmulator.h"
#include "Core/HW/DSP.h"
#include "Core/HW/Memmap.h"
#include "Core/System.h"

#include "Common/Assert.h"
#include "VideoBackends/Software/BatchState.h"
#include "VideoBackends/Software/Rasterizer.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/Fifo.h"
#include "VideoCommon/LookUpTables.h"
#include "VideoCommon/TextureDecoder.h"
#include "VideoCommon/TextureDecoder_Util.h"

#define XXH_STATIC_LINKING_ONLY
#include <xxhash.h>
#if defined(_M_X86_64)
// Use the fastest XXH3 implementation for this CPU (same hashes).
#include <xxh_x86dispatch.h>
#endif

#define ALLOW_MIPMAP 1

namespace TextureSampler
{
static DOLPHIN_FORCE_INLINE void WrapCoord(int* coordp, WrapMode wrap_mode, int image_size)
{
  int coord = *coordp;
  switch (wrap_mode)
  {
  case WrapMode::Clamp:
    coord = std::clamp(coord, 0, image_size - 1);
    break;
  case WrapMode::Repeat:
    // Per YAGCD's info on TX_SETMODE1_I0 (et al.), mirror "requires the texture size to be a power
    // of two. (wrapping is implemented by a logical AND (SIZE-1))".  So though this doesn't wrap
    // nicely for non-power-of-2 sizes, that's how hardware does it.
    coord = coord & (image_size - 1);
    break;
  case WrapMode::Mirror:
  {
    // YAGCD doesn't mention this, but this seems to be the check used to implement mirroring.
    // With power-of-2 sizes, this correctly checks if it's an even-numbered repeat or an
    // odd-numbered one, and thus can decide whether to reflect.  It fails in unusual ways
    // with non-power-of-2 sizes, but seems to match what happens on actual hardware.
    if ((coord & image_size) != 0)
      coord = ~coord;
    coord = coord & (image_size - 1);
    break;
  }
  default:
    // Hardware testing indicates that wrap_mode set to 3 behaves the same as clamp.
    PanicAlertFmt("Invalid wrap mode: {}", wrap_mode);
    coord = std::clamp(coord, 0, image_size - 1);
    break;
  }
  *coordp = coord;
}

static inline void SetTexel(const u8* inTexel, u32* outTexel, u32 fract)
{
  outTexel[0] = inTexel[0] * fract;
  outTexel[1] = inTexel[1] * fract;
  outTexel[2] = inTexel[2] * fract;
  outTexel[3] = inTexel[3] * fract;
}

static inline void AddTexel(const u8* inTexel, u32* outTexel, u32 fract)
{
  outTexel[0] += inTexel[0] * fract;
  outTexel[1] += inTexel[1] * fract;
  outTexel[2] += inTexel[2] * fract;
  outTexel[3] += inTexel[3] * fract;
}

void Sample(const BatchState& state, s32 s, s32 t, s32 lod, bool linear, u8 texmap, u8* sample)
{
  int baseMip = 0;
  bool mipLinear = false;

#if (ALLOW_MIPMAP)
  const auto& texUnit = state.bp.tex.GetUnit(texmap);
  const TexMode0& tm0 = texUnit.texMode0;

  const s32 lodFract = lod & 0xf;

  if (lod > 0 && tm0.mipmap_filter != MipMode::None)
  {
    // use mipmap
    baseMip = lod >> 4;
    mipLinear = (lodFract && tm0.mipmap_filter == MipMode::Linear);

    // if using nearest mip filter and lodFract >= 0.5 round up to next mip
    if (tm0.mipmap_filter == MipMode::Point && lodFract >= 8)
      baseMip++;
  }

  if (mipLinear)
  {
    u8 sampledTex[4];
    u32 texel[4];

    SampleMip(state, s, t, baseMip, linear, texmap, sampledTex);
    SetTexel(sampledTex, texel, (16 - lodFract));

    SampleMip(state, s, t, baseMip + 1, linear, texmap, sampledTex);
    AddTexel(sampledTex, texel, lodFract);

    sample[0] = (u8)(texel[0] >> 4);
    sample[1] = (u8)(texel[1] >> 4);
    sample[2] = (u8)(texel[2] >> 4);
    sample[3] = (u8)(texel[3] >> 4);
  }
  else
#endif
  {
    SampleMip(state, s, t, baseMip, linear, texmap, sample);
  }
}

namespace
{
// Where the texels of a given mip level of a texture come from, exactly as seen by the sampler.
struct LevelSource
{
  TextureFormat texfmt;
  TLUTFormat tlutfmt;
  bool rgba8_from_tmem;
  int image_width_minus_1;
  int image_height_minus_1;
  std::span<const u8> image_src;
  std::span<const u8> image_src_odd;
  std::span<const u8> tlut;
};

LevelSource GetLevelSource(const BPMemory& bp, u8 texmap, s32 mip)
{
  const auto& texUnit = bp.tex.GetUnit(texmap);
  const TexImage0& ti0 = texUnit.texImage0;
  const TexTLUT& texTlut = texUnit.texTlut;

  LevelSource src;
  src.texfmt = ti0.format;
  src.tlutfmt = texTlut.tlut_format;
  src.rgba8_from_tmem =
      src.texfmt == TextureFormat::RGBA8 && texUnit.texImage1.cache_manually_managed;

  if (texUnit.texImage1.cache_manually_managed)
  {
    src.image_src = TexDecoder_GetTmemSpan(texUnit.texImage1.tmem_even * TMEM_LINE_SIZE);
    if (src.texfmt == TextureFormat::RGBA8)
      src.image_src_odd = TexDecoder_GetTmemSpan(texUnit.texImage2.tmem_odd * TMEM_LINE_SIZE);
  }
  else
  {
    auto& system = Core::System::GetInstance();
    auto& memory = system.GetMemory();

    const u32 imageBase = texUnit.texImage3.image_base << 5;
    src.image_src = memory.GetSpanForAddress(imageBase);
  }

  src.image_width_minus_1 = ti0.width;
  src.image_height_minus_1 = ti0.height;

  const int tlutAddress = texTlut.tmem_offset << 9;
  src.tlut = TexDecoder_GetTmemSpan(tlutAddress);

  // reduce sample location and texture size to mip level
  // move texture pointer to mip location
  if (mip)
  {
    int mipWidth = src.image_width_minus_1 + 1;
    int mipHeight = src.image_height_minus_1 + 1;

    const int fmtWidth = TexDecoder_GetBlockWidthInTexels(src.texfmt);
    const int fmtHeight = TexDecoder_GetBlockHeightInTexels(src.texfmt);
    const int fmtDepth = TexDecoder_GetTexelSizeInNibbles(src.texfmt);

    src.image_width_minus_1 >>= mip;
    src.image_height_minus_1 >>= mip;

    while (mip)
    {
      mipWidth = std::max(mipWidth, fmtWidth);
      mipHeight = std::max(mipHeight, fmtHeight);
      const u32 size = (mipWidth * mipHeight * fmtDepth) >> 1;

      src.image_src = Common::SafeSubspan(src.image_src, size);
      mipWidth >>= 1;
      mipHeight >>= 1;
      mip--;
    }
  }

  return src;
}

inline void DecodeTexel(const LevelSource& src, int s, int t, u8* texel)
{
  if (!src.rgba8_from_tmem)
  {
    TexDecoder_DecodeTexel(texel, src.image_src, s, t, src.image_width_minus_1, src.texfmt,
                           src.tlut, src.tlutfmt);
  }
  else
  {
    TexDecoder_DecodeTexelRGBA8FromTmem(texel, src.image_src, src.image_src_odd, s, t,
                                        src.image_width_minus_1);
  }
}

// Decoded textures, in the spirit of PCSX2's GSTextureCacheSW. Instead of decoding up to 8 texels
// for every sample, each mip level that is sampled during a batch is decoded once (to exactly
// what the per-texel decoder gives) into a linear array of texels.
//
// Entries are keyed by a hash of every byte that the decoder could read for that level (texture
// data and palette), along with all other decoding parameters, so a texture whose contents change
// in memory is simply treated as a new texture.

struct LevelKey
{
  XXH128_hash_t hash;
  bool operator==(const LevelKey& other) const
  {
    return hash.low64 == other.hash.low64 && hash.high64 == other.hash.high64;
  }
};

struct LevelKeyHasher
{
  size_t operator()(const LevelKey& key) const { return static_cast<size_t>(key.hash.low64); }
};

// The cache normally holds up to TRIM_CACHE_BYTES of texels: Trim evicts the least recently used
// levels beyond that wherever the rasterizer is idle anyway. Only if a game decodes so much
// between two such points that the cache reaches MAX_CACHE_BYTES is it worth making the
// rasterizer idle just to evict (NeedsEviction).
constexpr size_t TRIM_CACHE_BYTES = 256 * 1024 * 1024;
constexpr size_t MAX_CACHE_BYTES = 320 * 1024 * 1024;

// Buffers of at least POOL_MIN_BYTES are kept for reuse when their level is evicted (up to
// MAX_POOL_FREE_BYTES of them): a new block that big comes straight from the OS, which zeroes
// each of its pages when it's first touched, and games that sample EFB copies decode megabytes
// of new levels per frame (every copy is a new texture).
constexpr size_t POOL_MIN_BYTES = 64 * 1024;
constexpr size_t MAX_POOL_FREE_BYTES = 64 * 1024 * 1024;

std::mutex s_cache_mutex;

// Everything below is only used with s_cache_mutex held, unless noted.
struct FreeTexels
{
  u32* texels;
  size_t bytes;
};
std::vector<FreeTexels> s_free_texels;  // least recently freed first
size_t s_free_texels_bytes = 0;

// Returns an uninitialized buffer.
u32* AllocateTexels(size_t bytes)
{
  if (bytes >= POOL_MIN_BYTES)
  {
    for (size_t i = s_free_texels.size(); i-- > 0;)
    {
      if (s_free_texels[i].bytes != bytes)
        continue;
      u32* const texels = s_free_texels[i].texels;
      s_free_texels.erase(s_free_texels.begin() + i);
      s_free_texels_bytes -= bytes;
      return texels;
    }
  }
  return static_cast<u32*>(::operator new(bytes, std::align_val_t(64)));
}

void DeleteTexels(u32* texels)
{
  ::operator delete(texels, std::align_val_t(64));
}

void FreeTexelsBuffer(u32* texels, size_t bytes)
{
  if (bytes < POOL_MIN_BYTES || bytes > MAX_POOL_FREE_BYTES)
  {
    DeleteTexels(texels);
    return;
  }
  s_free_texels.push_back({texels, bytes});
  s_free_texels_bytes += bytes;
  size_t dropped = 0;
  while (s_free_texels_bytes > MAX_POOL_FREE_BYTES)
  {
    s_free_texels_bytes -= s_free_texels[dropped].bytes;
    DeleteTexels(s_free_texels[dropped].texels);
    dropped++;
  }
  s_free_texels.erase(s_free_texels.begin(), s_free_texels.begin() + dropped);
}

struct alignas(64) CacheEntry
{
  CacheEntry() = default;
  CacheEntry(const CacheEntry&) = delete;
  CacheEntry& operator=(const CacheEntry&) = delete;
  ~CacheEntry()
  {
    if (level.texels)
      FreeTexelsBuffer(const_cast<u32*>(level.texels), bytes);
  }

  // Read by the rasterizer threads (without the mutex); not written once the entry is in use.
  DecodedLevel level{};
  // The bookkeeping is on a cache line of its own: it's written for every batch that uses the
  // level, which would otherwise slow down every thread sampling it.
  alignas(64) u64 last_used_batch = 0;
  // Entries form a list from the least to the most recently used.
  CacheEntry* lru_prev = nullptr;
  CacheEntry* lru_next = nullptr;
  const LevelKey* key = nullptr;  // the cache's own copy
  size_t bytes = 0;
};

std::unordered_map<LevelKey, CacheEntry, LevelKeyHasher> s_cache;
CacheEntry* s_lru_head = nullptr;
CacheEntry* s_lru_tail = nullptr;
// Written with the mutex held, read without it on the GPU thread.
std::atomic<size_t> s_cache_bytes{0};
u64 s_batch_counter = 0;

void LruRemove(CacheEntry& entry)
{
  (entry.lru_prev ? entry.lru_prev->lru_next : s_lru_head) = entry.lru_next;
  (entry.lru_next ? entry.lru_next->lru_prev : s_lru_tail) = entry.lru_prev;
  entry.lru_prev = entry.lru_next = nullptr;
}

void LruPushBack(CacheEntry& entry)
{
  entry.lru_prev = s_lru_tail;
  entry.lru_next = nullptr;
  (s_lru_tail ? s_lru_tail->lru_next : s_lru_head) = &entry;
  s_lru_tail = &entry;
}

void EvictTo(size_t target)
{
  while (s_lru_head && s_cache_bytes.load(std::memory_order_relaxed) > target)
  {
    CacheEntry& entry = *s_lru_head;
    LruRemove(entry);
    s_cache_bytes.fetch_sub(entry.bytes, std::memory_order_relaxed);
    // A copy, as the key itself goes away with the entry (whose buffer is kept for reuse).
    const LevelKey key = *entry.key;
    s_cache.erase(key);
  }
}

// DOLPHIN_SW_TEXDEC, for testing the decoders below: "0" decodes every level with the per-texel
// decoder, "check" also does that for the levels that didn't need it and reports the ones that
// come out different in the file named by DOLPHIN_SW_TEXDEC_LOG (the per-texel result is the
// one used), "poison" fills buffers with garbage before they're decoded.
enum class TexDecMode
{
  Fast,
  PerTexel,
  Check,
  Poison,
};

TexDecMode GetTexDecMode()
{
  static const TexDecMode mode = [] {
    const char* env = std::getenv("DOLPHIN_SW_TEXDEC");
    const std::string_view value = env ? env : "";
    if (value == "0")
      return TexDecMode::PerTexel;
    if (value == "check")
      return TexDecMode::Check;
    if (value == "poison")
      return TexDecMode::Poison;
    return TexDecMode::Fast;
  }();
  return mode;
}

// The size of an image in the given format, rounded up to whole blocks. The per-texel decoder
// never reads beyond this (see TextureDecoderReadBoundsTest).
size_t GetSizeInWholeBlocks(int width, int height, TextureFormat format)
{
  const int block_width = TexDecoder_GetBlockWidthInTexels(format);
  const int block_height = TexDecoder_GetBlockHeightInTexels(format);
  const size_t padded_width = size_t((width + block_width - 1) / block_width) * block_width;
  const size_t padded_height = size_t((height + block_height - 1) / block_height) * block_height;
  return padded_width * padded_height * TexDecoder_GetTexelSizeInNibbles(format) / 2;
}

size_t GetReadableSize(std::span<const u8> span, size_t size)
{
  return std::min(span.size(), size);
}

// Everything that the decoder depends on besides the bytes it reads (hashed along with them).
struct HashedParams
{
  u32 texfmt;
  u32 tlutfmt;
  u32 rgba8_from_tmem;
  s32 width_minus_1;
  s32 height_minus_1;
  u32 image_size;
  u32 image_odd_size;
  u32 tlut_size;
};

// Hashes an image span for the cache key. Large images (such as full-screen EFB copies that some
// games sample in every batch) are hashed in chunks on the helper threads, and the key is then
// the hash of the chunk hashes. Either way the key only identifies the bytes, so the decoded
// level is the same.
XXH128_hash_t HashImage(std::span<const u8> image, bool on_gpu_thread)
{
  constexpr size_t CHUNK_SIZE = 64 * 1024;
  constexpr size_t MAX_CHUNKS = 64;
  if (!on_gpu_thread || image.size() < 8 * CHUNK_SIZE || !Rasterizer::HasChunkHelpers())
    return XXH3_128bits(image.data(), image.size());

  const size_t chunk_size = std::max(CHUNK_SIZE, (image.size() + MAX_CHUNKS - 1) / MAX_CHUNKS);
  const u32 num_chunks = static_cast<u32>((image.size() + chunk_size - 1) / chunk_size);
  std::array<XXH128_hash_t, MAX_CHUNKS> chunk_hashes;
  const auto hash_chunk = [&](u32 chunk) {
    const size_t first = size_t(chunk) * chunk_size;
    chunk_hashes[chunk] =
        XXH3_128bits(image.data() + first, std::min(chunk_size, image.size() - first));
  };
  if (Rasterizer::StartChunks(hash_chunk, num_chunks))
  {
    Rasterizer::FinishChunks();
  }
  else
  {
    for (u32 chunk = 0; chunk < num_chunks; chunk++)
      hash_chunk(chunk);
  }
  return XXH3_128bits(chunk_hashes.data(), num_chunks * sizeof(XXH128_hash_t));
}

// The hash of an image span in RAM, remembered on the GPU thread within one GPU time slice for as
// long as no EFB copy happens (see Fifo::g_ram_epoch): RAM can't change in between, so neither can
// the hash. Not for spans in TMEM (which loads change), nor when RAM may change on another thread
// meanwhile (DSP LLE, which may run on its own thread, and Wii devices).
struct ImageHashMemo
{
  const u8* data = nullptr;
  size_t size = 0;
  u64 epoch = 0;
  XXH128_hash_t hash{};
};
std::array<ImageHashMemo, 64> s_image_hash_memo{};

XXH128_hash_t HashImageOnGpuThread(std::span<const u8> image)
{
  const u8* const tmem = s_tex_mem.data();
  if (Fifo::g_gpu_slice_depth == 0 || image.empty() ||
      (image.data() >= tmem && image.data() < tmem + s_tex_mem.size()))
  {
    return HashImage(image, true);
  }
  auto& system = Core::System::GetInstance();
  if (system.IsWii() || system.GetDSP().GetDSPEmulator()->IsLLE())
    return HashImage(image, true);

  const uintptr_t p = reinterpret_cast<uintptr_t>(image.data());
  ImageHashMemo& memo = s_image_hash_memo[((p >> 5) ^ (p >> 11) ^ image.size()) %
                                          s_image_hash_memo.size()];
  if (memo.epoch == Fifo::g_ram_epoch && memo.data == image.data() && memo.size == image.size())
  {
    return memo.hash;
  }
  memo.hash = HashImage(image, true);
  memo.data = image.data();
  memo.size = image.size();
  memo.epoch = Fifo::g_ram_epoch;
  return memo.hash;
}

enum class DecodePath
{
  PerTexel,
  Blocks,
  Cmpr,
};

// The per-texel decoder defines what a level decodes to, but going through it for every texel is
// slow. Other decoders may be used where they give exactly the same texels:
// - Blocks: the whole-texture decoders of VideoCommon (the SSSE3 ones). They do the same
//   arithmetic on the same bytes for these formats, but read whole blocks without checking that
//   the bytes are there, so the level has to have all of its bytes (and palette).
// - Cmpr: DecodeCmprBlockRows below. (The whole-texture CMPR decoder rounds the average of the two
//   colors of a block down, where the per-texel one rounds it towards the first color.)
DecodePath ChooseDecodePath(const LevelSource& src, int width, int height)
{
  if (GetTexDecMode() == TexDecMode::PerTexel || src.rgba8_from_tmem ||
      !IsValidTextureFormat(src.texfmt) ||
      src.image_src.size() != GetSizeInWholeBlocks(width, height, src.texfmt))
  {
    return DecodePath::PerTexel;
  }

  switch (src.texfmt)
  {
  case TextureFormat::CMPR:
    return DecodePath::Cmpr;
  case TextureFormat::C4:
  case TextureFormat::C8:
  case TextureFormat::C14X2:
    if (!IsValidTLUTFormat(src.tlutfmt) ||
        src.tlut.size() != static_cast<size_t>(TexDecoder_GetPaletteSize(src.texfmt)))
    {
      return DecodePath::PerTexel;
    }
    [[fallthrough]];
  case TextureFormat::I4:
  case TextureFormat::I8:
  case TextureFormat::IA4:
  case TextureFormat::IA8:
  case TextureFormat::RGB565:
  case TextureFormat::RGB5A3:
  case TextureFormat::RGBA8:
#if defined(_M_X86_64)
    if (cpu_info.bSSSE3)
      return DecodePath::Blocks;
#endif
    return DecodePath::PerTexel;
  default:
    return DecodePath::PerTexel;
  }
}

#if defined(_M_X86_64)
// Decodes the texel rows from first up to last (both at block boundaries; last may be beyond the
// height of the level, when that isn't a whole number of blocks).
void DecodeBlockRows(u32* texels, const LevelSource& src, int width, int height, int first,
                     int last)
{
  const int block_width = TexDecoder_GetBlockWidthInTexels(src.texfmt);
  const int block_height = TexDecoder_GetBlockHeightInTexels(src.texfmt);
  const int padded_width = (width + block_width - 1) / block_width * block_width;
  const size_t block_row_bytes =
      size_t(padded_width) * block_height * TexDecoder_GetTexelSizeInNibbles(src.texfmt) / 2;
  const auto decode = [&](u32* dst, int row, int num_rows) {
    _TexDecoder_DecodeImpl(dst, src.image_src.data() + size_t(row / block_height) * block_row_bytes,
                           padded_width, num_rows, src.texfmt, src.tlut.data(), src.tlutfmt);
  };

  int row = first;
  if (padded_width == width)
  {
    // The rows of blocks that fit in the level are decoded in place.
    const int fitting = std::min(last, height / block_height * block_height);
    if (fitting > row)
    {
      decode(texels + size_t(row) * width, row, fitting - row);
      row = fitting;
    }
  }
  // The others go through a buffer, one row of blocks at a time, as the decoder writes whole
  // blocks.
  u32 block_row[8 * 1024];
  for (; row < last; row += block_height)
  {
    decode(block_row, row, block_height);
    for (int t = row; t < std::min(row + block_height, height); t++)
    {
      std::memcpy(&texels[size_t(t) * width], &block_row[size_t(t - row) * padded_width],
                  size_t(width) * sizeof(u32));
    }
  }
}
#endif

// Decodes the rows of 8x8 blocks from first up to last of a CMPR level: what the CMPR case of
// TexDecoder_DecodeTexel does, with the colors of each 4x4 sub-block worked out once instead of
// for each of its texels.
void DecodeCmprBlockRows(u32* texels, const u8* image, int width, int height, int first, int last)
{
  const int width_blocks = ((width - 1) >> 3) + 1;
  for (int t_block = first; t_block < last; t_block++)
  {
    for (int s_block = 0; s_block < width_blocks; s_block++)
    {
      const u8* const block = image + ((size_t(t_block) * width_blocks + s_block) << 5);
      for (int sub = 0; sub < 4; sub++)
      {
        const int x0 = s_block * 8 + (sub & 1) * 4;
        const int y0 = t_block * 8 + (sub >> 1) * 4;
        if (x0 >= width || y0 >= height)
          continue;

        DXTBlock dxt;
        std::memcpy(&dxt, block + sub * 8, sizeof(dxt));
        const u16 c1 = Common::swap16(dxt.color1);
        const u16 c2 = Common::swap16(dxt.color2);
        const int blue1 = Convert5To8(c1 & 0x1F);
        const int blue2 = Convert5To8(c2 & 0x1F);
        const int green1 = Convert6To8((c1 >> 5) & 0x3F);
        const int green2 = Convert6To8((c2 >> 5) & 0x3F);
        const int red1 = Convert5To8((c1 >> 11) & 0x1F);
        const int red2 = Convert5To8((c2 >> 11) & 0x1F);

        u32 colors[4];
        colors[0] = MakeRGBA(red1, green1, blue1, 255);
        colors[1] = MakeRGBA(red2, green2, blue2, 255);
        if (c1 > c2)
        {
          colors[2] =
              MakeRGBA(DXTBlend(red2, red1), DXTBlend(green2, green1), DXTBlend(blue2, blue1), 255);
          colors[3] =
              MakeRGBA(DXTBlend(red1, red2), DXTBlend(green1, green2), DXTBlend(blue1, blue2), 255);
        }
        else
        {
          // The average of both colors, opaque and transparent.
          colors[2] = MakeRGBA(std::midpoint(red1, red2), std::midpoint(green1, green2),
                               std::midpoint(blue1, blue2), 255);
          colors[3] = MakeRGBA(std::midpoint(red1, red2), std::midpoint(green1, green2),
                               std::midpoint(blue1, blue2), 0);
        }

        const int num_rows = std::min(4, height - y0);
        const int num_columns = std::min(4, width - x0);
        for (int tt = 0; tt < num_rows; tt++)
        {
          const int line = dxt.lines[tt];
          u32* const dst = &texels[size_t(y0 + tt) * width + x0];
          for (int ss = 0; ss < num_columns; ss++)
            dst[ss] = colors[(line >> (6 - 2 * ss)) & 3];
        }
      }
    }
  }
}

// Decodes a level into texels (width * height of them). on_gpu_thread: see LookupLevel.
void DecodeLevel(u32* texels, const LevelSource& src, int width, int height, bool on_gpu_thread)
{
  const DecodePath path = ChooseDecodePath(src, width, height);

  // Rows are independent of each other, so large levels are decoded on the helper threads, in
  // chunks of rows (of whole blocks, for the decoders that work on blocks).
  int rows_per_chunk = 8;
  int min_parallel_texels = 4096;
  int num_rows = height;
  if (path != DecodePath::PerTexel)
  {
    rows_per_chunk = 32;
    min_parallel_texels = 32768;
    const int block_height = TexDecoder_GetBlockHeightInTexels(src.texfmt);
    num_rows = (height + block_height - 1) / block_height * block_height;
  }

  const auto decode_rows = [&](u32 chunk) {
    const int first = static_cast<int>(chunk) * rows_per_chunk;
    const int last = std::min(first + rows_per_chunk, num_rows);
    switch (path)
    {
    case DecodePath::PerTexel:
      for (int t = first; t < last; t++)
      {
        for (int s = 0; s < width; s++)
          DecodeTexel(src, s, t, reinterpret_cast<u8*>(&texels[size_t(t) * size_t(width) + s]));
      }
      break;
    case DecodePath::Blocks:
#if defined(_M_X86_64)
      DecodeBlockRows(texels, src, width, height, first, last);
#endif
      break;
    case DecodePath::Cmpr:
      DecodeCmprBlockRows(texels, src.image_src.data(), width, height, first / 8, last / 8);
      break;
    }
  };
  const u32 num_chunks = static_cast<u32>((num_rows + rows_per_chunk - 1) / rows_per_chunk);
  if (on_gpu_thread && num_chunks > 1 && width * height >= min_parallel_texels &&
      Rasterizer::StartChunks(decode_rows, num_chunks))
  {
    Rasterizer::FinishChunks();
  }
  else
  {
    for (u32 chunk = 0; chunk < num_chunks; chunk++)
      decode_rows(chunk);
  }
}

// DOLPHIN_SW_TEXDEC=check: decodes the level again with the per-texel decoder, which is the one
// whose result is kept, and reports any difference.
void CheckDecodedLevel(u32* texels, const LevelSource& src, int width, int height)
{
  static FILE* const s_log = [] {
    const char* name = std::getenv("DOLPHIN_SW_TEXDEC_LOG");
    return name ? std::fopen(name, "a") : nullptr;
  }();
  // By format: levels and texels decoded per texel only, and checked.
  static u64 s_counts[16][4];
  static u64 s_levels = 0;
  static u64 s_mismatches = 0;

  const size_t num_texels = size_t(width) * size_t(height);
  const u32 format = static_cast<u32>(src.texfmt) & 15;
  const bool checked = ChooseDecodePath(src, width, height) != DecodePath::PerTexel;
  s_counts[format][checked ? 2 : 0]++;
  s_counts[format][checked ? 3 : 1] += num_texels;
  if (checked)
  {
    std::vector<u32> reference(num_texels);
    for (int t = 0; t < height; t++)
    {
      for (int s = 0; s < width; s++)
        DecodeTexel(src, s, t, reinterpret_cast<u8*>(&reference[size_t(t) * size_t(width) + s]));
    }
    if (std::memcmp(texels, reference.data(), num_texels * sizeof(u32)) != 0)
    {
      s_mismatches++;
      size_t i = 0;
      while (texels[i] == reference[i])
        i++;
      if (s_log)
      {
        std::fprintf(s_log, "MISMATCH format %u tlut %u size %dx%d texel %zu: %08x, expected %08x\n",
                     format, static_cast<u32>(src.tlutfmt), width, height, i, texels[i],
                     reference[i]);
        std::fflush(s_log);
      }
      std::memcpy(texels, reference.data(), num_texels * sizeof(u32));
    }
  }

  if (s_log && (++s_levels & 255) == 0)
  {
    std::fprintf(s_log, "levels %llu mismatches %llu;", static_cast<unsigned long long>(s_levels),
                 static_cast<unsigned long long>(s_mismatches));
    for (u32 f = 0; f < 16; f++)
    {
      if (s_counts[f][0] + s_counts[f][2] == 0)
        continue;
      std::fprintf(s_log, " format %u: per texel %llu levels %llu texels, checked %llu levels %llu texels;",
                   f, static_cast<unsigned long long>(s_counts[f][0]),
                   static_cast<unsigned long long>(s_counts[f][1]),
                   static_cast<unsigned long long>(s_counts[f][2]),
                   static_cast<unsigned long long>(s_counts[f][3]));
    }
    std::fprintf(s_log, "\n");
    std::fflush(s_log);
  }
}

// on_gpu_thread: whether this is the GPU thread, which may decode on the vertex helper threads.
const DecodedLevel* LookupLevel(const BPMemory& bp, u8 texmap, s32 mip, bool on_gpu_thread)
{
  const LevelSource src = GetLevelSource(bp, texmap, mip);
  const int width = src.image_width_minus_1 + 1;
  const int height = src.image_height_minus_1 + 1;

  HashedParams hashed_params = {
      static_cast<u32>(src.texfmt),
      static_cast<u32>(src.tlutfmt),
      src.rgba8_from_tmem,
      src.image_width_minus_1,
      src.image_height_minus_1,
      0,
      0,
      0,
  };
  std::span<const u8> image, image_odd, tlut;
  if (src.rgba8_from_tmem)
  {
    // Both halves are laid out as 4x4 blocks of 2 bytes per texel.
    const size_t half_size = size_t((width + 3) / 4) * size_t((height + 3) / 4) * 32;
    image = src.image_src.first(GetReadableSize(src.image_src, half_size));
    image_odd = src.image_src_odd.first(GetReadableSize(src.image_src_odd, half_size));
  }
  else
  {
    const size_t size = GetSizeInWholeBlocks(width, height, src.texfmt);
    image = src.image_src.first(GetReadableSize(src.image_src, size));
    if (IsColorIndexed(src.texfmt))
    {
      const size_t tlut_size = TexDecoder_GetPaletteSize(src.texfmt);
      tlut = src.tlut.first(GetReadableSize(src.tlut, tlut_size));
    }
  }
  hashed_params.image_size = static_cast<u32>(image.size());
  hashed_params.image_odd_size = static_cast<u32>(image_odd.size());
  hashed_params.tlut_size = static_cast<u32>(tlut.size());

  // Hash all of the inputs of the decoder. Each span is hashed in one go (cheaper than streaming
  // them for the small levels that most batches use), then the hashes along with the parameters.
  struct
  {
    HashedParams params;
    XXH128_hash_t image;
    XXH128_hash_t image_odd;
    XXH128_hash_t tlut;
  } hashes = {hashed_params,
              on_gpu_thread ? HashImageOnGpuThread(image) : HashImage(image, false),
              {},
              {}};
  if (!image_odd.empty())
    hashes.image_odd = XXH3_128bits(image_odd.data(), image_odd.size());
  if (!tlut.empty())
    hashes.tlut = XXH3_128bits(tlut.data(), tlut.size());
  const LevelKey key{XXH3_128bits(&hashes, sizeof(hashes))};

  std::lock_guard lock(s_cache_mutex);

  auto it = s_cache.find(key);
  if (it == s_cache.end())
  {
    // Decode exactly the spans that were hashed (reads beyond them yield zero, just as reads
    // beyond the end of the original spans do).
    LevelSource hashed_src = src;
    hashed_src.image_src = image;
    hashed_src.image_src_odd = image_odd;
    if (IsColorIndexed(src.texfmt))
      hashed_src.tlut = tlut;

    // The decoder writes every byte of every texel for the real formats only: for other values
    // of the format it writes nothing or (XFB) one byte somewhere further on, at most a quarter
    // of the level's size beyond its end, and what it doesn't write has to read as zero. As rows
    // write into other rows there, this can't be left to the decoding of each row.
    const size_t num_texels = size_t(width) * size_t(height);
    const bool valid_format = IsValidTextureFormat(src.texfmt);
    const size_t bytes = num_texels * (valid_format ? 4 : 5);
    u32* const texels = AllocateTexels(bytes);
    if (!valid_format) [[unlikely]]
      std::memset(texels, 0, bytes);
    else if (GetTexDecMode() == TexDecMode::Poison)
      std::fill_n(texels, num_texels, 0xdeadbeef);

    DecodeLevel(texels, hashed_src, width, height, on_gpu_thread);
    if (GetTexDecMode() == TexDecMode::Check)
      CheckDecodedLevel(texels, hashed_src, width, height);

    it = s_cache.try_emplace(key).first;
    CacheEntry& entry = it->second;
    entry.level.texels = texels;
    entry.level.width = width;
    entry.level.height = height;
    entry.last_used_batch = s_batch_counter;
    entry.key = &it->first;
    entry.bytes = bytes;
    LruPushBack(entry);
    s_cache_bytes.fetch_add(bytes, std::memory_order_relaxed);
    return &entry.level;
  }

  CacheEntry& entry = it->second;
  if (entry.last_used_batch != s_batch_counter)
  {
    entry.last_used_batch = s_batch_counter;
    LruRemove(entry);
    LruPushBack(entry);
  }
  return &entry.level;
}

inline const DecodedLevel& GetLevel(const BatchState& state, u8 texmap, s32 mip)
{
  const DecodedLevel* level = mip < MAX_MIP_LEVELS ? state.tex_levels[texmap][mip] : nullptr;
  if (!level) [[unlikely]]
  {
    // ResolveTextures should have covered every level that can be sampled.
    ASSERT_MSG(VIDEO, false, "Unexpected texture level {} for texmap {}", mip, texmap);
    level = LookupLevel(state.bp, texmap, mip, false);
  }
  return *level;
}

inline void FetchTexel(const DecodedLevel& level, int s, int t, u8* texel)
{
  std::memcpy(texel, &level.texels[size_t(t) * size_t(level.width) + s], sizeof(u32));
}
}  // namespace

static void MarkUsedLevels(const BPMemory& bp, u32 texmap,
                           std::array<std::array<bool, MAX_MIP_LEVELS>, 8>& used)
{
  const TexMode0& tm0 = bp.tex.GetUnit(texmap).texMode0;
  const TexMode1& tm1 = bp.tex.GetUnit(texmap).texMode1;

  // See Sample() and CalculateLOD in Rasterizer.cpp: the LOD is clamped into the range between
  // min_lod and max_lod (in whichever order they are), and the level after the base level may be
  // used as well.
  int first = 0;
  int last = 0;
  if (tm0.mipmap_filter != MipMode::None)
  {
    const int lo = std::min<int>(tm1.min_lod, tm1.max_lod);
    const int hi = std::max<int>(tm1.min_lod, tm1.max_lod);
    first = lo >> 4;
    last = (hi >> 4) + 1;
  }
  for (int level = first; level <= last; level++)
    used[texmap][level] = true;
}

void ResolveTextures(BatchState& state)
{
  const BPMemory& bp = state.bp;

  std::array<std::array<bool, MAX_MIP_LEVELS>, 8> used{};
  for (u32 i = 0; i < bp.genMode.numindstages; i++)
    MarkUsedLevels(bp, bp.tevindref.getTexMap(i), used);
  if (bp.genMode.numtexgens > 0)
  {
    for (u32 stage = 0; stage <= bp.genMode.numtevstages; stage++)
    {
      const TwoTevStageOrders& order = bp.tevorders[stage >> 1];
      if (order.getEnable(stage & 1))
        MarkUsedLevels(bp, order.getTexMap(stage & 1), used);
    }
  }

  s_batch_counter++;
  for (u32 texmap = 0; texmap < 8; texmap++)
  {
    for (int level = 0; level < MAX_MIP_LEVELS; level++)
    {
      state.tex_levels[texmap][level] =
          used[texmap][level] ? LookupLevel(bp, static_cast<u8>(texmap), level, true) : nullptr;
    }
  }
}

bool NeedsEviction()
{
  return s_cache_bytes.load(std::memory_order_relaxed) > MAX_CACHE_BYTES;
}

void Evict()
{
  std::lock_guard lock(s_cache_mutex);
  EvictTo(TRIM_CACHE_BYTES);
}

void Trim()
{
  if (s_cache_bytes.load(std::memory_order_relaxed) <= TRIM_CACHE_BYTES)
    return;
  Evict();
}

void ClearCache()
{
  std::lock_guard lock(s_cache_mutex);
  s_cache.clear();
  s_lru_head = s_lru_tail = nullptr;
  s_cache_bytes.store(0, std::memory_order_relaxed);
  for (const FreeTexels& buffer : s_free_texels)
    DeleteTexels(buffer.texels);
  s_free_texels.clear();
  s_free_texels_bytes = 0;
}

void SampleMip(const BatchState& state, s32 s, s32 t, s32 mip, bool linear, u8 texmap, u8* sample)
{
  const auto& texUnit = state.bp.tex.GetUnit(texmap);
  const TexMode0& tm0 = texUnit.texMode0;

  const DecodedLevel& level = GetLevel(state, texmap, mip);
  const int image_width = level.width;
  const int image_height = level.height;

  // reduce sample location to mip level
  if (mip)
  {
    s >>= mip;
    t >>= mip;
  }

  if (linear)
  {
    // offset linear sampling
    s -= 64;
    t -= 64;

    // integer part of sample location
    int imageS = s >> 7;
    int imageT = t >> 7;

    // linear sampling
    int imageSPlus1 = imageS + 1;
    const int fractS = s & 0x7f;

    int imageTPlus1 = imageT + 1;
    const int fractT = t & 0x7f;

    WrapCoord(&imageS, tm0.wrap_s, image_width);
    WrapCoord(&imageT, tm0.wrap_t, image_height);
    WrapCoord(&imageSPlus1, tm0.wrap_s, image_width);
    WrapCoord(&imageTPlus1, tm0.wrap_t, image_height);

#if defined(_M_X86_64)
    // Same integer math as the scalar path below: every product and sum fits in 31 bits.
    const u32* row0 = &level.texels[size_t(imageT) * size_t(level.width)];
    const u32* row1 = &level.texels[size_t(imageTPlus1) * size_t(level.width)];
    const __m128i zero = _mm_setzero_si128();
    const __m128i top =
        _mm_unpacklo_epi8(_mm_unpacklo_epi8(_mm_cvtsi32_si128(static_cast<int>(row0[imageS])),
                                            _mm_cvtsi32_si128(static_cast<int>(row0[imageSPlus1]))),
                          zero);
    const __m128i bottom =
        _mm_unpacklo_epi8(_mm_unpacklo_epi8(_mm_cvtsi32_si128(static_cast<int>(row1[imageS])),
                                            _mm_cvtsi32_si128(static_cast<int>(row1[imageSPlus1]))),
                          zero);
    const int w00 = (128 - fractS) * (128 - fractT);
    const int w10 = fractS * (128 - fractT);
    const int w01 = (128 - fractS) * fractT;
    const int w11 = fractS * fractT;
    const __m128i weights_top = _mm_set1_epi32(w00 | (w10 << 16));
    const __m128i weights_bottom = _mm_set1_epi32(w01 | (w11 << 16));
    __m128i sum =
        _mm_add_epi32(_mm_madd_epi16(top, weights_top), _mm_madd_epi16(bottom, weights_bottom));
    sum = _mm_srli_epi32(sum, 14);
    sum = _mm_packs_epi32(sum, sum);
    sum = _mm_packus_epi16(sum, sum);
    const u32 result = static_cast<u32>(_mm_cvtsi128_si32(sum));
    std::memcpy(sample, &result, sizeof(result));
#else
    u8 sampledTex[4];
    u32 texel[4];

    FetchTexel(level, imageS, imageT, sampledTex);
    SetTexel(sampledTex, texel, (128 - fractS) * (128 - fractT));

    FetchTexel(level, imageSPlus1, imageT, sampledTex);
    AddTexel(sampledTex, texel, (fractS) * (128 - fractT));

    FetchTexel(level, imageS, imageTPlus1, sampledTex);
    AddTexel(sampledTex, texel, (128 - fractS) * (fractT));

    FetchTexel(level, imageSPlus1, imageTPlus1, sampledTex);
    AddTexel(sampledTex, texel, (fractS) * (fractT));

    sample[0] = (u8)(texel[0] >> 14);
    sample[1] = (u8)(texel[1] >> 14);
    sample[2] = (u8)(texel[2] >> 14);
    sample[3] = (u8)(texel[3] >> 14);
#endif
  }
  else
  {
    // integer part of sample location
    int imageS = s >> 7;
    int imageT = t >> 7;

    // nearest neighbor sampling
    WrapCoord(&imageS, tm0.wrap_s, image_width);
    WrapCoord(&imageT, tm0.wrap_t, image_height);

    FetchTexel(level, imageS, imageT, sample);
  }
}
#if defined(_M_X86_64)
namespace
{
// WrapCoord for 4 coordinates.
DOLPHIN_FORCE_INLINE __m128i WrapCoord4(__m128i coord, WrapMode wrap_mode, int image_size)
{
  const __m128i mask = _mm_set1_epi32(image_size - 1);
  switch (wrap_mode)
  {
  case WrapMode::Repeat:
    return _mm_and_si128(coord, mask);
  case WrapMode::Mirror:
  {
    // ~coord where (coord & image_size) != 0
    const __m128i keep =
        _mm_cmpeq_epi32(_mm_and_si128(coord, _mm_set1_epi32(image_size)), _mm_setzero_si128());
    coord = _mm_xor_si128(coord, _mm_xor_si128(keep, _mm_set1_epi32(-1)));
    return _mm_and_si128(coord, mask);
  }
  case WrapMode::Clamp:
  default:
    // (The other mode is invalid and behaves like clamp; Sample4 isn't used for it.)
    return _mm_min_epi32(_mm_max_epi32(coord, _mm_setzero_si128()), mask);
  }
}

// Byte i of each lane, as a 32-bit value.
DOLPHIN_FORCE_INLINE __m128i Channel4(__m128i texels, int i)
{
  return _mm_and_si128(_mm_srli_epi32(texels, 8 * i), _mm_set1_epi32(0xff));
}

DOLPHIN_FORCE_INLINE __m128i Fetch4(const DecodedLevel& level, __m128i index)
{
  const u32* texels = level.texels;
  return _mm_setr_epi32(static_cast<int>(texels[static_cast<u32>(_mm_cvtsi128_si32(index))]),
                        static_cast<int>(texels[static_cast<u32>(_mm_extract_epi32(index, 1))]),
                        static_cast<int>(texels[static_cast<u32>(_mm_extract_epi32(index, 2))]),
                        static_cast<int>(texels[static_cast<u32>(_mm_extract_epi32(index, 3))]));
}

// SampleMip for 4 pixels.
__m128i SampleMip4(const BatchState& state, __m128i s, __m128i t, s32 mip, bool linear, u8 texmap)
{
  const TexMode0& tm0 = state.bp.tex.GetUnit(texmap).texMode0;
  const DecodedLevel& level = GetLevel(state, texmap, mip);
  const int image_width = level.width;
  const int image_height = level.height;
  const __m128i width = _mm_set1_epi32(image_width);

  if (mip)
  {
    s = _mm_sra_epi32(s, _mm_cvtsi32_si128(mip));
    t = _mm_sra_epi32(t, _mm_cvtsi32_si128(mip));
  }

  if (!linear)
  {
    const __m128i image_s = WrapCoord4(_mm_srai_epi32(s, 7), tm0.wrap_s, image_width);
    const __m128i image_t = WrapCoord4(_mm_srai_epi32(t, 7), tm0.wrap_t, image_height);
    return Fetch4(level, _mm_add_epi32(_mm_madd_epi16(image_t, width), image_s));
  }

  const __m128i offset = _mm_set1_epi32(64);
  s = _mm_sub_epi32(s, offset);
  t = _mm_sub_epi32(t, offset);
  const __m128i one = _mm_set1_epi32(1);
  const __m128i fract_mask = _mm_set1_epi32(0x7f);
  const __m128i fract_s = _mm_and_si128(s, fract_mask);
  const __m128i fract_t = _mm_and_si128(t, fract_mask);
  const __m128i s0 = _mm_srai_epi32(s, 7);
  const __m128i t0 = _mm_srai_epi32(t, 7);
  const __m128i image_s = WrapCoord4(s0, tm0.wrap_s, image_width);
  const __m128i image_t = WrapCoord4(t0, tm0.wrap_t, image_height);
  const __m128i image_s1 = WrapCoord4(_mm_add_epi32(s0, one), tm0.wrap_s, image_width);
  const __m128i image_t1 = WrapCoord4(_mm_add_epi32(t0, one), tm0.wrap_t, image_height);

  // (Sizes and coordinates are at most 1024, so madd gives the 32-bit products.)
  const __m128i row0 = _mm_madd_epi16(image_t, width);
  const __m128i row1 = _mm_madd_epi16(image_t1, width);
  const __m128i t00 = Fetch4(level, _mm_add_epi32(row0, image_s));
  const __m128i t10 = Fetch4(level, _mm_add_epi32(row0, image_s1));
  const __m128i t01 = Fetch4(level, _mm_add_epi32(row1, image_s));
  const __m128i t11 = Fetch4(level, _mm_add_epi32(row1, image_s1));

  // The weights (at most 128 * 128, so 16-bit products are exact) as pairs of 16-bit values, for
  // _mm_madd_epi16.
  const __m128i n128 = _mm_set1_epi32(128);
  const __m128i inv_s = _mm_sub_epi32(n128, fract_s);
  const __m128i inv_t = _mm_sub_epi32(n128, fract_t);
  const __m128i w00 = _mm_mullo_epi16(inv_s, inv_t);
  const __m128i w10 = _mm_mullo_epi16(fract_s, inv_t);
  const __m128i w01 = _mm_mullo_epi16(inv_s, fract_t);
  const __m128i w11 = _mm_mullo_epi16(fract_s, fract_t);
  const __m128i w_top = _mm_or_si128(w00, _mm_slli_epi32(w10, 16));
  const __m128i w_bottom = _mm_or_si128(w01, _mm_slli_epi32(w11, 16));

  // For each pixel, the 4 channels of its texels as (left, right) 16-bit pairs.
  const __m128i top_01 = _mm_unpacklo_epi8(t00, t10);
  const __m128i top_23 = _mm_unpackhi_epi8(t00, t10);
  const __m128i bottom_01 = _mm_unpacklo_epi8(t01, t11);
  const __m128i bottom_23 = _mm_unpackhi_epi8(t01, t11);
  const __m128i zero = _mm_setzero_si128();
  const auto filter = [&](__m128i top, __m128i bottom, __m128i weights_top,
                          __m128i weights_bottom) {
    const __m128i sum =
        _mm_add_epi32(_mm_madd_epi16(top, weights_top), _mm_madd_epi16(bottom, weights_bottom));
    return _mm_srli_epi32(sum, 14);
  };
  const __m128i p0 = filter(_mm_unpacklo_epi8(top_01, zero), _mm_unpacklo_epi8(bottom_01, zero),
                            _mm_shuffle_epi32(w_top, 0x00), _mm_shuffle_epi32(w_bottom, 0x00));
  const __m128i p1 = filter(_mm_unpackhi_epi8(top_01, zero), _mm_unpackhi_epi8(bottom_01, zero),
                            _mm_shuffle_epi32(w_top, 0x55), _mm_shuffle_epi32(w_bottom, 0x55));
  const __m128i p2 = filter(_mm_unpacklo_epi8(top_23, zero), _mm_unpacklo_epi8(bottom_23, zero),
                            _mm_shuffle_epi32(w_top, 0xaa), _mm_shuffle_epi32(w_bottom, 0xaa));
  const __m128i p3 = filter(_mm_unpackhi_epi8(top_23, zero), _mm_unpackhi_epi8(bottom_23, zero),
                            _mm_shuffle_epi32(w_top, 0xff), _mm_shuffle_epi32(w_bottom, 0xff));
  // Each channel is at most 255.
  return _mm_packus_epi16(_mm_packs_epi32(p0, p1), _mm_packs_epi32(p2, p3));
}
}  // namespace

__m128i Sample4(const BatchState& state, __m128i s, __m128i t, s32 lod, bool linear, u8 texmap)
{
  int baseMip = 0;
  bool mipLinear = false;

  const auto& texUnit = state.bp.tex.GetUnit(texmap);
  const TexMode0& tm0 = texUnit.texMode0;

  const s32 lodFract = lod & 0xf;

  if (lod > 0 && tm0.mipmap_filter != MipMode::None)
  {
    // use mipmap
    baseMip = lod >> 4;
    mipLinear = (lodFract && tm0.mipmap_filter == MipMode::Linear);

    // if using nearest mip filter and lodFract >= 0.5 round up to next mip
    if (tm0.mipmap_filter == MipMode::Point && lodFract >= 8)
      baseMip++;
  }

  if (!mipLinear)
    return SampleMip4(state, s, t, baseMip, linear, texmap);

  const __m128i a = SampleMip4(state, s, t, baseMip, linear, texmap);
  const __m128i b = SampleMip4(state, s, t, baseMip + 1, linear, texmap);
  // (a * (16 - lodFract) + b * lodFract) >> 4 for each byte, as 16-bit pairs for _mm_madd_epi16
  const __m128i weights = _mm_set1_epi32((16 - lodFract) | (lodFract << 16));
  __m128i result = _mm_setzero_si128();
  for (int i = 0; i < 4; i++)
  {
    const __m128i pair = _mm_or_si128(Channel4(a, i), _mm_slli_epi32(Channel4(b, i), 16));
    const __m128i sum = _mm_srli_epi32(_mm_madd_epi16(pair, weights), 4);
    result = _mm_or_si128(result, _mm_slli_epi32(_mm_and_si128(sum, _mm_set1_epi32(0xff)), 8 * i));
  }
  return result;
}
#endif
}  // namespace TextureSampler
