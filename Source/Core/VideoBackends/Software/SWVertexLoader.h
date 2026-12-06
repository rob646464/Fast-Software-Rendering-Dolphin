// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <memory>
#include <vector>

#include "Common/CommonTypes.h"

#include "VideoBackends/Software/NativeVertexFormat.h"
#include "VideoBackends/Software/SetupUnit.h"

#include "VideoCommon/VertexManagerBase.h"

class SWVertexLoader final : public VertexManagerBase
{
public:
  SWVertexLoader();
  ~SWVertexLoader() override;

  DataReader PrepareForAdditionalData(OpcodeDecoder::Primitive primitive, u32 count, u32 stride,
                                      bool cullall) override;

protected:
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
};
