// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/VideoBackend.h"

#include <memory>
#include <string>
#include <utility>

#include "Common/Common.h"
#include "Common/CommonTypes.h"
#include "Common/GL/GLContext.h"
#include "Core/Config/GraphicsSettings.h"

#include "VideoBackends/OGL/OGLConfig.h"
#include "VideoBackends/OGL/ProgramShaderCache.h"
#include "VideoBackends/OGL/SamplerCache.h"
#include "VideoBackends/OGL/VideoBackend.h"

#include "VideoBackends/Software/Clipper.h"
#include "VideoBackends/Software/Rasterizer.h"
#include "VideoBackends/Software/SWBoundingBox.h"
#include "VideoBackends/Software/SWEfbInterface.h"
#include "VideoBackends/Software/SWFrontEnd.h"
#include "VideoBackends/Software/SWGfx.h"
#include "VideoBackends/Software/SWVertexLoader.h"
#include "VideoBackends/Software/TextureCache.h"

#include "VideoCommon/VideoCommon.h"
#include "VideoCommon/VideoConfig.h"

namespace SW
{
class PerfQuery : public PerfQueryBase
{
public:
  PerfQuery() {}
  ~PerfQuery() override {}
  void EnableQuery(PerfQueryGroup type) override {}
  void DisableQuery(PerfQueryGroup type) override {}
  void ResetQuery() override
  {
    Rasterizer::Sync();
    EfbInterface::ResetPerfQuery();
  }
  u32 GetQueryResult(PerfQueryType type) override { return EfbInterface::GetPerfQueryResult(type); }
  // Called on the GPU thread when IsFlushed returns false, before results are read
  void FlushResults() override
  {
    Rasterizer::Sync();
  }
  bool IsFlushed() const override { return !Rasterizer::HasUnmergedWork(); }
};

std::string VideoSoftware::GetConfigName() const
{
  return CONFIG_NAME;
}

std::string VideoSoftware::GetDisplayName() const
{
  return _trans("Software Renderer");
}

// What the software renderer emulates itself. Set after OpenGL filled in what it can present with.
static void SetSoftwareBackendInfo()
{
  g_backend_info.bRendersInSoftware = true;
  // The rasterizer expects expanded index lists, not restart indices.
  g_backend_info.bSupportsPrimitiveRestart = false;
  g_backend_info.bSupportsVSLinePointExpand = false;
  g_backend_info.bSupportsLargePoints = false;
  g_backend_info.bSupportsDynamicVertexLoader = false;
  // EFB copies and textures are handled in emulated memory.
  g_backend_info.bSupportsCopyToVram = false;
  g_backend_info.bSupportsGPUTextureDecoding = false;
  g_backend_info.bSupportsPaletteConversion = false;
  g_backend_info.bSupportsDepthReadback = false;
  g_backend_info.bSupportsPartialDepthCopies = false;
  g_backend_info.bSupportsComputeShaders = false;
  g_backend_info.bSupportsST3CTextures = false;
  g_backend_info.bSupportsBPTCTextures = false;
  g_backend_info.bSupportsBBox = true;
  // Native resolution only, no stereoscopy.
  g_backend_info.AAModes = {1};
  g_backend_info.bSupportsSSAA = false;
  g_backend_info.bSupportsGeometryShaders = false;
  g_backend_info.bSupports3DVision = false;
  g_backend_info.bSupportsHDROutput = false;
  g_backend_info.bSupportsExclusiveFullscreen = false;
  g_backend_info.bSupportsMultithreading = false;
  g_backend_info.bSupportsBackgroundCompiling = false;
  g_backend_info.bSupportsShaderBinaries = false;
  g_backend_info.bSupportsPipelineCacheData = false;
}

static std::unique_ptr<GLContext> CreateGLContext(const WindowSystemInfo& wsi)
{
  return GLContext::Create(wsi, false, true, Config::Get(Config::GFX_PREFER_GLES));
}

void VideoSoftware::InitBackendInfo(const WindowSystemInfo& wsi)
{
  if (std::unique_ptr<GLContext> temp_gl_context = CreateGLContext(wsi))
    OGL::VideoBackend::FillBackendInfo(temp_gl_context.get());
  SetSoftwareBackendInfo();
}

bool VideoSoftware::Initialize(const WindowSystemInfo& wsi)
{
  std::unique_ptr<GLContext> main_gl_context = CreateGLContext(wsi);
  if (!main_gl_context)
    return false;

  if (!OGL::VideoBackend::FillBackendInfo(main_gl_context.get()))
    return false;
  SetSoftwareBackendInfo();

  auto gfx = std::make_unique<SWGfx>(std::move(main_gl_context), wsi.render_surface_scale);
  OGL::ProgramShaderCache::Init();
  OGL::g_sampler_cache = std::make_unique<OGL::SamplerCache>();

  Clipper::Init();
  Rasterizer::Init();

  if (!InitializeShared(std::move(gfx), std::make_unique<SWVertexLoader>(),
                        std::make_unique<PerfQuery>(), std::make_unique<SWBoundingBox>(),
                        std::make_unique<SWEFBInterface>(), std::make_unique<TextureCache>()))
  {
    return false;
  }

  SWFrontEnd::Init([](const SWFrontEnd::DrawInfo& info, const XFMemory& xf, const u8* vertices,
                      const u16* indices) {
    static_cast<SWVertexLoader*>(g_vertex_manager.get())
        ->DrawPrepared(info, xf, vertices, indices);
  }, SWVertexLoader::PrepareBatch);
  return true;
}

void VideoSoftware::Shutdown()
{
  SWFrontEnd::Shutdown();
  Rasterizer::Shutdown();
  ShutdownShared();

  OGL::ProgramShaderCache::Shutdown();
  OGL::g_sampler_cache.reset();
}
}  // namespace SW
