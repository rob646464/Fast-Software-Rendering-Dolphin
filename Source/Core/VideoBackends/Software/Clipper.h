// Copyright 2008 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>

struct BPMemory;
struct OutputVertexData;
struct XFMemory;

// xf and bp are the XF and BP state that the primitive is drawn with.
namespace Clipper
{
void Init();

void ProcessTriangle(const XFMemory& xf, const BPMemory& bp, OutputVertexData* v0,
                     OutputVertexData* v1, OutputVertexData* v2);

// Receives the results of processing a triangle (ProcessTriangle with a sink).
class TriangleSink
{
public:
  virtual ~TriangleSink() = default;
  // The triangle is entirely outside a clipping plane.
  virtual void Rejected() = 0;
  // The triangle was culled; its vertices (in front-facing order) have been perspective-divided.
  virtual void Culled(const OutputVertexData* v0, const OutputVertexData* v1,
                      const OutputVertexData* v2) = 0;
  // The triangle was clipped (Draw follows for each remaining part).
  virtual void Clipped() = 0;
  // A front-facing, perspective-divided triangle to draw.
  virtual void Draw(const OutputVertexData* v0, const OutputVertexData* v1,
                    const OutputVertexData* v2) = 0;
};

// Scratch space for clipping, so that triangles can be processed on several threads at once.
struct ClipContext;
struct ClipContextDeleter
{
  void operator()(ClipContext* context) const;
};
std::unique_ptr<ClipContext, ClipContextDeleter> CreateContext();

// Processes a triangle like ProcessTriangle, but hands the results to sink instead of drawing,
// using context as scratch space. Doesn't update statistics or any other global state.
void ProcessTriangle(ClipContext& context, TriangleSink& sink, const XFMemory& xf,
                     const BPMemory& bp, OutputVertexData* v0, OutputVertexData* v1,
                     OutputVertexData* v2);

void ProcessLine(const XFMemory& xf, const BPMemory& bp, OutputVertexData* v0,
                 OutputVertexData* v1);

void ProcessPoint(const XFMemory& xf, const BPMemory& bp, OutputVertexData* v);

bool IsTriviallyRejected(const OutputVertexData* v0, const OutputVertexData* v1,
                         const OutputVertexData* v2);

bool IsBackface(const XFMemory& xf, const OutputVertexData* v0, const OutputVertexData* v1,
                const OutputVertexData* v2);

void PerspectiveDivide(const XFMemory& xf, OutputVertexData* vertex);
}  // namespace Clipper
