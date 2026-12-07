// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <memory>
#include <vector>

#include "Common/CommonTypes.h"

#include "VideoBackends/Software/NativeVertexFormat.h"
#include "VideoBackends/Software/SWFrontEnd.h"
#include "VideoBackends/Software/SetupUnit.h"

#include "VideoBackends/OGL/OGLVertexManager.h"

// Game vertices are transformed on the CPU from CPU memory. The OpenGL buffers of the base class are
// only used for utility draws (presenting, post-processing, on-screen display).
class SWVertexLoader final : public OGL::VertexManager
{
public:
  SWVertexLoader();
  ~SWVertexLoader() override;

  DataReader PrepareForAdditionalData(OpcodeDecoder::Primitive primitive, u32 count, u32 stride,
                                      bool cullall) override;

  // Draws a batch that DrawCurrentBatch prepared (see SWFrontEnd).
  void DrawPrepared(const SWFrontEnd::DrawInfo& info, const u8* vertices, const u16* indices);

  void UploadUtilityVertices(const void* vertices, u32 vertex_stride, u32 num_vertices,
                             const u16* indices, u32 num_indices, u32* out_base_vertex,
                             u32* out_base_index) override;

protected:
  void ResetBuffer(u32 vertex_stride) override;
  void CommitBuffer(u32 num_vertices, u32 vertex_stride, u32 num_indices, u32* out_base_vertex,
                    u32* out_base_index) override;
  void BindCommittedBuffer(u32 vertex_stride) override;
  void UploadUniforms() override {}

  void DrawCurrentBatch(u32 base_index, u32 num_indices, u32 base_vertex) override;
  // The rasterizer samples textures from emulated memory (see TextureSampler).
  bool SamplesCachedTextures() const override { return false; }

  void DrawSerial(const PortableVertexDeclaration& vdec, u32 num_indices);
  // Returns false if the batch isn't worth splitting up (nothing was drawn then).
  bool DrawParallel(const PortableVertexDeclaration& vdec, u32 num_indices);
  // Parses and transforms a vertex. output must be zeroed.
  void LoadVertex(InputVertexData& input, const PortableVertexDeclaration& vdec, u16 index,
                  OutputVertexData* output);
  void SetFormat(InputVertexData& vertex) const;
  void ParseVertex(InputVertexData& vertex, const PortableVertexDeclaration& vdec, int index);

  // The batch being drawn (see DrawPrepared).
  const u8* m_exec_vertices = nullptr;
  u32 m_exec_vertex_bytes = 0;
  const u16* m_exec_indices = nullptr;
  const std::array<std::array<float, 4>, 3>* m_exec_normals = nullptr;
  OpcodeDecoder::Primitive m_exec_primitive{};

  InputVertexData m_vertex{};
  SetupUnit m_setup_unit;

  // Transformed vertices of the current batch by index (direct-mapped), since indices made from
  // strips, fans and quads use most vertices several times. The vertex and transform state can't
  // change during a batch, so a transformed vertex only depends on its index.
  static constexpr u32 VERTEX_CACHE_SIZE = 256;
  std::array<u64, VERTEX_CACHE_SIZE> m_vertex_cache_tags{};  // (batch << 16) | index
  std::array<OutputVertexData, VERTEX_CACHE_SIZE> m_vertex_cache{};
  u64 m_vertex_cache_batch = 0;

  // Batches with at least this many indices transform their vertices on helper threads.
  static constexpr u32 PARALLEL_MIN_INDICES = 96;
  static constexpr u32 VERTICES_PER_CHUNK = 32;
  std::vector<OutputVertexData> m_transformed;

  // True while UploadUtilityVertices fills the OpenGL buffers.
  bool m_uploading_utility_vertices = false;
};
