// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/SWVertexLoader.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <limits>

#include "Common/Assert.h"
#include "Common/CommonTypes.h"

#include "Core/System.h"

#include "VideoBackends/Software/NativeVertexFormat.h"
#include "VideoBackends/Software/Rasterizer.h"
#include "VideoBackends/Software/Tev.h"
#include "VideoBackends/Software/TransformUnit.h"

#include "VideoCommon/BoundingBox.h"
#include "VideoCommon/CPMemory.h"
#include "VideoCommon/DataReader.h"
#include "VideoCommon/IndexGenerator.h"
#include "VideoCommon/OpcodeDecoding.h"
#include "VideoCommon/Statistics.h"
#include "VideoCommon/VertexLoaderManager.h"
#include "VideoCommon/VertexShaderManager.h"
#include "VideoCommon/VideoConfig.h"
#include "VideoCommon/XFMemory.h"

SWVertexLoader::SWVertexLoader() = default;

SWVertexLoader::~SWVertexLoader() = default;

void SWVertexLoader::UploadUtilityVertices(const void* vertices, u32 vertex_stride,
                                           u32 num_vertices, const u16* indices, u32 num_indices,
                                           u32* out_base_vertex, u32* out_base_index)
{
  m_uploading_utility_vertices = true;
  VertexManagerBase::UploadUtilityVertices(vertices, vertex_stride, num_vertices, indices,
                                           num_indices, out_base_vertex, out_base_index);
  m_uploading_utility_vertices = false;
}

void SWVertexLoader::ResetBuffer(u32 vertex_stride)
{
  if (m_uploading_utility_vertices)
    OGL::VertexManager::ResetBuffer(vertex_stride);
  else
    VertexManagerBase::ResetBuffer(vertex_stride);
}

void SWVertexLoader::CommitBuffer(u32 num_vertices, u32 vertex_stride, u32 num_indices,
                                  u32* out_base_vertex, u32* out_base_index)
{
  if (m_uploading_utility_vertices)
  {
    OGL::VertexManager::CommitBuffer(num_vertices, vertex_stride, num_indices, out_base_vertex,
                                     out_base_index);
  }
  else
  {
    VertexManagerBase::CommitBuffer(num_vertices, vertex_stride, num_indices, out_base_vertex,
                                    out_base_index);
  }
}

void SWVertexLoader::BindCommittedBuffer(u32 vertex_stride)
{
  if (m_uploading_utility_vertices)
    OGL::VertexManager::BindCommittedBuffer(vertex_stride);
}

DataReader SWVertexLoader::PrepareForAdditionalData(OpcodeDecoder::Primitive primitive, u32 count,
                                                    u32 stride, bool cullall)
{
  // The software renderer needs cullall to be false for zfreeze to work
  return VertexManagerBase::PrepareForAdditionalData(primitive, count, stride, false);
}

void SWVertexLoader::DrawCurrentBatch(u32 base_index, u32 num_indices, u32 base_vertex)
{
  using OpcodeDecoder::Primitive;
  Primitive primitive_type = Primitive::GX_DRAW_QUADS;
  switch (m_current_primitive_type)
  {
  case PrimitiveType::Points:
    primitive_type = Primitive::GX_DRAW_POINTS;
    break;
  case PrimitiveType::Lines:
    primitive_type = Primitive::GX_DRAW_LINES;
    break;
  case PrimitiveType::Triangles:
    primitive_type = Primitive::GX_DRAW_TRIANGLES;
    break;
  case PrimitiveType::TriangleStrip:
    primitive_type = Primitive::GX_DRAW_TRIANGLE_STRIP;
    break;
  }

  // Flush bounding box here because software overrides the base function
  if (g_bounding_box->IsEnabled())
    g_bounding_box->Flush();

  m_setup_unit.Init(primitive_type);
  Rasterizer::BeginBatch();

  const PortableVertexDeclaration& vdec =
      VertexLoaderManager::GetCurrentVertexFormat()->GetVertexDeclaration();
  const u32 index_count = m_index_generator.GetIndexLen();
  if (!Rasterizer::HasChunkHelpers() || index_count < PARALLEL_MIN_INDICES ||
      !DrawParallel(vdec, index_count))
  {
    DrawSerial(vdec, index_count);
  }

  // Rasterization may still be in progress on other threads after this.
  Rasterizer::EndBatch();

  INCSTAT(g_stats.this_frame.num_drawn_objects);
}

