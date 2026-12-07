// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "Common/CommonTypes.h"
#include "Common/MathUtil.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/EFBInterface.h"
#include "VideoCommon/PerfQueryBase.h"

namespace EfbInterface
{
// xfb color format - packed so the compiler doesn't mess with alignment
#pragma pack(push, 1)
struct yuv422_packed
{
  u8 Y;
  u8 UV;
};
#pragma pack(pop)

// But this struct is only used internally, so we could optimise alignment
struct yuv444
{
  u8 Y;
  s8 U;
  s8 V;
};

enum
{
  ALP_C,
  BLU_C,
  GRN_C,
  RED_C
};

// color order is ABGR in order to emulate RGBA on little-endian hardware

// does full blending of an incoming pixel
void BlendTev(const BPMemory& bp, u16 x, u16 y, u8* color);
// BlendTev for the pixels (x + (i & 1), y + (i >> 1)) of a 2x2 block (x and y even) whose bit i
// is set in mask, with colors[i].
void BlendTevBlock(const BPMemory& bp, u16 x, u16 y, const u8 (*colors)[4], u32 mask);

// compare z at location x,y
// writes it if it passes
// returns result of compare.
bool ZCompare(const BPMemory& bp, u16 x, u16 y, u32 z);

// ZCompare for the pixels (x + (i & 1), y + (i >> 1)) of a 2x2 block (x and y even) whose bit i
// is set in mask, with z[i]: returns the bits of the pixels that pass.
u32 ZCompareBlock(const BPMemory& bp, u16 x, u16 y, const s32* z, u32 mask);

// The stored colors (values[0-3]) and depths (values[4-7]) of the pixels of a 2x2 block, in the
// order (x, y), (x + 1, y), (x, y + 1), (x + 1, y + 1). For checking (see Rasterizer).
void ReadBlockRaw(u16 x, u16 y, u32* values);
void WriteBlockRaw(u16 x, u16 y, const u32* values);

// sets the color and alpha
void SetColor(u16 x, u16 y, u8* color);
void SetDepth(u16 x, u16 y, u32 depth);
void SetColor(const BPMemory& bp, u16 x, u16 y, u8* color);
void SetDepth(const BPMemory& bp, u16 x, u16 y, u32 depth);

// Each EFB pixel is stored as a little-endian u32 holding its 24 bits (the top byte is 0). Rows
// are EFB_WIDTH pixels long, and the depth buffer follows the color buffer.
constexpr int EFB_BYTES_PER_PIXEL = 4;
u8* GetPixelPointer(u16 x, u16 y, bool depth);

void EncodeXFB(u8* xfb_in_ram, u32 memory_stride, const MathUtil::Rectangle<int>& source_rect,
               float y_scale, float gamma);

u32 GetPerfQueryResult(PerfQueryType type);
void ResetPerfQuery();
void IncPerfCounterQuadCount(PerfQueryType type);
void AddPerfCounterQuadCalls(PerfQueryType type, u32 num_calls);
}  // namespace EfbInterface

namespace SW
{
class SWEFBInterface final : public EFBInterfaceBase
{
  void ReinterpretPixelData(FramebufferManager* framebuffer_manager,
                            EFBReinterpretType convtype) override;

  void PokeColor(FramebufferManager* framebuffer_manager, u16 x, u16 y, u32 color) override;
  void PokeDepth(FramebufferManager* framebuffer_manager, u16 x, u16 y, u32 depth) override;

  u32 PeekColorInternal(FramebufferManager* framebuffer_manager, u16 x, u16 y) override;
  u32 PeekDepthInternal(FramebufferManager* framebuffer_manager, u16 x, u16 y) override;
};
}  // namespace SW
