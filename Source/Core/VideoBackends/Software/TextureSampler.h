// Copyright 2008 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <vector>

#include "Common/CommonTypes.h"

struct BatchState;

namespace TextureSampler
{
// A mip level of a texture, decoded to 4 bytes per texel (as output by TexDecoder_DecodeTexel).
struct DecodedLevel
{
  std::vector<u32> texels;
  int width;
  int height;
  u64 last_used_batch = 0;
};

// Decodes (or finds in the cache) every texture level that the batch may sample, and stores
// them in state.tex_levels. Called on the GPU thread when a batch is submitted.
void ResolveTextures(BatchState& state);

// Eviction may only happen while no batch that uses the cache is in flight.
bool NeedsEviction();
void Evict();
// Frees all decoded textures.
void ClearCache();

void Sample(const BatchState& state, s32 s, s32 t, s32 lod, bool linear, u8 texmap, u8* sample);

void SampleMip(const BatchState& state, s32 s, s32 t, s32 mip, bool linear, u8 texmap,
               u8* sample);

enum
{
  RED_SMP,
  GRN_SMP,
  BLU_SMP,
  ALP_SMP
};
}  // namespace TextureSampler