void SWVertexLoader::LoadVertex(InputVertexData& input, const PortableVertexDeclaration& vdec,
                                u16 index, OutputVertexData* output)
{
  memset(static_cast<void*>(&input), 0, sizeof(input));

  // parse the videocommon format to our own struct format (input)
  SetFormat(input);
  ParseVertex(input, vdec, index);

  // transform this vertex so that it can be used for rasterization (output)
  TransformUnit::TransformPosition(&input, output);
  TransformUnit::TransformNormal(&input, output);
  TransformUnit::TransformColor(&input, output);
  TransformUnit::TransformTexCoord(&input, output);
}

void SWVertexLoader::DrawSerial(const PortableVertexDeclaration& vdec, u32 num_indices)
{
  m_vertex_cache_batch++;
  for (u32 i = 0; i < num_indices; i++)
  {
    const u16 index = m_cpu_index_buffer[i];
    OutputVertexData* outVertex = m_setup_unit.GetVertex();

    const u64 tag = (m_vertex_cache_batch << 16) | index;
    const u32 slot = index % VERTEX_CACHE_SIZE;
    if (m_vertex_cache_tags[slot] == tag)
    {
      // This vertex was already transformed in this batch.
      std::memcpy(static_cast<void*>(outVertex), &m_vertex_cache[slot], sizeof(*outVertex));
    }
    else
    {
      LoadVertex(m_vertex, vdec, index, outVertex);
      std::memcpy(static_cast<void*>(&m_vertex_cache[slot]), outVertex, sizeof(*outVertex));
      m_vertex_cache_tags[slot] = tag;
    }

    // assemble and rasterize the primitive
    m_setup_unit.SetupVertex();

    INCSTAT(g_stats.this_frame.num_vertices_loaded);
  }
}

bool SWVertexLoader::DrawParallel(const PortableVertexDeclaration& vdec, u32 num_indices)
{
  u16 min_index = 0xffff;
  u16 max_index = 0;
  for (u32 i = 0; i < num_indices; i++)
  {
    min_index = std::min(min_index, m_cpu_index_buffer[i]);
    max_index = std::max(max_index, m_cpu_index_buffer[i]);
  }
  // Every vertex in the range of used indices gets transformed, so don't bother if most aren't
  // used.
  const u32 num_vertices = u32(max_index) - min_index + 1;
  if (num_vertices > num_indices * 2)
    return false;

  // Transform the vertices in chunks on the helper threads while this thread assembles and
  // rasterizes primitives in order, waiting for the chunks it needs. Each vertex is transformed
  // exactly as in DrawSerial (into zeroed memory).
  if (m_transformed.size() < num_vertices)
    m_transformed.resize(num_vertices);
  const auto transform_chunk = [&](u32 chunk) {
    InputVertexData input;
    const u32 first = chunk * VERTICES_PER_CHUNK;
    const u32 last = std::min(first + VERTICES_PER_CHUNK, num_vertices);
    for (u32 v = first; v < last; v++)
    {
      OutputVertexData* output = &m_transformed[v];
      memset(static_cast<void*>(output), 0, sizeof(*output));
      LoadVertex(input, vdec, static_cast<u16>(min_index + v), output);
    }
  };
  Rasterizer::StartChunks(transform_chunk,
                          (num_vertices + VERTICES_PER_CHUNK - 1) / VERTICES_PER_CHUNK);

  if (m_current_primitive_type == PrimitiveType::Triangles)
  {
    // Clip and set up the triangles on the helper threads as well, once all vertices are
    // transformed. (Indices left over after the last whole triangle draw nothing.)
    Rasterizer::FinishChunks();
    Rasterizer::DrawTriangleList(m_transformed.data(), min_index, m_cpu_index_buffer.data(),
                                 num_indices / 3);
    ADDSTAT(g_stats.this_frame.num_vertices_loaded, num_indices);
    return true;
  }

  for (u32 i = 0; i < num_indices; i++)
  {
    const u32 v = m_cpu_index_buffer[i] - min_index;
    Rasterizer::WaitForChunk(v / VERTICES_PER_CHUNK);
    OutputVertexData* outVertex = m_setup_unit.GetVertex();
    std::memcpy(static_cast<void*>(outVertex), &m_transformed[v], sizeof(*outVertex));

    // assemble and rasterize the primitive
    m_setup_unit.SetupVertex();

    INCSTAT(g_stats.this_frame.num_vertices_loaded);
  }

  Rasterizer::FinishChunks();
  return true;
}

