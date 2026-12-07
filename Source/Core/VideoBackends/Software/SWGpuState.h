// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "VideoCommon/BPMemory.h"
#include "VideoCommon/XFMemory.h"

// The GPU state that vertex transformation, clipping and triangle setup read. They can run on the
// front end thread (see SWFrontEnd.h), after the GPU thread has moved on, so they don't read
// xfmem and bpmem directly.
namespace SWGpuState
{
// xfmem, or the front end's copy of it.
extern const XFMemory* g_xf;
// The BP state of the batch being drawn.
extern const BPMemory* g_bp;

inline const XFMemory& XF()
{
  return *g_xf;
}
inline const BPMemory& BP()
{
  return *g_bp;
}
}  // namespace SWGpuState
