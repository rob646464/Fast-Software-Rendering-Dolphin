// Copyright 2023 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/SWGfx.h"

#include <utility>

#include "Common/GL/GLContext.h"

#include "VideoBackends/Software/EfbCopy.h"
#include "VideoBackends/Software/Rasterizer.h"

namespace SW
{
SWGfx::SWGfx(std::unique_ptr<GLContext> main_gl_context, float backbuffer_scale)
    : OGLGfx(std::move(main_gl_context), backbuffer_scale)
{
}

SWGfx::~SWGfx() = default;

void SWGfx::ClearRegion(const MathUtil::Rectangle<int>& target_rc, bool colorEnable,
                        bool alphaEnable, bool zEnable, u32 color, u32 z)
{
  EfbCopy::ClearEfb();
}

void SWGfx::SetEmulatedScissorRect(const MathUtil::Rectangle<int>& rc)
{
  // BPFunctions calls this with the "best" scissor rect whenever the viewport or scissor
  // changes.  However, the software renderer is actually able to use multiple scissor rects (which
  // is necessary in a few rendering edge cases, such as with Major Minor's Majestic March).
  // Thus, we use this as a signal to update the list of scissor rects, but ignore the parameter.
  Rasterizer::ScissorChanged();
}

}  // namespace SW
