// Copyright 2023 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>

#include "VideoBackends/OGL/OGLGfx.h"

class GLContext;

namespace SW
{
// The software renderer draws the emulated GPU on the CPU. OpenGL is only used to present the
// finished frames, which gives the software renderer post-processing shaders and the on-screen
// display.
class SWGfx final : public OGL::OGLGfx
{
public:
  SWGfx(std::unique_ptr<GLContext> main_gl_context, float backbuffer_scale);
  ~SWGfx() override;

  // Clears the software EFB (FramebufferManager::ClearEFB).
  void ClearRegion(const MathUtil::Rectangle<int>& target_rc, bool colorEnable, bool alphaEnable,
                   bool zEnable, u32 color, u32 z) override;

  void SetEmulatedScissorRect(const MathUtil::Rectangle<int>& rc) override;
};

}  // namespace SW