void SWVertexLoader::SetFormat(InputVertexData& vertex) const
{
  vertex.posMtx = xfmem.MatrixIndexA.PosNormalMtxIdx;
  vertex.texMtx[0] = xfmem.MatrixIndexA.Tex0MtxIdx;
  vertex.texMtx[1] = xfmem.MatrixIndexA.Tex1MtxIdx;
  vertex.texMtx[2] = xfmem.MatrixIndexA.Tex2MtxIdx;
  vertex.texMtx[3] = xfmem.MatrixIndexA.Tex3MtxIdx;
  vertex.texMtx[4] = xfmem.MatrixIndexB.Tex4MtxIdx;
  vertex.texMtx[5] = xfmem.MatrixIndexB.Tex5MtxIdx;
  vertex.texMtx[6] = xfmem.MatrixIndexB.Tex6MtxIdx;
  vertex.texMtx[7] = xfmem.MatrixIndexB.Tex7MtxIdx;
}

template <typename T, typename I>
static T ReadNormalized(I value)
{
  T casted = (T)value;
  if (!std::numeric_limits<T>::is_integer && std::numeric_limits<I>::is_integer)
  {
    // normalize if non-float is converted to a float
    casted *= (T)(1.0 / std::numeric_limits<I>::max());
  }
  return casted;
}

template <typename T, typename I>
static DOLPHIN_FORCE_INLINE void ReadComponents(T* dst, const u8* src, int base_component,
                                                int count, int components, bool reverse)
{
  src += base_component * sizeof(I);
  for (int i = 0; i < count; i++)
  {
    I value;
    std::memcpy(&value, src + i * sizeof(I), sizeof(I));
    dst[reverse ? components - i - 1 : i] = ReadNormalized<T, I>(value);
  }
}

template <typename T>
static DOLPHIN_FORCE_INLINE void ReadVertexAttribute(T* dst, const DataReader& src,
                                                     const AttributeFormat& format,
                                                     int base_component, int components,
                                                     bool reverse)
{
  if (format.enable)
  {
    const u8* data = src.GetPointer() + format.offset;

    const int count = std::max(0, std::min(int(format.components) - base_component, components));
    if (count > 0)
    {
      switch (format.type)
      {
      case ComponentFormat::UByte:
        ReadComponents<T, u8>(dst, data, base_component, count, components, reverse);
        break;
      case ComponentFormat::Byte:
        ReadComponents<T, s8>(dst, data, base_component, count, components, reverse);
        break;
      case ComponentFormat::UShort:
        ReadComponents<T, u16>(dst, data, base_component, count, components, reverse);
        break;
      case ComponentFormat::Short:
        ReadComponents<T, s16>(dst, data, base_component, count, components, reverse);
        break;
      case ComponentFormat::Float:
      case ComponentFormat::InvalidFloat5:
      case ComponentFormat::InvalidFloat6:
      case ComponentFormat::InvalidFloat7:
        ReadComponents<T, float>(dst, data, base_component, count, components, reverse);
        break;
      }

      ASSERT_MSG(VIDEO, !format.integer || (format.type < ComponentFormat::Float),
                 "only non-float values are allowed to be streamed as integer");
    }
    for (int i = count; i < components; i++)
    {
      int i_dst = reverse ? components - i - 1 : i;
      dst[i_dst] = i == 3;
    }
  }
}

