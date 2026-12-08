// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

struct BPMemory;
struct InputVertexData;
struct OutputVertexData;
struct XFMemory;

// xf and bp are the XF and BP state that the vertex is drawn with.
namespace TransformUnit
{
void TransformPosition(const XFMemory& xf, const InputVertexData* src, OutputVertexData* dst);
void TransformNormal(const XFMemory& xf, const InputVertexData* src, OutputVertexData* dst);
void TransformColor(const XFMemory& xf, const InputVertexData* src, OutputVertexData* dst);
void TransformTexCoord(const XFMemory& xf, const BPMemory& bp, const InputVertexData* src,
                       OutputVertexData* dst);
}  // namespace TransformUnit
