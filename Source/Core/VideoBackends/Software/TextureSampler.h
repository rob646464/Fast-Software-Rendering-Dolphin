// Copyright 2008 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <vector>

#include "Common/CommonTypes.h"
#include "Common/Intrinsics.h"

struct BatchState;

namespace TextureSampler
{
// A mip level of a texture, decoded to 4 bytes per texel (as output by TexDecoder_DecodeTexel).
struct DecodedLevel
{
  // width * height texels, owned by the cache. Nothing here changes while a batch can sample
  // the level.
  const u32* texels;
  int width;
  int height;
};

// Decodes (or finds in the cache) every texture level that the batch may sample, and stores
// them in state.tex_levels. Called on the GPU thread when a batch is submitted.
void ResolveTextures(BatchState& state);

// Eviction may only happen on the GPU thread while no batch that uses the cache is in flight
// (and not between ResolveTextures and the submission of its batch).
// NeedsEviction: the cache is so far over its usual size that it's worth waiting for that.
bool NeedsEviction();
void Evict();
// Evicts the least recently used levels if the cache is over its usual size. Cheap when it
// isn't, so this is called wherever the rasterizer is idle anyway (see Rasterizer::Sync).
void Trim();
// Frees all decoded textures.
void ClearCache();

void Sample(const BatchState& state, s32 s, s32 t, s32 lod, bool linear, u8 texmap, u8* sample);

void SampleMip(const BatchState& state, s32 s, s32 t, s32 mip, bool linear, u8 texmap,
               u8* sample);

#if defined(_M_X86_64)
// Sample for 4 pixels with the same lod and linear (the pixels of a 2x2 block), with the same
// results: s and t hold the coordinates of each pixel, and each 32-bit lane of the result holds the
// 4 bytes that Sample writes to sample[0..3]. Needs SSE4.1.
__m128i Sample4(const BatchState& state, __m128i s, __m128i t, s32 lod, bool linear, u8 texmap);
#endif

enum
{
  RED_SMP,
  GRN_SMP,
  BLU_SMP,
  ALP_SMP
};
}  // namespace TextureSampler
