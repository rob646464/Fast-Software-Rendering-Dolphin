// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/SWEfbInterface.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

#include "Common/CommonTypes.h"
#include "Common/Inline.h"
#include "Common/Intrinsics.h"
#include "Common/Logging/Log.h"

#include "Core/Config/GraphicsSettings.h"

#include "VideoBackends/Software/CopyRegion.h"
#include "VideoBackends/Software/Rasterizer.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/LookUpTables.h"
#include "VideoCommon/PerfQueryBase.h"
#include "VideoCommon/VideoCommon.h"

namespace EfbInterface
{
// Each pixel's 24 bits are kept in the low bits of a u32 (the top byte is always 0): colors
// first, then depths. The copy encoders read this layout (see GetPixelPointer).
alignas(64) static std::array<u32, EFB_WIDTH * EFB_HEIGHT * 2> efb;

static std::array<u32, PQ_NUM_MEMBERS> perf_values;

static inline u32 GetColorOffset(u16 x, u16 y)
{
  return x + y * EFB_WIDTH;
}

static inline u32 GetDepthOffset(u16 x, u16 y)
{
  constexpr u32 depth_buffer_start = EFB_WIDTH * EFB_HEIGHT;

  return x + y * EFB_WIDTH + depth_buffer_start;
}

// Reads the 24 bits of a pixel (the top byte is 0).
static inline u32 Read24(u32 offset)
{
  return efb[offset];
}

// Writes the low 24 bits of value to a pixel.
static inline void Write24(u32 offset, u32 value)
{
  efb[offset] = value & 0x00ffffff;
}

static DOLPHIN_FORCE_INLINE void SetPixelAlphaOnly(const BPMemory& bp, u32 offset, u8 a)
{
  switch (bp.zcontrol.pixel_format)
  {
  case PixelFormat::RGB8_Z24:
  case PixelFormat::Z24:
  case PixelFormat::RGB565_Z16:
    // do nothing
    break;
  case PixelFormat::RGBA6_Z24:
  {
    u32 a32 = a;
    const u32 old = Read24(offset);
    u32 val = old & 0xffffffc0;
    val |= (a32 >> 2) & 0x0000003f;
    Write24(offset, val);
  }
  break;
  default:
    ERROR_LOG_FMT(VIDEO, "Unsupported pixel format: {}", bp.zcontrol.pixel_format);
    break;
  }
}

static DOLPHIN_FORCE_INLINE void SetPixelColorOnly(const BPMemory& bp, u32 offset, u8* rgb)
{
  switch (bp.zcontrol.pixel_format)
  {
  case PixelFormat::RGB8_Z24:
  case PixelFormat::Z24:
  {
    u32 src = *(u32*)rgb;
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= src >> 8;
    Write24(offset, val);
  }
  break;
  case PixelFormat::RGBA6_Z24:
  {
    u32 src = *(u32*)rgb;
    const u32 old = Read24(offset);
    u32 val = old & 0xff00003f;
    val |= (src >> 4) & 0x00000fc0;  // blue
    val |= (src >> 6) & 0x0003f000;  // green
    val |= (src >> 8) & 0x00fc0000;  // red
    Write24(offset, val);
  }
  break;
  case PixelFormat::RGB565_Z16:
  {
    // TODO: RGB565_Z16 is not supported correctly yet
    u32 src = *(u32*)rgb;
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= src >> 8;
    Write24(offset, val);
  }
  break;
  default:
    ERROR_LOG_FMT(VIDEO, "Unsupported pixel format: {}", bp.zcontrol.pixel_format);
    break;
  }
}

static DOLPHIN_FORCE_INLINE void SetPixelAlphaColor(const BPMemory& bp, u32 offset, u8* color)
{
  switch (bp.zcontrol.pixel_format)
  {
  case PixelFormat::RGB8_Z24:
  case PixelFormat::Z24:
  {
    u32 src = *(u32*)color;
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= src >> 8;
    Write24(offset, val);
  }
  break;
  case PixelFormat::RGBA6_Z24:
  {
    u32 src = *(u32*)color;
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= (src >> 2) & 0x0000003f;  // alpha
    val |= (src >> 4) & 0x00000fc0;  // blue
    val |= (src >> 6) & 0x0003f000;  // green
    val |= (src >> 8) & 0x00fc0000;  // red
    Write24(offset, val);
  }
  break;
  case PixelFormat::RGB565_Z16:
  {
    // TODO: RGB565_Z16 is not supported correctly yet
    u32 src = *(u32*)color;
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= src >> 8;
    Write24(offset, val);
  }
  break;
  default:
    ERROR_LOG_FMT(VIDEO, "Unsupported pixel format: {}", bp.zcontrol.pixel_format);
    break;
  }
}

static DOLPHIN_FORCE_INLINE u32 GetPixelColor(const BPMemory& bp, u32 offset)
{
  const u32 src = Read24(offset);

  switch (bp.zcontrol.pixel_format)
  {
  case PixelFormat::RGB8_Z24:
  case PixelFormat::Z24:
    return 0xff | ((src & 0x00ffffff) << 8);

  case PixelFormat::RGBA6_Z24:
    return Convert6To8(src & 0x3f) |                // Alpha
           Convert6To8((src >> 6) & 0x3f) << 8 |    // Blue
           Convert6To8((src >> 12) & 0x3f) << 16 |  // Green
           Convert6To8((src >> 18) & 0x3f) << 24;   // Red

  case PixelFormat::RGB565_Z16:
    // TODO: RGB565_Z16 is not supported correctly yet
    return 0xff | ((src & 0x00ffffff) << 8);

  default:
    ERROR_LOG_FMT(VIDEO, "Unsupported pixel format: {}", bp.zcontrol.pixel_format);
    return 0;
  }
}

static DOLPHIN_FORCE_INLINE void SetPixelDepth(const BPMemory& bp, u32 offset, u32 depth)
{
  switch (bp.zcontrol.pixel_format)
  {
  case PixelFormat::RGB8_Z24:
  case PixelFormat::RGBA6_Z24:
  case PixelFormat::Z24:
  {
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= depth & 0x00ffffff;
    Write24(offset, val);
  }
  break;
  case PixelFormat::RGB565_Z16:
  {
    // TODO: RGB565_Z16 is not supported correctly yet
    // Read24 always returns 0 in the top byte, so no bits of the old value are kept.
    u32 val = 0;
    val |= depth & 0x00ffffff;
    Write24(offset, val);
  }
  break;
  default:
    ERROR_LOG_FMT(VIDEO, "Unsupported pixel format: {}", bp.zcontrol.pixel_format);
    break;
  }
}

static DOLPHIN_FORCE_INLINE u32 GetPixelDepth(const BPMemory& bp, u32 offset)
{
  u32 depth = 0;

  switch (bp.zcontrol.pixel_format)
  {
  case PixelFormat::RGB8_Z24:
  case PixelFormat::RGBA6_Z24:
  case PixelFormat::Z24:
  {
    depth = Read24(offset);
  }
  break;
  case PixelFormat::RGB565_Z16:
  {
    // TODO: RGB565_Z16 is not supported correctly yet
    depth = Read24(offset);
  }
  break;
  default:
    ERROR_LOG_FMT(VIDEO, "Unsupported pixel format: {}", bp.zcontrol.pixel_format);
    break;
  }

  return depth;
}

static u32 GetSourceFactor(u8* srcClr, u8* dstClr, SrcBlendFactor mode)
{
  switch (mode)
  {
  case SrcBlendFactor::Zero:
    return 0;
  case SrcBlendFactor::One:
    return 0xffffffff;
  case SrcBlendFactor::DstClr:
    return *(u32*)dstClr;
  case SrcBlendFactor::InvDstClr:
    return 0xffffffff - *(u32*)dstClr;
  case SrcBlendFactor::SrcAlpha:
  {
    u8 alpha = srcClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  case SrcBlendFactor::InvSrcAlpha:
  {
    u8 alpha = 0xff - srcClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  case SrcBlendFactor::DstAlpha:
  {
    u8 alpha = dstClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  case SrcBlendFactor::InvDstAlpha:
  {
    u8 alpha = 0xff - dstClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  }

  return 0;
}

static u32 GetDestinationFactor(u8* srcClr, u8* dstClr, DstBlendFactor mode)
{
  switch (mode)
  {
  case DstBlendFactor::Zero:
    return 0;
  case DstBlendFactor::One:
    return 0xffffffff;
  case DstBlendFactor::SrcClr:
    return *(u32*)srcClr;
  case DstBlendFactor::InvSrcClr:
    return 0xffffffff - *(u32*)srcClr;
  case DstBlendFactor::SrcAlpha:
  {
    u8 alpha = srcClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  case DstBlendFactor::InvSrcAlpha:
  {
    u8 alpha = 0xff - srcClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  case DstBlendFactor::DstAlpha:
  {
    u8 alpha = dstClr[ALP_C] & 0xff;
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  case DstBlendFactor::InvDstAlpha:
  {
    u8 alpha = 0xff - dstClr[ALP_C];
    u32 factor = alpha << 24 | alpha << 16 | alpha << 8 | alpha;
    return factor;
  }
  }

  return 0;
}

static void BlendColor(const BPMemory& bp, u8* srcClr, u8* dstClr)
{
  u32 srcFactor = GetSourceFactor(srcClr, dstClr, bp.blendmode.src_factor);
  u32 dstFactor = GetDestinationFactor(srcClr, dstClr, bp.blendmode.dst_factor);

#if defined(_M_X86_64)
  {
    // Same as the loop below, for all 4 channels at once. Products and sums fit in 32 bits, and
    // the unsigned saturating pack clamps to 255.
    const __m128i zero = _mm_setzero_si128();
    u32 src, dst;
    std::memcpy(&src, srcClr, sizeof(src));
    std::memcpy(&dst, dstClr, sizeof(dst));
    // 16-bit factors (byte + its top bit, 0 to 256)
    __m128i factors =
        _mm_unpacklo_epi8(_mm_unpacklo_epi8(_mm_cvtsi32_si128(static_cast<int>(srcFactor)),
                                            _mm_cvtsi32_si128(static_cast<int>(dstFactor))),
                          zero);
    factors = _mm_add_epi16(factors, _mm_srli_epi16(factors, 7));
    // source and destination channels, interleaved as 16-bit values
    const __m128i colors =
        _mm_unpacklo_epi8(_mm_unpacklo_epi8(_mm_cvtsi32_si128(static_cast<int>(src)),
                                            _mm_cvtsi32_si128(static_cast<int>(dst))),
                          zero);
    __m128i result = _mm_srli_epi32(_mm_madd_epi16(colors, factors), 8);
    result = _mm_packs_epi32(result, result);
    result = _mm_packus_epi16(result, result);
    const u32 blended = static_cast<u32>(_mm_cvtsi128_si32(result));
    std::memcpy(dstClr, &blended, sizeof(blended));
  }
#else
  for (int i = 0; i < 4; i++)
  {
    // add MSB of factors to make their range 0 -> 256
    u32 sf = (srcFactor & 0xff);
    sf += sf >> 7;

    u32 df = (dstFactor & 0xff);
    df += df >> 7;

    u32 color = (srcClr[i] * sf + dstClr[i] * df) >> 8;
    dstClr[i] = (color > 255) ? 255 : color;

    dstFactor >>= 8;
    srcFactor >>= 8;
  }
#endif
}

static void LogicBlend(u32 srcClr, u32* dstClr, LogicOp op)
{
  switch (op)
  {
  case LogicOp::Clear:
    *dstClr = 0;
    break;
  case LogicOp::And:
    *dstClr = srcClr & *dstClr;
    break;
  case LogicOp::AndReverse:
    *dstClr = srcClr & (~*dstClr);
    break;
  case LogicOp::Copy:
    *dstClr = srcClr;
    break;
  case LogicOp::AndInverted:
    *dstClr = (~srcClr) & *dstClr;
    break;
  case LogicOp::NoOp:
    // Do nothing
    break;
  case LogicOp::Xor:
    *dstClr = srcClr ^ *dstClr;
    break;
  case LogicOp::Or:
    *dstClr = srcClr | *dstClr;
    break;
  case LogicOp::Nor:
    *dstClr = ~(srcClr | *dstClr);
    break;
  case LogicOp::Equiv:
    *dstClr = ~(srcClr ^ *dstClr);
    break;
  case LogicOp::Invert:
    *dstClr = ~*dstClr;
    break;
  case LogicOp::OrReverse:
    *dstClr = srcClr | (~*dstClr);
    break;
  case LogicOp::CopyInverted:
    *dstClr = ~srcClr;
    break;
  case LogicOp::OrInverted:
    *dstClr = (~srcClr) | *dstClr;
    break;
  case LogicOp::Nand:
    *dstClr = ~(srcClr & *dstClr);
    break;
  case LogicOp::Set:
    *dstClr = 0xffffffff;
    break;
  }
}

static void SubtractBlend(u8* srcClr, u8* dstClr)
{
  for (int i = 0; i < 4; i++)
  {
    int c = (int)dstClr[i] - (int)srcClr[i];
    dstClr[i] = (c < 0) ? 0 : c;
  }
}

static void Dither(const BPMemory& bp, u16 x, u16 y, u8* color)
{
  // No dithering for RGB8 mode
  if (!bp.blendmode.dither || bp.zcontrol.pixel_format != PixelFormat::RGBA6_Z24)
    return;

  // Flipper uses a standard 2x2 Bayer Matrix for 6 bit dithering
  static const u8 dither[2][2] = {{0, 2}, {3, 1}};

  // Only the color channels are dithered?
  for (int i = BLU_C; i <= RED_C; i++)
    color[i] = ((color[i] - (color[i] >> 6)) + dither[y & 1][x & 1]) & 0xfc;
}

void BlendTev(const BPMemory& bp, u16 x, u16 y, u8* color)
{
  const u32 offset = GetColorOffset(x, y);
  // The destination color is only needed for blending and logic ops.
  const bool reads_dst = bp.blendmode.blend_enable || bp.blendmode.logic_op_enable;
  u32 dstClr = reads_dst ? GetPixelColor(bp, offset) : 0;

  u8* dstClrPtr = (u8*)&dstClr;

  if (bp.blendmode.blend_enable)
  {
    if (bp.blendmode.subtract)
      SubtractBlend(color, dstClrPtr);
    else
      BlendColor(bp, color, dstClrPtr);
  }
  else if (bp.blendmode.logic_op_enable)
  {
    LogicBlend(*((u32*)color), &dstClr, bp.blendmode.logic_mode);
  }
  else
  {
    dstClrPtr = color;
  }

  if (bp.dstalpha.enable)
    dstClrPtr[ALP_C] = bp.dstalpha.alpha;

  if (bp.blendmode.color_update)
  {
    Dither(bp, x, y, dstClrPtr);
    if (bp.blendmode.alpha_update)
      SetPixelAlphaColor(bp, offset, dstClrPtr);
    else
      SetPixelColorOnly(bp, offset, dstClrPtr);
  }
  else if (bp.blendmode.alpha_update)
  {
    SetPixelAlphaOnly(bp, offset, dstClrPtr[ALP_C]);
  }
}

void SetColor(u16 x, u16 y, u8* color)
{
  SetColor(bpmem, x, y, color);
}

void SetColor(const BPMemory& bp, u16 x, u16 y, u8* color)
{
  u32 offset = GetColorOffset(x, y);
  if (bp.blendmode.color_update)
  {
    if (bp.blendmode.alpha_update)
      SetPixelAlphaColor(bp, offset, color);
    else
      SetPixelColorOnly(bp, offset, color);
  }
  else if (bp.blendmode.alpha_update)
  {
    SetPixelAlphaOnly(bp, offset, color[ALP_C]);
  }
}

void SetDepth(u16 x, u16 y, u32 depth)
{
  SetDepth(bpmem, x, y, depth);
}

void SetDepth(const BPMemory& bp, u16 x, u16 y, u32 depth)
{
  if (bp.zmode.update_enable)
    SetPixelDepth(bp, GetDepthOffset(x, y), depth);
}

static DOLPHIN_FORCE_INLINE u32 GetColor(u16 x, u16 y)
{
  const BPMemory& bp = bpmem;
  u32 offset = GetColorOffset(x, y);
  return GetPixelColor(bp, offset);
}

// weights: the filter coefficients that apply to the pixel above, the pixel itself and the pixel
// below (see GetVerticalFilterWeights).
static DOLPHIN_FORCE_INLINE u32 VerticalFilter(const std::array<u32, 3>& colors,
                                               const std::array<int, 3>& weights)
{
  u8 in_colors[3][4];
  std::memcpy(&in_colors, colors.data(), sizeof(in_colors));

  // Alpha channel is not used
  u8 out_color[4];
  out_color[ALP_C] = 0;

  for (int i = BLU_C; i <= RED_C; i++)
  {
    const int sum =
        in_colors[0][i] * weights[0] + in_colors[1][i] * weights[1] + in_colors[2][i] * weights[2];

    // TODO: this clamping behavior appears to be correct, but isn't confirmed on hardware.
    out_color[i] = std::min(255, sum >> 6);  // clamp larger values to 255
  }

  u32 out_color32;
  std::memcpy(&out_color32, out_color, sizeof(out_color32));
  return out_color32;
}

// All Coefficients should sum to 64, otherwise the total brightness will change, which many games
// do on purpose to implement a brightness filter across the whole copy.
static std::array<int, 3> GetVerticalFilterWeights(const std::array<u8, 7>& filterCoefficients,
                                                   bool disable_copy_filter)
{
  // TODO: implement support for multisampling.
  // In non-multisampling mode:
  //   * Coefficients 2, 3 and 4 sample from the current pixel.
  //   * Coefficients 0 and 1 sample from the pixel above this one
  //   * Coefficients 5 and 6 sample from the pixel below this one
  //
  // We normally don't implement enhancements in the software renderer.
  // However, disabling the copy filter is useful for debugging: then every coefficient applies to
  // the current pixel.
  if (disable_copy_filter)
  {
    return {0,
            filterCoefficients[0] + filterCoefficients[1] + filterCoefficients[2] +
                filterCoefficients[3] + filterCoefficients[4] + filterCoefficients[5] +
                filterCoefficients[6],
            0};
  }
  return {filterCoefficients[0] + filterCoefficients[1],
          filterCoefficients[2] + filterCoefficients[3] + filterCoefficients[4],
          filterCoefficients[5] + filterCoefficients[6]};
}

// Gamma correction of each 8-bit channel value
using GammaTable = std::array<u8, 256>;

static GammaTable MakeGammaTable(const float gamma_rcp)
{
  GammaTable table;
  for (int value = 0; value < 256; value++)
  {
    table[value] =
        static_cast<u8>(std::clamp(std::pow(value / 255.0f, gamma_rcp) * 255.0f, 0.0f, 255.0f));
  }
  return table;
}

static DOLPHIN_FORCE_INLINE u32 GammaCorrection(u32 color, const GammaTable& gamma_table)
{
  u8 in_colors[4];
  std::memcpy(&in_colors, &color, sizeof(in_colors));

  u8 out_color[4];
  for (int i = BLU_C; i <= RED_C; i++)
    out_color[i] = gamma_table[in_colors[i]];

  u32 out_color32;
  std::memcpy(&out_color32, out_color, sizeof(out_color32));
  return out_color32;
}

// For internal used only, return a non-normalized value, which saves work later.
static DOLPHIN_FORCE_INLINE yuv444 ConvertColorToYUV(u32 color)
{
  const u8 red = static_cast<u8>(color >> 24);
  const u8 green = static_cast<u8>(color >> 16);
  const u8 blue = static_cast<u8>(color >> 8);

  // GameCube/Wii uses the BT.601 standard algorithm for converting to YCbCr; see
  // http://www.equasys.de/colorconversion.html#YCbCr-RGBColorFormatConversion
  // These numbers were determined by hardware testing
  const u16 y = +66 * red + 129 * green + +25 * blue;
  const s16 u = -38 * red + -74 * green + 112 * blue;
  const s16 v = 112 * red + -94 * green + -18 * blue;
  const u8 y_round = static_cast<u8>((y >> 8) + ((y >> 7) & 1));
  const s8 u_round = static_cast<s8>((u >> 8) + ((u >> 7) & 1));
  const s8 v_round = static_cast<s8>((v >> 8) + ((v >> 7) & 1));
  return {y_round, u_round, v_round};
}

#if defined(_M_X86_64)
// GetColor, VerticalFilter, GammaCorrection and ConvertColorToYUV for the pixels x to x + 3 of row
// y, with the same integer operations (SSE2). Only for the formats that GetColor converts without
// an error (rgba6: RGBA6_Z24, otherwise RGB8_Z24, Z24 or RGB565_Z16).
static DOLPHIN_FORCE_INLINE void EncodeYUV4(yuv444* out, int x, u16 y_prev, u16 y, u16 y_next,
                                            bool rgba6, const std::array<int, 3>& weights,
                                            const GammaTable& gamma_table, bool gamma_identity)
{
  const __m128i zero = _mm_setzero_si128();
  const __m128i byte_mask = _mm_set1_epi32(0xff);
  // Colors as bytes a, b, g, r (the alpha byte isn't used below).
  const auto load = [&](u16 row) {
    const __m128i src =
        _mm_loadu_si128(reinterpret_cast<const __m128i*>(&efb[GetColorOffset(0, row) + x]));
    if (!rgba6)
      return _mm_slli_epi32(src, 8);
    const __m128i six = _mm_set1_epi32(0x3f);
    const auto channel = [&](int shift) {
      const __m128i v = _mm_and_si128(_mm_srli_epi32(src, shift), six);
      return _mm_or_si128(_mm_slli_epi32(v, 2), _mm_srli_epi32(v, 4));  // Convert6To8
    };
    return _mm_or_si128(
        _mm_or_si128(_mm_slli_epi32(channel(6), 8), _mm_slli_epi32(channel(12), 16)),
        _mm_slli_epi32(channel(18), 24));
  };
  const __m128i prev = load(y_prev);
  const __m128i cur = load(y);
  const __m128i next = load(y_next);

  // Vertical filter: (prev * w0 + cur * w1 + next * w2) >> 6 per channel, clamped to 255 (by the
  // saturating packs: the sums aren't negative).
  const __m128i w01 = _mm_set1_epi32((weights[0] & 0xffff) | (weights[1] << 16));
  const __m128i w2 = _mm_set1_epi32(weights[2] & 0xffff);
  const auto filter = [&](__m128i p, __m128i c, __m128i n) {
    // p, c, n: 16-bit channels of two pixels
    const __m128i lo = _mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(p, c), w01),
                                     _mm_madd_epi16(_mm_unpacklo_epi16(n, zero), w2));
    const __m128i hi = _mm_add_epi32(_mm_madd_epi16(_mm_unpackhi_epi16(p, c), w01),
                                     _mm_madd_epi16(_mm_unpackhi_epi16(n, zero), w2));
    return _mm_packs_epi32(_mm_srai_epi32(lo, 6), _mm_srai_epi32(hi, 6));
  };
  const __m128i filtered_01 = filter(_mm_unpacklo_epi8(prev, zero), _mm_unpacklo_epi8(cur, zero),
                                     _mm_unpacklo_epi8(next, zero));
  const __m128i filtered_23 = filter(_mm_unpackhi_epi8(prev, zero), _mm_unpackhi_epi8(cur, zero),
                                     _mm_unpackhi_epi8(next, zero));
  __m128i filtered = _mm_packus_epi16(filtered_01, filtered_23);

  if (!gamma_identity)
  {
    alignas(16) u8 bytes[16];
    _mm_store_si128(reinterpret_cast<__m128i*>(bytes), filtered);
    for (int i = 0; i < 16; i++)
      bytes[i] = gamma_table[bytes[i]];
    filtered = _mm_load_si128(reinterpret_cast<const __m128i*>(bytes));
  }

  // ConvertColorToYUV: r | g << 16 and b, as 16-bit factors for madd.
  const __m128i rg = _mm_or_si128(_mm_srli_epi32(filtered, 24),
                                  _mm_and_si128(filtered, _mm_set1_epi32(0x00ff0000)));
  const __m128i b = _mm_and_si128(_mm_srli_epi32(filtered, 8), byte_mask);
  const auto weigh = [&](s16 wr, s16 wg, s16 wb) {
    return _mm_add_epi32(
        _mm_madd_epi16(rg, _mm_set1_epi32(static_cast<u16>(wr) | (static_cast<u16>(wg) << 16))),
        _mm_madd_epi16(b, _mm_set1_epi32(static_cast<u16>(wb))));
  };
  const __m128i one = _mm_set1_epi32(1);
  // y is never negative, so the arithmetic shifts give the same result as for its u16.
  const auto round = [&](__m128i v) {
    return _mm_add_epi32(_mm_srai_epi32(v, 8), _mm_and_si128(_mm_srai_epi32(v, 7), one));
  };
  const __m128i yy = round(weigh(66, 129, 25));
  const __m128i uu = round(weigh(-38, -74, 112));
  const __m128i vv = round(weigh(112, -94, -18));
  // Low bytes of each lane: y in byte 0, u in byte 1, v in byte 2.
  const __m128i yuv = _mm_or_si128(
      _mm_or_si128(_mm_and_si128(yy, byte_mask), _mm_slli_epi32(_mm_and_si128(uu, byte_mask), 8)),
      _mm_slli_epi32(vv, 16));
  alignas(16) u32 packed[4];
  _mm_store_si128(reinterpret_cast<__m128i*>(packed), yuv);
  for (int i = 0; i < 4; i++)
    std::memcpy(&out[i], &packed[i], sizeof(yuv444));
}
#endif

static u32 GetDepth(u16 x, u16 y)
{
  const BPMemory& bp = bpmem;
  u32 offset = GetDepthOffset(x, y);
  return GetPixelDepth(bp, offset);
}

u8* GetPixelPointer(u16 x, u16 y, bool depth)
{
  if (depth)
    return reinterpret_cast<u8*>(&efb[GetDepthOffset(x, y)]);
  return reinterpret_cast<u8*>(&efb[GetColorOffset(x, y)]);
}

void EncodeXFB(u8* xfb_in_ram, u32 memory_stride, const MathUtil::Rectangle<int>& source_rect,
               float y_scale, float gamma)
{
  if (!xfb_in_ram)
  {
    WARN_LOG_FMT(VIDEO, "Tried to copy to invalid XFB address");
    return;
  }

  const int left = source_rect.left;
  const int right = source_rect.right;
  const int width = right - left;
  const BPMemory& bp = bpmem;
  const bool clamp_top = bp.triggerEFBCopy.clamp_top;
  const bool clamp_bottom = bp.triggerEFBCopy.clamp_bottom;
  const float gamma_rcp = 1.0f / gamma;
  const GammaTable gamma_table = MakeGammaTable(gamma_rcp);
  const std::array<int, 3> filter_weights = GetVerticalFilterWeights(
      bp.copyfilter.GetCoefficients(), Config::Get(Config::GFX_ENHANCE_DISABLE_COPY_FILTER));

  // this assumes copies will always start on an even (YU) pixel and the
  // copy always has an even width, which might not be true.
  if (left & 1 || right & 1)
  {
    WARN_LOG_FMT(VIDEO, "Trying to copy XFB to from unaligned EFB source");
    // this will show up as wrongly encoded
  }

  static std::vector<yuv422_packed> source;
  source.resize(EFB_WIDTH * EFB_HEIGHT);

#if defined(_M_X86_64)
  // EncodeYUV4 handles the pixel formats that GetColor converts without an error.
  const PixelFormat format = bp.zcontrol.pixel_format;
  const bool rgba6 = format == PixelFormat::RGBA6_Z24;
  const bool simd_format = rgba6 || format == PixelFormat::RGB8_Z24 || format == PixelFormat::Z24 ||
                           format == PixelFormat::RGB565_Z16;
  bool gamma_identity = true;
  for (int value = 0; value < 256; value++)
    gamma_identity &= gamma_table[value] == value;
#endif

  // Rows are independent of each other, so they're split between the rasterizer threads.
  const auto encode_rows = [&](int index, int count) {
    // Scanline buffer, leave room for borders
    yuv444 scanline[EFB_WIDTH + 2];

    for (int y = source_rect.top; y < source_rect.bottom; y++)
    {
      if (count > 1 && (((y - source_rect.top) >> 1) % count) != index)
        continue;
      yuv422_packed* src_ptr = &source[(y - source_rect.top) * memory_stride];

      // Clamping behavior
      //   NOTE: when the clamp bits aren't set, the hardware will happily read beyond the EFB,
      //         which returns random garbage from the empty bus (confirmed by hardware tests).
      //
      //         In our implementation, the garbage just so happens to be the top or bottom row.
      //         Statistically, that could happen.
      const u16 y_prev = static_cast<u16>(std::max(clamp_top ? source_rect.top : 0, y - 1));
      const u16 y_next = static_cast<u16>(
          std::min<int>((clamp_bottom ? source_rect.bottom : EFB_HEIGHT) - 1, y + 1));

      // Get a scanline of YUV pixels in 4:4:4 format
      {
        int i = 1, x = left;
#if defined(_M_X86_64)
        if (simd_format)
        {
          for (; x + 4 <= right; i += 4, x += 4)
            EncodeYUV4(&scanline[i], x, y_prev, y, y_next, rgba6, filter_weights, gamma_table,
                       gamma_identity);
        }
#endif
        for (; x < right; i++, x++)
        {
          // Get RGB colors
          std::array<u32, 3> colors = {{GetColor(x, y_prev), GetColor(x, y), GetColor(x, y_next)}};

          // Vertical Filter (Multisampling resolve, deflicker, brightness)
          u32 filtered = VerticalFilter(colors, filter_weights);

          // Gamma correction happens here.
          filtered = GammaCorrection(filtered, gamma_table);

          scanline[i] = ConvertColorToYUV(filtered);
        }
      }

      // Flipper clamps the border colors
      scanline[0] = scanline[1];
      scanline[width + 1] = scanline[width];

      // And Downsample them to 4:2:2. (The scanline and the row that is written both start at the
      // left edge of the source rectangle, wherever that is in the EFB.)
      for (int i = 1; i <= width; i += 2)
      {
        // YU pixel
        src_ptr[i - 1].Y = scanline[i].Y + 16;
        // we mix our color differences in 10 bit space so it will round more accurately
        // U[i] = 1/4 * U[i-1] + 1/2 * U[i] + 1/4 * U[i+1]
        src_ptr[i - 1].UV =
            128 + ((scanline[i - 1].U + (scanline[i].U << 1) + scanline[i + 1].U) >> 2);

        // YV pixel
        src_ptr[i].Y = scanline[i + 1].Y + 16;
        // V[i] = 1/4 * V[i-1] + 1/2 * V[i] + 1/4 * V[i+1]
        src_ptr[i].UV = 128 + ((scanline[i - 1].V + (scanline[i].V << 1) + scanline[i + 1].V) >> 2);
      }
    }
  };
  // A row of an odd width ends with a pixel pair whose second pixel is the first pixel of the next
  // row (the stride is the width), which that row then overwrites if the rows are written in order.
  const bool in_order = memory_stride < ((u32(width) + 1) & ~1u);
  Rasterizer::RunParallel(encode_rows,
                          in_order ? 0 : u32(width) * u32(source_rect.GetHeight()));

  const int src_width = source_rect.GetWidth();
  const int src_height = source_rect.GetHeight();
  const int dst_width = src_width;
  const int dst_height = src_height * y_scale;

  SW::CopyRegion(source.data(), src_width, src_height, reinterpret_cast<yuv422_packed*>(xfb_in_ram),
                 dst_width, dst_height);
}

bool ZCompare(const BPMemory& bp, u16 x, u16 y, u32 z)
{
  u32 offset = GetDepthOffset(x, y);
  u32 depth = GetPixelDepth(bp, offset);

  bool pass;

  switch (bp.zmode.func)
  {
  case CompareMode::Never:
    pass = false;
    break;
  case CompareMode::Less:
    pass = z < depth;
    break;
  case CompareMode::Equal:
    pass = z == depth;
    break;
  case CompareMode::LEqual:
    pass = z <= depth;
    break;
  case CompareMode::Greater:
    pass = z > depth;
    break;
  case CompareMode::NEqual:
    pass = z != depth;
    break;
  case CompareMode::GEqual:
    pass = z >= depth;
    break;
  case CompareMode::Always:
    pass = true;
    break;
  default:
    pass = false;
    ERROR_LOG_FMT(VIDEO, "Bad Z compare mode {}", bp.zmode.func);
    break;
  }

  if (pass && bp.zmode.update_enable)
  {
    SetPixelDepth(bp, offset, z);
  }

  return pass;
}

void BlendTevBlock(const BPMemory& bp, u16 x, u16 y, const u8 (*colors)[4], u32 mask)
{
#if defined(_M_X86_64)
  const PixelFormat format = bp.zcontrol.pixel_format;
  const bool rgba6 = format == PixelFormat::RGBA6_Z24;
  if (rgba6 || format == PixelFormat::RGB8_Z24 || format == PixelFormat::Z24 ||
      format == PixelFormat::RGB565_Z16)
  {
    u32* const row0 = &efb[GetColorOffset(x, y)];
    u32* const row1 = &efb[GetColorOffset(x, y + 1)];
    const __m128i old = _mm_unpacklo_epi64(_mm_loadl_epi64(reinterpret_cast<const __m128i*>(row0)),
                                           _mm_loadl_epi64(reinterpret_cast<const __m128i*>(row1)));
    // Bytes a, b, g, r of each pixel, as in BlendTev.
    const __m128i src = _mm_loadu_si128(reinterpret_cast<const __m128i*>(colors));
    const __m128i six_bits = _mm_set1_epi32(0x3f);

    // GetPixelColor
    __m128i dst;
    if (rgba6)
    {
      const __m128i fields = _mm_or_si128(
          _mm_or_si128(_mm_and_si128(old, six_bits),
                       _mm_slli_epi32(_mm_and_si128(_mm_srli_epi32(old, 6), six_bits), 8)),
          _mm_or_si128(_mm_slli_epi32(_mm_and_si128(_mm_srli_epi32(old, 12), six_bits), 16),
                       _mm_slli_epi32(_mm_and_si128(_mm_srli_epi32(old, 18), six_bits), 24)));
      // Convert6To8 for each byte (each at most 63, so nothing crosses into the next byte)
      dst = _mm_or_si128(_mm_slli_epi32(fields, 2),
                         _mm_and_si128(_mm_srli_epi32(fields, 4), _mm_set1_epi32(0x03030303)));
    }
    else
    {
      dst = _mm_or_si128(_mm_set1_epi32(0xff), _mm_slli_epi32(old, 8));
    }

    const __m128i ones = _mm_set1_epi32(-1);
    __m128i result;
    if (bp.blendmode.blend_enable)
    {
      if (bp.blendmode.subtract)
      {
        // SubtractBlend
        result = _mm_subs_epu8(dst, src);
      }
      else
      {
        // BlendColor
        const __m128i alpha_bytes =
            _mm_setr_epi8(0, 0, 0, 0, 4, 4, 4, 4, 8, 8, 8, 8, 12, 12, 12, 12);
        const __m128i src_alpha = _mm_shuffle_epi8(src, alpha_bytes);
        const __m128i dst_alpha = _mm_shuffle_epi8(dst, alpha_bytes);
        __m128i src_factor;
        switch (bp.blendmode.src_factor)
        {
        case SrcBlendFactor::Zero:
          src_factor = _mm_setzero_si128();
          break;
        case SrcBlendFactor::One:
          src_factor = ones;
          break;
        case SrcBlendFactor::DstClr:
          src_factor = dst;
          break;
        case SrcBlendFactor::InvDstClr:
          src_factor = _mm_xor_si128(dst, ones);
          break;
        case SrcBlendFactor::SrcAlpha:
          src_factor = src_alpha;
          break;
        case SrcBlendFactor::InvSrcAlpha:
          src_factor = _mm_xor_si128(src_alpha, ones);
          break;
        case SrcBlendFactor::DstAlpha:
          src_factor = dst_alpha;
          break;
        case SrcBlendFactor::InvDstAlpha:
        default:
          src_factor = _mm_xor_si128(dst_alpha, ones);
          break;
        }
        __m128i dst_factor;
        switch (bp.blendmode.dst_factor)
        {
        case DstBlendFactor::Zero:
          dst_factor = _mm_setzero_si128();
          break;
        case DstBlendFactor::One:
          dst_factor = ones;
          break;
        case DstBlendFactor::SrcClr:
          dst_factor = src;
          break;
        case DstBlendFactor::InvSrcClr:
          dst_factor = _mm_xor_si128(src, ones);
          break;
        case DstBlendFactor::SrcAlpha:
          dst_factor = src_alpha;
          break;
        case DstBlendFactor::InvSrcAlpha:
          dst_factor = _mm_xor_si128(src_alpha, ones);
          break;
        case DstBlendFactor::DstAlpha:
          dst_factor = dst_alpha;
          break;
        case DstBlendFactor::InvDstAlpha:
        default:
          dst_factor = _mm_xor_si128(dst_alpha, ones);
          break;
        }
        // (src * sf + dst * df) >> 8 with each factor + its top bit (0 to 256), clamped to 255
        const __m128i zero = _mm_setzero_si128();
        const auto widen_factor = [](__m128i f) { return _mm_add_epi16(f, _mm_srli_epi16(f, 7)); };
        const __m128i sf_lo = widen_factor(_mm_unpacklo_epi8(src_factor, zero));
        const __m128i sf_hi = widen_factor(_mm_unpackhi_epi8(src_factor, zero));
        const __m128i df_lo = widen_factor(_mm_unpacklo_epi8(dst_factor, zero));
        const __m128i df_hi = widen_factor(_mm_unpackhi_epi8(dst_factor, zero));
        const __m128i s_lo = _mm_unpacklo_epi8(src, zero);
        const __m128i s_hi = _mm_unpackhi_epi8(src, zero);
        const __m128i d_lo = _mm_unpacklo_epi8(dst, zero);
        const __m128i d_hi = _mm_unpackhi_epi8(dst, zero);
        const auto sums = [](__m128i s, __m128i d, __m128i sf, __m128i df, bool high) {
          const __m128i colors = high ? _mm_unpackhi_epi16(s, d) : _mm_unpacklo_epi16(s, d);
          const __m128i factors = high ? _mm_unpackhi_epi16(sf, df) : _mm_unpacklo_epi16(sf, df);
          return _mm_srli_epi32(_mm_madd_epi16(colors, factors), 8);
        };
        const __m128i r0 = sums(s_lo, d_lo, sf_lo, df_lo, false);
        const __m128i r1 = sums(s_lo, d_lo, sf_lo, df_lo, true);
        const __m128i r2 = sums(s_hi, d_hi, sf_hi, df_hi, false);
        const __m128i r3 = sums(s_hi, d_hi, sf_hi, df_hi, true);
        result = _mm_packus_epi16(_mm_packs_epi32(r0, r1), _mm_packs_epi32(r2, r3));
      }
    }
    else if (bp.blendmode.logic_op_enable)
    {
      // LogicBlend
      switch (bp.blendmode.logic_mode)
      {
      case LogicOp::Clear:
        result = _mm_setzero_si128();
        break;
      case LogicOp::And:
        result = _mm_and_si128(src, dst);
        break;
      case LogicOp::AndReverse:
        result = _mm_andnot_si128(dst, src);
        break;
      case LogicOp::Copy:
        result = src;
        break;
      case LogicOp::AndInverted:
        result = _mm_andnot_si128(src, dst);
        break;
      case LogicOp::NoOp:
        result = dst;
        break;
      case LogicOp::Xor:
        result = _mm_xor_si128(src, dst);
        break;
      case LogicOp::Or:
        result = _mm_or_si128(src, dst);
        break;
      case LogicOp::Nor:
        result = _mm_xor_si128(_mm_or_si128(src, dst), ones);
        break;
      case LogicOp::Equiv:
        result = _mm_xor_si128(_mm_xor_si128(src, dst), ones);
        break;
      case LogicOp::Invert:
        result = _mm_xor_si128(dst, ones);
        break;
      case LogicOp::OrReverse:
        result = _mm_or_si128(src, _mm_xor_si128(dst, ones));
        break;
      case LogicOp::CopyInverted:
        result = _mm_xor_si128(src, ones);
        break;
      case LogicOp::OrInverted:
        result = _mm_or_si128(_mm_xor_si128(src, ones), dst);
        break;
      case LogicOp::Nand:
        result = _mm_xor_si128(_mm_and_si128(src, dst), ones);
        break;
      case LogicOp::Set:
      default:
        result = ones;
        break;
      }
    }
    else
    {
      result = src;
    }

    if (bp.dstalpha.enable)
    {
      result = _mm_or_si128(_mm_andnot_si128(_mm_set1_epi32(0xff), result),
                            _mm_set1_epi32(static_cast<s32>(bp.dstalpha.alpha.Value())));
    }

    __m128i updated;
    if (bp.blendmode.color_update)
    {
      if (bp.blendmode.dither && rgba6)
      {
        // Dither: the color channels, with the 2x2 Bayer matrix value of each pixel (x and y
        // are even). Every step stays within a byte.
        const __m128i dither = _mm_setr_epi32(0, 0x02020200, 0x03030300, 0x01010100);
        const __m128i rgb = _mm_and_si128(result, _mm_set1_epi32(static_cast<s32>(0xffffff00)));
        const __m128i top_bits = _mm_and_si128(_mm_srli_epi32(rgb, 6), _mm_set1_epi32(0x03030300));
        const __m128i dithered = _mm_and_si128(_mm_add_epi32(_mm_sub_epi32(rgb, top_bits), dither),
                                               _mm_set1_epi32(0xfcfcfc00));
        result = _mm_or_si128(_mm_and_si128(result, _mm_set1_epi32(0xff)), dithered);
      }
      if (rgba6)
      {
        __m128i value = _mm_or_si128(
            _mm_or_si128(_mm_and_si128(_mm_srli_epi32(result, 4), _mm_set1_epi32(0x00000fc0)),
                         _mm_and_si128(_mm_srli_epi32(result, 6), _mm_set1_epi32(0x0003f000))),
            _mm_and_si128(_mm_srli_epi32(result, 8), _mm_set1_epi32(0x00fc0000)));
        if (bp.blendmode.alpha_update)
        {
          value = _mm_or_si128(value, _mm_and_si128(_mm_srli_epi32(result, 2), six_bits));
        }
        else
        {
          value = _mm_or_si128(value, _mm_and_si128(old, six_bits));
        }
        updated = value;
      }
      else
      {
        updated = _mm_srli_epi32(result, 8);
      }
    }
    else if (bp.blendmode.alpha_update)
    {
      if (!rgba6)
        return;
      updated = _mm_or_si128(_mm_andnot_si128(six_bits, old),
                             _mm_and_si128(_mm_srli_epi32(result, 2), six_bits));
    }
    else
    {
      return;
    }

    const __m128i lane_bits = _mm_setr_epi32(1, 2, 4, 8);
    const __m128i in_mask = _mm_cmpeq_epi32(
        _mm_and_si128(_mm_set1_epi32(static_cast<s32>(mask)), lane_bits), lane_bits);
    updated = _mm_blendv_epi8(old, updated, in_mask);
    _mm_storel_epi64(reinterpret_cast<__m128i*>(row0), updated);
    _mm_storel_epi64(reinterpret_cast<__m128i*>(row1), _mm_unpackhi_epi64(updated, updated));
    return;
  }
#endif

  for (u32 i = 0; i < 4; i++)
  {
    if ((mask >> i) & 1)
    {
      u8 color[4];
      std::memcpy(color, colors[i], sizeof(color));
      BlendTev(bp, static_cast<u16>(x + (i & 1)), static_cast<u16>(y + (i >> 1)), color);
    }
  }
}

u32 ZCompareBlock(const BPMemory& bp, u16 x, u16 y, const s32* z, u32 mask)
{
#if defined(_M_X86_64)
  const PixelFormat format = bp.zcontrol.pixel_format;
  const CompareMode func = bp.zmode.func;
  // The formats whose depth is the 24 bits of the pixel (see GetPixelDepth, SetPixelDepth).
  if (format == PixelFormat::RGB8_Z24 || format == PixelFormat::RGBA6_Z24 ||
      format == PixelFormat::Z24 || format == PixelFormat::RGB565_Z16)
  {
    u32* const row0 = &efb[GetDepthOffset(x, y)];
    u32* const row1 = &efb[GetDepthOffset(x, y + 1)];
    const __m128i depth =
        _mm_unpacklo_epi64(_mm_loadl_epi64(reinterpret_cast<const __m128i*>(row0)),
                           _mm_loadl_epi64(reinterpret_cast<const __m128i*>(row1)));
    const __m128i z_values = _mm_loadu_si128(reinterpret_cast<const __m128i*>(z));
    // Unsigned comparisons, as in ZCompare.
    const __m128i bias = _mm_set1_epi32(INT32_MIN);
    const __m128i z_biased = _mm_xor_si128(z_values, bias);
    const __m128i depth_biased = _mm_xor_si128(depth, bias);
    const __m128i less = _mm_cmpgt_epi32(depth_biased, z_biased);
    const __m128i greater = _mm_cmpgt_epi32(z_biased, depth_biased);
    const __m128i equal = _mm_cmpeq_epi32(z_values, depth);
    const __m128i ones = _mm_set1_epi32(-1);
    __m128i pass;
    switch (func)
    {
    case CompareMode::Never:
      pass = _mm_setzero_si128();
      break;
    case CompareMode::Less:
      pass = less;
      break;
    case CompareMode::Equal:
      pass = equal;
      break;
    case CompareMode::LEqual:
      pass = _mm_xor_si128(greater, ones);
      break;
    case CompareMode::Greater:
      pass = greater;
      break;
    case CompareMode::NEqual:
      pass = _mm_xor_si128(equal, ones);
      break;
    case CompareMode::GEqual:
      pass = _mm_xor_si128(less, ones);
      break;
    case CompareMode::Always:
    default:
      // (CompareMode has no other values.)
      pass = ones;
      break;
    }
    const __m128i lane_bits = _mm_setr_epi32(1, 2, 4, 8);
    const __m128i in_mask = _mm_cmpeq_epi32(
        _mm_and_si128(_mm_set1_epi32(static_cast<s32>(mask)), lane_bits), lane_bits);
    pass = _mm_and_si128(pass, in_mask);
    const u32 pass_bits = static_cast<u32>(_mm_movemask_ps(_mm_castsi128_ps(pass)));

    if (pass_bits != 0 && bp.zmode.update_enable)
    {
      const __m128i updated =
          _mm_blendv_epi8(depth, _mm_and_si128(z_values, _mm_set1_epi32(0x00ffffff)), pass);
      _mm_storel_epi64(reinterpret_cast<__m128i*>(row0), updated);
      _mm_storel_epi64(reinterpret_cast<__m128i*>(row1), _mm_unpackhi_epi64(updated, updated));
    }
    return pass_bits;
  }
#endif

  u32 pass_bits = 0;
  for (u32 i = 0; i < 4; i++)
  {
    if (((mask >> i) & 1) != 0 && ZCompare(bp, static_cast<u16>(x + (i & 1)),
                                           static_cast<u16>(y + (i >> 1)), static_cast<u32>(z[i])))
    {
      pass_bits |= 1u << i;
    }
  }
  return pass_bits;
}

void ReadBlockRaw(u16 x, u16 y, u32* values)
{
  for (u32 i = 0; i < 4; i++)
  {
    const u16 px = static_cast<u16>(x + (i & 1));
    const u16 py = static_cast<u16>(y + (i >> 1));
    values[i] = efb[GetColorOffset(px, py)];
    values[4 + i] = efb[GetDepthOffset(px, py)];
  }
}

void WriteBlockRaw(u16 x, u16 y, const u32* values)
{
  for (u32 i = 0; i < 4; i++)
  {
    const u16 px = static_cast<u16>(x + (i & 1));
    const u16 py = static_cast<u16>(y + (i >> 1));
    efb[GetColorOffset(px, py)] = values[i];
    efb[GetDepthOffset(px, py)] = values[4 + i];
  }
}

u32 GetPerfQueryResult(PerfQueryType type)
{
  return perf_values[type];
}

void ResetPerfQuery()
{
  perf_values = {};
}

// NOTE: hardware doesn't process individual pixels but quads instead.
// Current software renderer architecture works on pixels though, so
// we have this "quad" hack here to only increment the registers on
// every fourth rendered pixel
static std::array<u32, PQ_NUM_MEMBERS> perf_quad;

void IncPerfCounterQuadCount(PerfQueryType type)
{
  AddPerfCounterQuadCalls(type, 1);
}

// Equivalent to calling IncPerfCounterQuadCount(type) num_calls times.
void AddPerfCounterQuadCalls(PerfQueryType type, u32 num_calls)
{
  const u64 total = u64(perf_quad[type]) + num_calls;
  perf_values[type] += static_cast<u32>(total / 3);
  perf_quad[type] = static_cast<u32>(total % 3);
}
}  // namespace EfbInterface

namespace SW
{

void SWEFBInterface::ReinterpretPixelData(FramebufferManager* framebuffer_manager,
                                          EFBReinterpretType convtype)
{
}

void SWEFBInterface::PokeColor(FramebufferManager* framebuffer_manager, u16 x, u16 y, u32 color)
{
}

void SWEFBInterface::PokeDepth(FramebufferManager* framebuffer_manager, u16 x, u16 y, u32 depth)
{
}

u32 SWEFBInterface::PeekColorInternal(FramebufferManager* framebuffer_manager, u16 x, u16 y)
{
  // This is called on the CPU thread.
  Rasterizer::WaitForIdle();

  u32 color = EfbInterface::GetColor(x, y);

  // In RGB565_Z16 mode the EFB is kept with 8 bits per channel (like the hardware backends do),
  // but the console's EFB holds 5/6/5 bits, so return what reading it would give (as the hardware
  // backends do, see RGBA8ToRGB565ToRGBA8).
  if (bpmem.zcontrol.pixel_format == PixelFormat::RGB565_Z16)
  {
    const u32 r = Convert5To8(static_cast<u8>(color >> 24) >> 3);
    const u32 g = Convert6To8(static_cast<u8>(color >> 16) >> 2);
    const u32 b = Convert5To8(static_cast<u8>(color >> 8) >> 3);
    color = (r << 24) | (g << 16) | (b << 8) | (color & 0xff);
  }

  // rgba to argb
  u32 value = (color >> 8) | (color & 0xff) << 24;

  return value;
}

u32 SWEFBInterface::PeekDepthInternal(FramebufferManager* framebuffer_manager, u16 x, u16 y)
{
  // This is called on the CPU thread.
  Rasterizer::WaitForIdle();

  const u32 depth = EfbInterface::GetDepth(x, y);
  // In RGB565_Z16 mode, peeks return a 16-bit depth in the selected Z16 format. The depth buffer
  // is kept with 24 bits, as in the hardware backends (fixes lens flares showing through ships in
  // the Rogue Squadron 3 cutscenes there).
  if (bpmem.zcontrol.pixel_format == PixelFormat::RGB565_Z16)
    return CompressZ16(depth, bpmem.zcontrol.zformat);
  return depth;
}

}  // namespace SW
