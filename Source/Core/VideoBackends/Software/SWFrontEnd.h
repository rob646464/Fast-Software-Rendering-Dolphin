// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

#include "Common/CommonTypes.h"
#include "VideoBackends/Software/BatchState.h"
#include "VideoCommon/NativeVertexFormat.h"
#include "VideoCommon/OpcodeDecoding.h"

struct XFMemory;

namespace Rasterizer
{
struct PreparedBatch;
}

// The front end thread transforms, clips and sets up the triangles of each batch, while the GPU
// thread (which in single-core mode is also the emulated CPU) moves on.
//
// The GPU thread still does everything that reads emulated memory or affects the emulated
// machine: it decodes the FIFO, loads the vertices (into the vertex buffer) and resolves the
// textures a batch samples. It then queues the batch along with copies of its vertices and
// indices. Writes to XF memory are queued in between, so the front end thread sees exactly the XF
// state the batch was drawn with, in its own copy (which DrawFunc gets). Before anything else touches
// the rasterizer or the EFB, the GPU thread waits until the queue is empty (Drain), so the
// results are identical to drawing every batch on the GPU thread.
//
// When several batches are queued, the front end thread doesn't draw them one by one.
// It hands a run of them to the vertex helper threads (Rasterizer::StartChunks), which each set
// up whole batches into buffers of their own, and it draws what they turned into in the order of
// the queue, setting up batches itself while it waits for the next one (see SWFrontEnd.cpp).
namespace SWFrontEnd
{
struct DrawInfo
{
  // Prepared on the GPU thread (see Rasterizer::PrepareBatch).
  BatchState batch;
  PortableVertexDeclaration vdec;
  // VertexShaderManager's cached normal, tangent and binormal, for vertices without them.
  std::array<std::array<float, 4>, 3> cached_normals;
  // The GPU thread's floating-point control state, which transformation uses as well.
  u64 float_control;
  // What colors that the vertices don't have are set to (the graphics setting).
  u32 missing_color;
  OpcodeDecoder::Primitive primitive;
  u32 num_indices;
  u32 vertex_bytes;
  bool snapshot_carry;
};

// Draws a batch with the given XF state: called on the front end thread (or the GPU thread, if
// there's no front end thread or the batch is drawn right away), with the host floating-point
// control state of the batch. vertices and indices are only valid until it returns.
using DrawFunc = void (*)(const DrawInfo& info, const XFMemory& xf, const u8* vertices,
                          const u16* indices);
// Sets up a batch of triangles ahead of its turn, for Rasterizer::DrawPreparedBatch: called on
// any thread (several at a time), with the same things as DrawFunc.
using PrepareFunc = void (*)(const DrawInfo& info, const XFMemory& xf, const u8* vertices,
                             const u16* indices, Rasterizer::PreparedBatch& prepared);

void Init(DrawFunc draw, PrepareFunc prepare);
void Shutdown();

// GPU thread: returns the DrawInfo to fill in for a batch with the given amount of data, then
// EndDraw queues it (or draws it right away).
DrawInfo& BeginDraw(u32 vertex_bytes, u32 num_indices);
void EndDraw(const u8* vertices, const u16* indices);

// GPU thread: waits until every queued batch has been set up.
void Drain();
// Whether batches are queued that haven't been set up yet.
bool HasPendingWork();
}  // namespace SWFrontEnd
