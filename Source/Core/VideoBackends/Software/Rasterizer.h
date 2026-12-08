// Copyright 2008 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <functional>

#include "Common/CommonTypes.h"

struct BatchState;
struct OutputVertexData;

namespace Rasterizer
{
void Init();
void Shutdown();

// A batch is started in two steps. On the GPU thread, PrepareBatch captures the current GPU state
// (and resolves the textures it samples, which reads emulated memory) into state. Then, on the
// thread that draws the batch (the front end thread, see SWFrontEnd.h, or the GPU thread),
// BeginPreparedBatch starts the batch with it. All triangles drawn between BeginPreparedBatch and
// EndBatch share that state. Rasterization may happen on other threads.
void PrepareBatch(BatchState& state, bool* snapshot_carry);
void BeginPreparedBatch(const BatchState& state, bool snapshot_carry);
void EndBatch();

// The host floating-point control state of the current thread (see BatchState::float_control).
u64 GetHostFloatControl();
void SetHostFloatControl(u64 control);

// Queues clearing the EFB copy source rectangle with the current clear color and depth.
void QueueClear();

// Waits for all queued work, then runs func(index, count) for every index in [0, count) on the
// rasterizer threads, and waits for it to finish. Must be called on the GPU thread. work is the
// size of the whole job in EFB pixels: a job of size 0 runs as func(0, 1) on the calling thread
// instead (for work whose parts must run in order).
void RunParallel(const std::function<void(int index, int count)>& func, u32 work = ~0u);

// Helper threads for work that splits into independent chunks (transforming vertices), separate
// from the rasterizer threads so that the work doesn't wait behind queued rasterization. One
// thread (the GPU thread or the front end thread) can use them at a time.
//
// Whether there are helper threads (otherwise, don't bother splitting work into chunks).
bool HasChunkHelpers();
// Starts running func(chunk) for every chunk in [0, num_chunks) on the helper threads, which
// claim chunks in order. func is not copied, so it must stay valid until FinishChunks returns.
// Returns false, without running anything, if there are no helpers or another thread is using
// them; the caller then does the work itself (and doesn't call WaitForChunk or FinishChunks).
using ChunkFunc = void (*)(const void* context, u32 chunk);
bool StartChunks(ChunkFunc func, const void* context, u32 num_chunks);
// Same for a callable object such as a lambda. It is taken by lvalue reference so that a temporary
// (which would be destroyed while the helpers still use it) can't be passed.
template <typename F>
bool StartChunks(F& func, u32 num_chunks)
{
  return StartChunks(
      [](const void* context, u32 chunk) { (*static_cast<const F*>(context))(chunk); }, &func,
      num_chunks);
}
// Waits until the given chunk has run, running unclaimed chunks on this thread meanwhile.
void WaitForChunk(u32 chunk);
// Waits until every chunk has run.
void FinishChunks();

// Called by the GPU thread while it waits for the front end thread: runs vertex chunks that no
// helper has claimed yet. Returns whether it ran any.
bool HelpWhileWaiting();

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
// Clipper::ProcessTriangle, but clipping and setting them up on the helper threads when they're
// free (see StartChunks). Must be called on the thread drawing the batch.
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
