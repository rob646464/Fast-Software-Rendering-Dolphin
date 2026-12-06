// Copyright 2008 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <functional>

#include "Common/CommonTypes.h"

struct OutputVertexData;

namespace Rasterizer
{
void Init();
void Shutdown();

// All triangles drawn between BeginBatch and EndBatch share the same GPU state. Rasterization may
// happen on other threads, but is always complete once EndBatch returns.
void BeginBatch();
void EndBatch();

// Queues clearing the EFB copy source rectangle with the current clear color and depth.
void QueueClear();

// Waits for all queued work, then runs func(index, count) for every index in [0, count) on the
// rasterizer threads, and waits for it to finish. Must be called on the GPU thread.
void RunParallel(const std::function<void(int index, int count)>& func);

// Helper threads for GPU-thread work that splits into independent chunks (transforming vertices),
// separate from the rasterizer threads so that the work doesn't wait behind queued rasterization.
// Must be called on the GPU thread.
//
// Whether there are helper threads (otherwise, don't bother splitting work into chunks).
bool HasChunkHelpers();
// Starts running func(chunk) for every chunk in [0, num_chunks) on the helper threads, which
// claim chunks in order. func is not copied, so it must stay valid until FinishChunks returns.
using ChunkFunc = void (*)(const void* context, u32 chunk);
void StartChunks(ChunkFunc func, const void* context, u32 num_chunks);
// Same for a callable object such as a lambda. It is taken by lvalue reference so that a temporary
// (which would be destroyed while the helpers still use it) can't be passed.
template <typename F>
void StartChunks(F& func, u32 num_chunks)
{
  StartChunks([](const void* context, u32 chunk) { (*static_cast<const F*>(context))(chunk); },
              &func, num_chunks);
}
// Waits until the given chunk has run, running unclaimed chunks on this thread meanwhile.
void WaitForChunk(u32 chunk);
// Waits until every chunk has run.
void FinishChunks();

// Waits for all queued rasterization to finish and updates perf counters, the bounding box and
// statistics. Must be called (on the GPU thread) before anything reads the EFB or those values.
void Sync();
// Waits for all rasterization queued so far to finish, from any thread.
void WaitForIdle();
// Whether Sync() would update perf counters, the bounding box or statistics.
bool HasUnmergedWork();
void ScissorChanged();

void UpdateZSlope(const OutputVertexData* v0, const OutputVertexData* v1,
                  const OutputVertexData* v2, s32 x_off, s32 y_off);
void DrawTriangleFrontFace(const OutputVertexData* v0, const OutputVertexData* v1,
                           const OutputVertexData* v2);

// Draws the triangles of a triangle list (triangle t has the vertices
// vertices[indices[3 * t + k] - first_index]), with the same results as passing each one to
// Clipper::ProcessTriangle, but clipping and setting them up on the helper threads (see
// StartChunks). Must be called on the GPU thread, with helper threads.
void DrawTriangleList(const OutputVertexData* vertices, u32 first_index, const u16* indices,
                      u32 num_triangles);


struct RasterBlockPixel
{
  float InvW;
  float Uv[8][2];
};

struct RasterBlock
{
  RasterBlockPixel Pixel[2][2];
  s32 IndirectLod[4];
  bool IndirectLinear[4];
  s32 TextureLod[16];
  bool TextureLinear[16];
};
}  // namespace Rasterizer