static void ParseColorAttributes(InputVertexData* dst, DataReader& src,
                                 const PortableVertexDeclaration& vdec)
{
  const auto set_default_color = [](std::array<u8, 4>& color) {
    color[Tev::ALP_C] = g_ActiveConfig.iMissingColorValue & 0xFF;
    color[Tev::BLU_C] = (g_ActiveConfig.iMissingColorValue >> 8) & 0xFF;
    color[Tev::GRN_C] = (g_ActiveConfig.iMissingColorValue >> 16) & 0xFF;
    color[Tev::RED_C] = (g_ActiveConfig.iMissingColorValue >> 24) & 0xFF;
  };

  if (vdec.colors[0].enable)
  {
    // Use color0 for channel 0, and color1 for channel 1 if both colors 0 and 1 are present.
    ReadVertexAttribute<u8>(dst->color[0].data(), src, vdec.colors[0], 0, 4, true);
    if (vdec.colors[1].enable)
      ReadVertexAttribute<u8>(dst->color[1].data(), src, vdec.colors[1], 0, 4, true);
    else
      set_default_color(dst->color[1]);
  }
  else
  {
    // If only one of the color attributes is enabled, it is directed to color 0.
    if (vdec.colors[1].enable)
      ReadVertexAttribute<u8>(dst->color[0].data(), src, vdec.colors[1], 0, 4, true);
    else
      set_default_color(dst->color[0]);
    set_default_color(dst->color[1]);
  }
}

void SWVertexLoader::ParseVertex(InputVertexData& vertex, const PortableVertexDeclaration& vdec,
                                 int index)
{
  DataReader src(m_cpu_vertex_buffer.data(),
                 m_cpu_vertex_buffer.data() + m_cpu_vertex_buffer.size());
  src.Skip(index * vdec.stride);

  ReadVertexAttribute<float>(&vertex.position.x, src, vdec.position, 0, 3, false);

  for (std::size_t i = 0; i < vertex.normal.size(); i++)
  {
    ReadVertexAttribute<float>(&vertex.normal[i].x, src, vdec.normals[i], 0, 3, false);
  }
  if (!vdec.normals[0].enable || !vdec.normals[1].enable || !vdec.normals[2].enable)
  {
    const auto& constants = Core::System::GetInstance().GetVertexShaderManager().constants;
    if (!vdec.normals[0].enable)
    {
      vertex.normal[0].x = constants.cached_normal[0];
      vertex.normal[0].y = constants.cached_normal[1];
      vertex.normal[0].z = constants.cached_normal[2];
    }
    if (!vdec.normals[1].enable)
    {
      vertex.normal[1].x = constants.cached_tangent[0];
      vertex.normal[1].y = constants.cached_tangent[1];
      vertex.normal[1].z = constants.cached_tangent[2];
    }
    if (!vdec.normals[2].enable)
    {
      vertex.normal[2].x = constants.cached_binormal[0];
      vertex.normal[2].y = constants.cached_binormal[1];
      vertex.normal[2].z = constants.cached_binormal[2];
    }
  }

  ParseColorAttributes(&vertex, src, vdec);

  for (std::size_t i = 0; i < vertex.texCoords.size(); i++)
  {
    ReadVertexAttribute<float>(&vertex.texCoords[i].x, src, vdec.texcoords[i], 0, 2, false);

    // the texmtr is stored as third component of the texCoord
    if (vdec.texcoords[i].components >= 3)
    {
      ReadVertexAttribute<u8>(&vertex.texMtx[i], src, vdec.texcoords[i], 2, 1, false);
    }
  }

  ReadVertexAttribute<u8>(&vertex.posMtx, src, vdec.posmtx, 0, 1, false);
}
