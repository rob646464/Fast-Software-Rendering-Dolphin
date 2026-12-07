// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

#include "Common/CommonTypes.h"
#include "VideoBackends/Software/BatchState.h"
#include "VideoCommon/NativeVertexFormat.h"
#include "VideoCommon/OpcodeDecoding.h"

// The front end thread transforms, clips and sets up the triangles of each batch, while the GPU
// thread (which in single-core mode is also the emulated CPU) moves on.
//
// The GPU thread still does everything that reads emulated memory or affects the emulated
// machine: it decodes the FIFO, loads the vertices (into the vertex buffer) and resolves the
// textures a batch samples. It then queues the batch along with copies of its vertices and
// indices. Writes to XF memory are queued in between, so the front end thread sees exactly the XF
// state the batch was drawn with, in its own copy (SWGpuState::XF()). Before anything else touches
// the rasterizer or the EFB, the GPU thread waits until the queue is empty (Drain), so the
// results are identical to drawing every batch on the GPU thread.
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
  OpcodeDecoder::Primitive primitive;
  u32 num_indices;
  u32 vertex_bytes;
  bool snapshot_carry;
};

// Draws a batch: called on the front end thread (or the GPU thread, if there's no front end
// thread). vertices and indices are only valid until it returns.
using DrawFunc = void (*)(const DrawInfo& info, const u8* vertices, const u16* indices);

void Init(DrawFunc draw);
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
