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
#include "VideoBackends/Software/SWFrontEnd.h"
#include "VideoBackends/Software/Tev.h"
#include "VideoBackends/Software/TransformUnit.h"

#include "VideoCommon/BPMemory.h"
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


// Parses and transforms a vertex of a batch. output must be zeroed.
static void LoadVertex(const SWVertexSource& source, InputVertexData& input, u16 index,
                       OutputVertexData* output);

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

  // Capture everything the batch depends on, then let the front end thread draw it (see
  // SWFrontEnd.h).
  const PortableVertexDeclaration& vdec =
      VertexLoaderManager::GetCurrentVertexFormat()->GetVertexDeclaration();
  const u32 index_count = m_index_generator.GetIndexLen();
  const u32 vertex_bytes = m_index_generator.GetNumVerts() * vdec.stride;
  SWFrontEnd::DrawInfo& info = SWFrontEnd::BeginDraw(vertex_bytes, index_count);
  info.vdec = vdec;
  const auto& constants = Core::System::GetInstance().GetVertexShaderManager().constants;
  std::memcpy(info.cached_normals[0].data(), &constants.cached_normal, sizeof(info.cached_normals[0]));
  std::memcpy(info.cached_normals[1].data(), &constants.cached_tangent,
              sizeof(info.cached_normals[1]));
  std::memcpy(info.cached_normals[2].data(), &constants.cached_binormal,
              sizeof(info.cached_normals[2]));
  info.float_control = Rasterizer::GetHostFloatControl();
  info.missing_color = g_ActiveConfig.iMissingColorValue;
  info.primitive = primitive_type;
  info.num_indices = index_count;
  info.vertex_bytes = vertex_bytes;
  Rasterizer::PrepareBatch(info.batch, &info.snapshot_carry);
  SWFrontEnd::EndDraw(m_cpu_vertex_buffer.data(), m_cpu_index_buffer.data());

  INCSTAT(g_stats.this_frame.num_drawn_objects);
}

void SWVertexLoader::DrawPrepared(const SWFrontEnd::DrawInfo& info, const XFMemory& xf,
                                  const u8* vertices, const u16* indices)
{
  const BPMemory& bp = info.batch.bp;
  m_exec.xf = &xf;
  m_exec.bp = &bp;
  m_exec.vdec = &info.vdec;
  m_exec.vertices = vertices;
  m_exec.vertex_bytes = info.vertex_bytes;
  m_exec.cached_normals = &info.cached_normals;
  m_exec.missing_color = info.missing_color;
  m_exec_indices = indices;
  m_exec_primitive = info.primitive;

  m_setup_unit.Init(info.primitive, xf, bp);
  Rasterizer::BeginPreparedBatch(info.batch, info.snapshot_carry, xf.viewport);

  if (info.num_indices < PARALLEL_MIN_INDICES || !DrawParallel(info.num_indices))
    DrawSerial(info.num_indices);

  // Rasterization may still be in progress on other threads after this.
  Rasterizer::EndBatch();
}

void SWVertexLoader::PrepareBatch(const SWFrontEnd::DrawInfo& info, const XFMemory& xf,
                                  const u8* vertices, const u16* indices,
                                  Rasterizer::PreparedBatch& prepared)
{
  const BPMemory& bp = info.batch.bp;
  SWVertexSource source;
  source.xf = &xf;
  source.bp = &bp;
  source.vdec = &info.vdec;
  source.vertices = vertices;
  source.vertex_bytes = info.vertex_bytes;
  source.cached_normals = &info.cached_normals;
  source.missing_color = info.missing_color;

  // As in DrawParallel: every vertex in the range of used indices is transformed (into zeroed
  // memory), then the triangles are clipped and set up.
  static thread_local std::vector<OutputVertexData> t_transformed;
  const u32 num_triangles = info.num_indices / 3;
  u16 min_index = 0;
  if (num_triangles != 0)
  {
    min_index = 0xffff;
    u16 max_index = 0;
    for (u32 i = 0; i < info.num_indices; i++)
    {
      min_index = std::min(min_index, indices[i]);
      max_index = std::max(max_index, indices[i]);
    }
    const u32 num_vertices = u32(max_index) - min_index + 1;
    if (t_transformed.size() < num_vertices)
      t_transformed.resize(num_vertices);
    InputVertexData input;
    for (u32 v = 0; v < num_vertices; v++)
    {
      OutputVertexData* output = &t_transformed[v];
      memset(static_cast<void*>(output), 0, sizeof(*output));
      LoadVertex(source, input, static_cast<u16>(min_index + v), output);
    }
  }
  Rasterizer::PrepareTriangleList(prepared, xf, bp, t_transformed.data(), min_index, indices,
                                  num_triangles);
}

void SWVertexLoader::DrawSerial(u32 num_indices)
{
  m_vertex_cache_batch++;
  for (u32 i = 0; i < num_indices; i++)
  {
    const u16 index = m_exec_indices[i];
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
      LoadVertex(m_exec, m_vertex, index, outVertex);
      std::memcpy(static_cast<void*>(&m_vertex_cache[slot]), outVertex, sizeof(*outVertex));
      m_vertex_cache_tags[slot] = tag;
    }

    // assemble and rasterize the primitive
    m_setup_unit.SetupVertex();

    INCSTAT(g_stats.this_frame.num_vertices_loaded);
  }
}

