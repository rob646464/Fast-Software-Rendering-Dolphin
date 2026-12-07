#pragma once

#include <algorithm>
#include <memory>
#include "VideoBackends/Software/Rasterizer.h"
#include "VideoBackends/Software/SWTexture.h"
#include "VideoBackends/Software/TextureEncoder.h"
#include "VideoCommon/TextureCacheBase.h"

namespace SW
{
class TextureCache : public TextureCacheBase
{
protected:
  // TextureEncoder writes EFB copies to CPU memory directly.
  std::unique_ptr<AbstractStagingTexture>
  CreateEFBCopyStagingTexture(const TextureConfig& config) override
  {
    return std::make_unique<SWStagingTexture>(StagingTextureType::Readback, config);
  }
  void CopyEFB(AbstractStagingTexture* dst, FramebufferManager*, const EFBCopyParams& params,
               u32 native_width, u32 bytes_per_row, u32 num_blocks_y, u32 memory_stride,
               const MathUtil::Rectangle<int>& src_rect, bool scale_by_half, bool linear_filter,
               float y_scale, float gamma, bool clamp_top, bool clamp_bottom,
               const std::array<u32, 3>& filter_coefficients) override
  {
    TextureEncoder::Encode(dst, params, native_width, bytes_per_row, num_blocks_y, memory_stride,
                           src_rect, scale_by_half, y_scale, gamma);
  }
  void CopyEFBToCacheEntry(RcTcacheEntry& entry, bool is_depth_copy,
                           const MathUtil::Rectangle<int>& src_rect, bool scale_by_half,
                           bool linear_filter, EFBCopyFormat dst_format, bool is_intensity,
                           float gamma, bool clamp_top, bool clamp_bottom,
                           const std::array<u32, 3>& filter_coefficients) override
  {
    // TODO: If we ever want to "fake" vram textures, we would need to implement this
  }
  // Rows are decoded independently, so split them up among the helper threads (which are idle
  // when the XFB is presented).
  void DecodeXFB(u8* dst, const u8* src, u32 width, u32 height, u32 stride) override
  {
    constexpr u32 ROWS_PER_CHUNK = 32;
    const u32 num_chunks = (height + ROWS_PER_CHUNK - 1) / ROWS_PER_CHUNK;
    if (!Rasterizer::HasChunkHelpers() || num_chunks < 2)
    {
      TexDecoder_DecodeXFB(dst, src, width, height, stride);
      return;
    }
    const auto decode_chunk = [&](u32 chunk) {
      const u32 first = chunk * ROWS_PER_CHUNK;
      const u32 rows = std::min(ROWS_PER_CHUNK, height - first);
      TexDecoder_DecodeXFB(dst + size_t(first) * width * sizeof(u32), src + size_t(first) * stride,
                           width, rows, stride);
    };
    if (Rasterizer::StartChunks(decode_chunk, num_chunks))
    {
      Rasterizer::FinishChunks();
    }
    else
    {
      for (u32 chunk = 0; chunk < num_chunks; chunk++)
        decode_chunk(chunk);
    }
  }
};

}  // namespace SW
