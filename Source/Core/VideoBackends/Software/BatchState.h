// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

#include "Common/CommonTypes.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/ConstantManager.h"

namespace TextureSampler
{
struct DecodedLevel;

// Highest mip level the sampler can access: LODs are clamped to at most 255 (s4.4), and
// mipmapping may access the level after the base one.
constexpr int MAX_MIP_LEVELS = (255 >> 4) + 2;
}  // namespace TextureSampler

namespace Rasterizer
{
struct CarrySnapshot;
}

// A snapshot of all GPU state that rasterizing a batch depends on. Per-pixel code reads only this
// (never the live bpmem/xfmem/constants), so batches can be rasterized after the GPU thread has
// moved on.
struct BatchState
{
  BPMemory bp;

  // Pixel shader constants (TEV register initial values and konst colors)
  std::array<int4, 4> colors;
  std::array<int4, 4> kcolors;

  float viewport_wd;

  // The texture LOD calculation of each TEV stage that samples a texture (decoded from bp, see
  // CalculateLOD in Rasterizer.cpp).
  struct LodProgram
  {
    u8 stage;
    u8 texcoord;
    bool diagonal;
    bool min_linear;
    bool mag_linear;
    s32 bias;
    s32 min_lod;
    s32 max_lod;
  };
  std::array<LodProgram, 16> lod_programs;
  u32 num_lod_programs;

  // Texture levels for each texmap that the batch may sample, resolved when the batch is
  // submitted. nullptr for levels that can't be sampled.
  std::array<std::array<const TextureSampler::DecodedLevel*, TextureSampler::MAX_MIP_LEVELS>, 8>
      tex_levels;

  // Whether pixels may read Tev/raster state left over from the previously drawn pixel, which
  // requires rasterizing in submission order on a single thread.
  bool reads_carried_state;

  // For batches whose pixels only read left-over state that the batch itself never writes: the
  // state a single-threaded rasterizer would have when starting the batch, which every thread
  // loads before rasterizing it. nullptr otherwise.
  const Rasterizer::CarrySnapshot* carry;

  // The GPU thread's host floating-point control state (rounding mode, denormal flushing) when the
  // batch was submitted, which the worker threads use while rasterizing it, so that they compute
  // the same results as the GPU thread would (in single-core mode it has the emulated CPU's mode).
  u64 float_control;
};