bool SWVertexLoader::DrawParallel(u32 num_indices)
{
  // More than 2 color channels (which no game should ask for) write color slopes past the end of
  // their array, which only DrawSerial keeps (it sets triangles up in place).
  if (m_exec.bp->genMode.numcolchans > 2)
    return false;
  u16 min_index = 0xffff;
  u16 max_index = 0;
  for (u32 i = 0; i < num_indices; i++)
  {
    min_index = std::min(min_index, m_exec_indices[i]);
    max_index = std::max(max_index, m_exec_indices[i]);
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
      LoadVertex(m_exec, input, static_cast<u16>(min_index + v), output);
    }
  };
  if (!Rasterizer::StartChunks(transform_chunk,
                               (num_vertices + VERTICES_PER_CHUNK - 1) / VERTICES_PER_CHUNK))
  {
    return false;
  }

  if (m_exec_primitive == OpcodeDecoder::Primitive::GX_DRAW_TRIANGLES)
  {
    // Clip and set up the triangles on the helper threads as well, once all vertices are
    // transformed. (Indices left over after the last whole triangle draw nothing.)
    Rasterizer::FinishChunks();
    Rasterizer::DrawTriangleList(*m_exec.xf, *m_exec.bp, m_transformed.data(), min_index,
                                 m_exec_indices, num_indices / 3);
    ADDSTAT(g_stats.this_frame.num_vertices_loaded, num_indices);
    return true;
  }

  for (u32 i = 0; i < num_indices; i++)
  {
    const u32 v = m_exec_indices[i] - min_index;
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

static void SetFormat(const XFMemory& xf, InputVertexData& vertex)
{
  vertex.posMtx = xf.MatrixIndexA.PosNormalMtxIdx;
  vertex.texMtx[0] = xf.MatrixIndexA.Tex0MtxIdx;
  vertex.texMtx[1] = xf.MatrixIndexA.Tex1MtxIdx;
  vertex.texMtx[2] = xf.MatrixIndexA.Tex2MtxIdx;
  vertex.texMtx[3] = xf.MatrixIndexA.Tex3MtxIdx;
  vertex.texMtx[4] = xf.MatrixIndexB.Tex4MtxIdx;
  vertex.texMtx[5] = xf.MatrixIndexB.Tex5MtxIdx;
  vertex.texMtx[6] = xf.MatrixIndexB.Tex6MtxIdx;
  vertex.texMtx[7] = xf.MatrixIndexB.Tex7MtxIdx;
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
                                 const PortableVertexDeclaration& vdec, u32 missing_color)
{
  const auto set_default_color = [missing_color](std::array<u8, 4>& color) {
    color[Tev::ALP_C] = missing_color & 0xFF;
    color[Tev::BLU_C] = (missing_color >> 8) & 0xFF;
    color[Tev::GRN_C] = (missing_color >> 16) & 0xFF;
    color[Tev::RED_C] = (missing_color >> 24) & 0xFF;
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

static void ParseVertex(const SWVertexSource& source, InputVertexData& vertex, int index)
{
  const PortableVertexDeclaration& vdec = *source.vdec;
  // DataReader only reads, despite taking non-const pointers.
  u8* const vertices = const_cast<u8*>(source.vertices);
  DataReader src(vertices, vertices + source.vertex_bytes);
  src.Skip(index * vdec.stride);

  ReadVertexAttribute<float>(&vertex.position.x, src, vdec.position, 0, 3, false);

  for (std::size_t i = 0; i < vertex.normal.size(); i++)
  {
    ReadVertexAttribute<float>(&vertex.normal[i].x, src, vdec.normals[i], 0, 3, false);
  }
  if (!vdec.normals[0].enable || !vdec.normals[1].enable || !vdec.normals[2].enable)
  {
    const auto& cached = *source.cached_normals;
    for (int i = 0; i < 3; i++)
    {
      if (!vdec.normals[i].enable)
      {
        vertex.normal[i].x = cached[i][0];
        vertex.normal[i].y = cached[i][1];
        vertex.normal[i].z = cached[i][2];
      }
    }
  }

  ParseColorAttributes(&vertex, src, vdec, source.missing_color);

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

static void LoadVertex(const SWVertexSource& source, InputVertexData& input, u16 index,
                       OutputVertexData* output)
{
  memset(static_cast<void*>(&input), 0, sizeof(input));

  // parse the videocommon format to our own struct format (input)
  SetFormat(*source.xf, input);
  ParseVertex(source, input, index);

  // transform this vertex so that it can be used for rasterization (output)
  TransformUnit::TransformPosition(*source.xf, &input, output);
  TransformUnit::TransformNormal(*source.xf, &input, output);
  TransformUnit::TransformColor(*source.xf, &input, output);
  TransformUnit::TransformTexCoord(*source.xf, *source.bp, &input, output);
}
