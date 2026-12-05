// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/Rasterizer.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

#include <fmt/format.h>

#if defined(_M_X86_64)
#include <immintrin.h>
#endif

#include "Common/Assert.h"
#include "Common/CommonTypes.h"
#include "Common/Config/Config.h"
#include "Common/Thread.h"

#include "Core/Config/GraphicsSettings.h"

#include "VideoBackends/Software/NativeVertexFormat.h"
#include "VideoBackends/Software/SWBoundingBox.h"
#include "VideoBackends/Software/SWEfbInterface.h"
#include "VideoBackends/Software/Tev.h"
#include "VideoBackends/Software/TextureSampler.h"
#include "VideoCommon/BPFunctions.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/PerfQueryBase.h"
#include "VideoCommon/Statistics.h"
#include "VideoCommon/VideoCommon.h"
#include "VideoCommon/XFMemory.h"

namespace Rasterizer
{
static constexpr int BLOCK_SIZE = 2;

struct SlopeContext
{
  SlopeContext(const OutputVertexData* v0, const OutputVertexData* v1, const OutputVertexData* v2,
               s32 x0_, s32 y0_, s32 x_off, s32 y_off)
      : x0(x0_), y0(y0_)
  {
    // adjust a little less than 0.5
    const float adjust = 0.495f;

    xOff = ((float)x0_ - (v0->screenPosition.x - x_off)) + adjust;
    yOff = ((float)y0_ - (v0->screenPosition.y - y_off)) + adjust;

    dx10 = v1->screenPosition.x - v0->screenPosition.x;
    dx20 = v2->screenPosition.x - v0->screenPosition.x;
    dy10 = v1->screenPosition.y - v0->screenPosition.y;
    dy20 = v2->screenPosition.y - v0->screenPosition.y;
  }
  s32 x0;
  s32 y0;
  float xOff;
  float yOff;
  float dx10;
  float dx20;
  float dy10;
  float dy20;
};

struct Slope
{
  Slope() = default;
  Slope(float f0_, float f1, float f2, const SlopeContext& ctx) : f0(f0_)
  {
    float delta_20 = f2 - f0_;
    float delta_10 = f1 - f0_;

    //        x2 - x0    y1 - y0    x1 - x0    y2 - y0
    float a = delta_20 * ctx.dy10 - delta_10 * ctx.dy20;
    float b = ctx.dx20 * delta_10 - ctx.dx10 * delta_20;
    float c = ctx.dx20 * ctx.dy10 - ctx.dx10 * ctx.dy20;

    dfdx = a / c;
    dfdy = b / c;

    x0 = ctx.x0;
    y0 = ctx.y0;
    xOff = ctx.xOff;
    yOff = ctx.yOff;
  }

  // These default values are used in the unlikely case that zfreeze is enabled when drawing the
  // first primitive.
  // TODO: This is just a guess!
  float dfdx = 0.0f;
  float dfdy = 0.0f;
  float f0 = 1.0f;

  // Both an s32 value and a float value are used to minimize rounding error
  // TODO: is this really needed?
  s32 x0 = 0;
  s32 y0 = 0;
  float xOff = 0.0f;
  float yOff = 0.0f;

  float GetValue(s32 x, s32 y) const
  {
    float dx = xOff + (float)(x - x0);
    float dy = yOff + (float)(y - y0);
    return f0 + (dfdx * dx) + (dfdy * dy);
  }
};

// Everything needed to rasterize one triangle against one scissor rectangle. Triangles are set up
// on the GPU thread and then rasterized by one or more threads, each of which only touches the
// pixel rows that it owns (in the spirit of PCSX2's GSRasterizerList). Since all pixels of a given
// row are always processed by the same thread, in submission order, the result is identical to
// rasterizing everything on a single thread.
struct TriangleJob
{
  Slope ZSlope;
  Slope WSlope;
  Slope ColorSlopes[2][4];
  Slope TexSlopes[8][3];

  // Half-edge constants
  s32 C1, C2, C3;
  s32 DX12, DX23, DX31;
  s32 DY12, DY23, DY31;
  s32 FDX12, FDX23, FDX31;
  s32 FDY12, FDY23, FDY31;

  // Bounding rectangle (after scissor)
  s32 minx, maxx, miny, maxy;
};

// Per-thread rasterization state
struct RasterContext
{
  Tev tev;
  RasterBlock rasterBlock;
  const TriangleJob* job = nullptr;
  u32 job_index = 0;

  // Position (in the order a single thread would process them) of the last pixel that updated
  // the Tev state, and of the last 2x2 block that updated rasterBlock. Used to work out which
  // thread holds the state that a single-threaded rasterizer would have ended up with.
  u64 last_tev_key = 0;
  u64 last_block_key = 0;
};

static inline u64 GetOrderKey(u32 job_index, s32 x, s32 y)
{
  // Blocks are processed in row-major order, then pixels within a block in row-major order.
  // Keys start at 1 so that 0 means "nothing processed".
  return (u64(job_index + 1) << 32) | (u64(y >> 1) << 12) | (u64(x >> 1) << 2) |
         (u64(y & 1) << 1) | u64(x & 1);
}

// Main-thread triangle setup state. Only ZSlope persists between triangles (for zfreeze).
static Slope ZSlope;

static std::vector<BPFunctions::ScissorRect> scissors;

// Rows are grouped into bands of 2^BAND_SHIFT rows; band i is owned by thread (i % num_threads).
// Bands must contain an even number of rows, since pixels are processed in 2x2 blocks.
static constexpr int BAND_SHIFT = 3;
static_assert(BAND_SHIFT >= 1);

// Rasterizing a small batch isn't worth waking up the worker threads for.
static constexpr u64 MIN_PIXELS_FOR_THREADING = 2048;

static constexpr size_t MAX_JOBS_PER_FLUSH = 4096;

namespace
{
class RasterThreadPool
{
public:
  void Start(int num_threads);
  void Stop();

  int GetNumThreads() const { return static_cast<int>(m_contexts.size()); }
  RasterContext& GetContext(int i) { return *m_contexts[i]; }

  // When set, batches are rasterized on a single thread in submission order.
  void SetForceSingleThread(bool force) { m_force_single_thread = force; }

  TriangleJob& AllocateJob();
  void PublishJob(u64 estimated_pixels);
  // Rasterizes all published jobs and waits until all threads are done.
  void Flush();

private:
  void WorkerMain(int thread_index);
  void RunJobs(int thread_index, int num_bands_threads, u32 begin, u32 end);
  void WakeWorkers();
  void MergeCarryState();

  std::vector<std::unique_ptr<RasterContext>> m_contexts;
  std::vector<std::thread> m_threads;
  std::unique_ptr<TriangleJob[]> m_jobs;

  u32 m_num_jobs = 0;  // Main thread's copy of m_published
  u64 m_pending_pixels = 0;
  bool m_workers_awake = false;
  bool m_force_single_thread = false;

  // Incremented every time the workers are woken up for a new set of jobs.
  alignas(64) std::atomic<u32> m_generation{0};
  alignas(64) std::atomic<u32> m_published{0};
  alignas(64) std::atomic<bool> m_closed{false};
  alignas(64) std::atomic<u32> m_running{0};
  alignas(64) std::atomic<bool> m_quit{false};
};

RasterThreadPool s_pool;

inline void SpinPause()
{
#if defined(_M_X86_64)
  _mm_pause();
#elif defined(_M_ARM_64) && !defined(_MSC_VER)
  __asm__ __volatile__("yield");
#endif
}
}  // namespace

static void RasterizeTriangle(RasterContext& ctx, int thread_index, int num_threads);
static void MergeThreadCounters(RasterContext& ctx);

void RasterThreadPool::Start(int num_threads)
{
  Stop();

  m_jobs = std::make_unique<TriangleJob[]>(MAX_JOBS_PER_FLUSH);
  m_contexts.clear();
  for (int i = 0; i < num_threads; i++)
    m_contexts.push_back(std::make_unique<RasterContext>());

  m_quit.store(false);
  m_generation.store(0);
  m_published.store(0);
  m_closed.store(false);
  m_running.store(0);
  m_num_jobs = 0;
  m_pending_pixels = 0;
  m_workers_awake = false;

  for (int i = 1; i < num_threads; i++)
    m_threads.emplace_back(&RasterThreadPool::WorkerMain, this, i);
}

void RasterThreadPool::Stop()
{
  if (!m_threads.empty())
  {
    m_quit.store(true, std::memory_order_release);
    m_generation.fetch_add(1, std::memory_order_release);
    m_generation.notify_all();
    for (std::thread& thread : m_threads)
      thread.join();
    m_threads.clear();
  }
}

TriangleJob& RasterThreadPool::AllocateJob()
{
  if (m_num_jobs == MAX_JOBS_PER_FLUSH)
    Flush();
  return m_jobs[m_num_jobs];
}

void RasterThreadPool::PublishJob(u64 estimated_pixels)
{
  m_num_jobs++;
  if (m_workers_awake)
  {
    m_published.store(m_num_jobs, std::memory_order_release);
    return;
  }

  m_pending_pixels += estimated_pixels;
  if (m_pending_pixels >= MIN_PIXELS_FOR_THREADING && m_threads.size() > 0 &&
      !m_force_single_thread)
  {
    WakeWorkers();
  }
}

void RasterThreadPool::WakeWorkers()
{
  m_workers_awake = true;
  m_closed.store(false, std::memory_order_relaxed);
  m_published.store(m_num_jobs, std::memory_order_relaxed);
  m_running.store(static_cast<u32>(m_threads.size()), std::memory_order_relaxed);
  m_generation.fetch_add(1, std::memory_order_release);
  m_generation.notify_all();
}

void RasterThreadPool::Flush()
{
  if (m_num_jobs == 0)
    return;

  if (m_workers_awake)
  {
    m_published.store(m_num_jobs, std::memory_order_release);
    m_closed.store(true, std::memory_order_release);

    RunJobs(0, GetNumThreads(), 0, m_num_jobs);

    // Wait for the workers to finish.
    for (int spin = 0; m_running.load(std::memory_order_acquire) != 0; spin++)
    {
      if (spin < 4096)
      {
        SpinPause();
      }
      else
      {
        const u32 running = m_running.load(std::memory_order_acquire);
        if (running != 0)
          m_running.wait(running, std::memory_order_acquire);
      }
    }

    MergeCarryState();
  }
  else
  {
    // Not enough work to bother the other threads; do everything on this one.
    RunJobs(0, 1, 0, m_num_jobs);
  }

  for (auto& context : m_contexts)
  {
    MergeThreadCounters(*context);
    context->last_tev_key = 0;
    context->last_block_key = 0;
  }

  m_num_jobs = 0;
  m_pending_pixels = 0;
  m_workers_awake = false;
}

void RasterThreadPool::RunJobs(int thread_index, int num_band_threads, u32 begin, u32 end)
{
  RasterContext& ctx = *m_contexts[thread_index];
  for (u32 i = begin; i < end; i++)
  {
    ctx.job = &m_jobs[i];
    ctx.job_index = i;
    RasterizeTriangle(ctx, thread_index, num_band_threads);
  }
}

// After a multithreaded flush, make context 0 hold the per-pixel state that it would hold had
// it processed every pixel itself, for batches that end up depending on it (see
// BatchReadsCarriedState).
void RasterThreadPool::MergeCarryState()
{
  RasterContext* last_tev = nullptr;
  RasterContext* last_block = nullptr;
  for (auto& context : m_contexts)
  {
    if (context->last_tev_key != 0 && (!last_tev || context->last_tev_key > last_tev->last_tev_key))
      last_tev = context.get();
    if (context->last_block_key != 0 &&
        (!last_block || context->last_block_key > last_block->last_block_key))
    {
      last_block = context.get();
    }
  }

  RasterContext& main_context = *m_contexts[0];
  if (last_tev && last_tev != &main_context)
    main_context.tev.CopyCarryStateFrom(last_tev->tev);
  if (last_block && last_block != &main_context)
    main_context.rasterBlock = last_block->rasterBlock;
}

void RasterThreadPool::WorkerMain(int thread_index)
{
  Common::SetCurrentThreadName(fmt::format("SW Rasterizer {}", thread_index).c_str());

  u32 last_generation = 0;
  const int num_threads = GetNumThreads();

  while (true)
  {
    // Wait for work. Spin for a while first, since batches tend to come in quick succession.
    u32 generation;
    for (int spin = 0;; spin++)
    {
      generation = m_generation.load(std::memory_order_acquire);
      if (generation != last_generation)
        break;
      if (spin < 16384)
        SpinPause();
      else
        m_generation.wait(last_generation, std::memory_order_acquire);
    }
    last_generation = generation;

    if (m_quit.load(std::memory_order_acquire))
      return;

    u32 done = 0;
    while (true)
    {
      const bool closed = m_closed.load(std::memory_order_acquire);
      const u32 published = m_published.load(std::memory_order_acquire);
      if (done < published)
      {
        RunJobs(thread_index, num_threads, done, published);
        done = published;
      }
      else if (closed)
      {
        break;
      }
      else
      {
        SpinPause();
      }
    }

    if (m_running.fetch_sub(1, std::memory_order_acq_rel) == 1)
      m_running.notify_one();
  }
}

void Init()
{
  // The other slopes are set each for each primitive drawn, but zfreeze means that the z slope
  // needs to be set to an (untested) default value.
  ZSlope = Slope();

  int num_threads = Config::Get(Config::GFX_SW_RASTERIZER_THREADS);
  if (num_threads <= 0)
    num_threads = std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1);
  num_threads = std::clamp(num_threads, 1, 64);
  s_pool.Start(num_threads);
}

void Shutdown()
{
  s_pool.Stop();
  TextureSampler::ClearCache();
}

// Returns true if, with the current GPU state, a pixel may read Tev or raster block state that it
// didn't set itself, i.e. state left over from whichever pixel was drawn before it. Such batches
// have to be rasterized on a single thread, in order, to give the same results.
static bool BatchReadsCarriedState()
{
  const u32 num_tex_gens = bpmem.genMode.numtexgens;
  const u32 num_color_chans = bpmem.genMode.numcolchans;
  const u32 num_ind_stages = bpmem.genMode.numindstages;
  const u32 num_tev_stages = bpmem.genMode.numtevstages + 1;

  // Indirect stages sample using Uv[0] when there are no tex gens, and compute the LOD from the
  // raster block's coordinates for the given tex coord.
  if (num_ind_stages > 0 && num_tex_gens == 0)
    return true;
  for (u32 i = 0; i < num_ind_stages; i++)
  {
    if (bpmem.tevindref.getTexCoord(i) >= num_tex_gens)
      return true;
  }

  bool tex_color_set = false;
  for (u32 stage = 0; stage < num_tev_stages; stage++)
  {
    const int odd = stage & 1;
    const TwoTevStageOrders& order = bpmem.tevorders[stage >> 1];
    const TevStageCombiner::ColorCombiner& cc = bpmem.combiners[stage].colorC;
    const TevStageCombiner::AlphaCombiner& ac = bpmem.combiners[stage].alphaC;
    const TevStageIndirect& indirect = bpmem.tevind[stage];

    // Indirect(): reads the indirect texture of stage bt, and bails out early on invalid values.
    if (indirect.matrix_id.Value() > IndMtxId::T)
      return true;
    if (indirect.bt >= num_ind_stages &&
        (indirect.bs != IndTexBumpAlpha::Off || indirect.matrix_index != IndMtxIndex::Off))
    {
      return true;
    }

    if (order.getEnable(odd))
    {
      tex_color_set = true;
      if (order.getTexCoord(odd) >= num_tex_gens)
        return true;
    }

    const auto uses_color_arg = [&](TevColorArg arg) {
      return cc.a == arg || cc.b == arg || cc.c == arg || cc.d == arg;
    };
    const auto uses_alpha_arg = [&](TevAlphaArg arg) {
      return ac.a == arg || ac.b == arg || ac.c == arg || ac.d == arg;
    };

    const bool uses_tex = uses_color_arg(TevColorArg::TexColor) ||
                          uses_color_arg(TevColorArg::TexAlpha) ||
                          uses_alpha_arg(TevAlphaArg::TexAlpha);
    if (uses_tex && !tex_color_set)
      return true;

    const bool uses_ras = uses_color_arg(TevColorArg::RasColor) ||
                          uses_color_arg(TevColorArg::RasAlpha) ||
                          uses_alpha_arg(TevAlphaArg::RasAlpha);
    const RasColorChan chan = order.getColorChan(odd);
    if (uses_ras && ((chan == RasColorChan::Color0 && num_color_chans < 1) ||
                     (chan == RasColorChan::Color1 && num_color_chans < 2)))
    {
      return true;
    }
  }

  // Z textures use the raw color of the last sampled texture.
  if (bpmem.ztex2.op != ZTexOp::Disabled && !tex_color_set)
    return true;

  return false;
}

void BeginBatch()
{
  TextureSampler::BeginBatch();

  s_pool.SetForceSingleThread(BatchReadsCarriedState());

  for (int i = 0; i < s_pool.GetNumThreads(); i++)
    s_pool.GetContext(i).tev.SetKonstColors();
}

void EndBatch()
{
  s_pool.Flush();
}

static void MergeThreadCounters(RasterContext& ctx)
{
  Tev::Counters& counters = ctx.tev.counters;

  for (int i = 0; i < PQ_NUM_MEMBERS; i++)
  {
    if (counters.perf_quad_calls[i] != 0)
      EfbInterface::AddPerfCounterQuadCalls(static_cast<PerfQueryType>(i),
                                            counters.perf_quad_calls[i]);
  }

  if (counters.bbox_updated)
  {
    BBoxManager::Update(counters.bbox_left, counters.bbox_right, counters.bbox_top,
                        counters.bbox_bottom);
  }

  ADDSTAT(g_stats.this_frame.rasterized_pixels, counters.rasterized_pixels);
  ADDSTAT(g_stats.this_frame.tev_pixels_in, counters.tev_pixels_in);
  ADDSTAT(g_stats.this_frame.tev_pixels_out, counters.tev_pixels_out);

  counters = {};
}

void ScissorChanged()
{
  auto scissor_result = BPFunctions::ComputeScissorRects(bpmem.scissorTL, bpmem.scissorBR,
                                                         bpmem.scissorOffset, xfmem.viewport);
  scissors = std::move(scissor_result.rectangles);
}

// Returns approximation of log2(f) in s28.4
// results are close enough to use for LOD
static s32 FixedLog2(float f)
{
  u32 x;
  std::memcpy(&x, &f, sizeof(u32));

  s32 logInt = ((x & 0x7F800000) >> 19) - 2032;  // integer part
  s32 logFract = (x & 0x007fffff) >> 19;         // approximate fractional part

  return logInt + logFract;
}

static inline int iround(float x)
{
  int t = (int)x;
  if ((x - t) >= 0.5)
    return t + 1;

  return t;
}

static void Draw(RasterContext& ctx, s32 x, s32 y, s32 xi, s32 yi)
{
  const TriangleJob& job = *ctx.job;
  Tev& tev = ctx.tev;
  RasterBlock& rasterBlock = ctx.rasterBlock;

  tev.counters.rasterized_pixels++;

  s32 z = (s32)std::clamp<float>(job.ZSlope.GetValue(x, y), 0.0f, 16777215.0f);

  if (bpmem.GetEmulatedZ() == EmulatedZ::Early)
  {
    // TODO: Test if perf regs are incremented even if test is disabled
    tev.IncPerfCounterQuadCount(PQ_ZCOMP_INPUT_ZCOMPLOC);
    if (bpmem.zmode.test_enable)
    {
      // early z
      if (!EfbInterface::ZCompare(x, y, z))
        return;
    }
    tev.IncPerfCounterQuadCount(PQ_ZCOMP_OUTPUT_ZCOMPLOC);
  }

  RasterBlockPixel& pixel = rasterBlock.Pixel[xi][yi];

  ctx.last_tev_key = GetOrderKey(ctx.job_index, x, y);

  tev.Position[0] = x;
  tev.Position[1] = y;
  tev.Position[2] = z;

  //  colors
  for (unsigned int i = 0; i < bpmem.genMode.numcolchans; i++)
  {
    for (int comp = 0; comp < 4; comp++)
    {
      const float color = job.ColorSlopes[i][comp].GetValue(x, y);
      tev.Color[i][comp] = (u8)std::clamp<float>(color, 0.0f, 255.0f);
    }
  }

  // tex coords
  for (unsigned int i = 0; i < bpmem.genMode.numtexgens; i++)
  {
    // multiply by 128 because TEV stores UVs as s17.7
    tev.Uv[i].s = (s32)(pixel.Uv[i][0] * 128);
    tev.Uv[i].t = (s32)(pixel.Uv[i][1] * 128);
  }

  for (unsigned int i = 0; i < bpmem.genMode.numindstages; i++)
  {
    tev.IndirectLod[i] = rasterBlock.IndirectLod[i];
    tev.IndirectLinear[i] = rasterBlock.IndirectLinear[i];
  }

  for (unsigned int i = 0; i <= bpmem.genMode.numtevstages; i++)
  {
    tev.TextureLod[i] = rasterBlock.TextureLod[i];
    tev.TextureLinear[i] = rasterBlock.TextureLinear[i];
  }

  tev.Draw();
}

static inline void CalculateLOD(const RasterBlock& rasterBlock, s32* lodp, bool* linear, u32 texmap,
                                u32 texcoord)
{
  auto texUnit = bpmem.tex.GetUnit(texmap);

  // LOD calculation requires data from the texture mode for bias, etc.
  // it does not seem to use the actual texture size
  const TexMode0& tm0 = texUnit.texMode0;
  const TexMode1& tm1 = texUnit.texMode1;

  float sDelta, tDelta;

  const float* uv00 = rasterBlock.Pixel[0][0].Uv[texcoord];
  const float* uv10 = rasterBlock.Pixel[1][0].Uv[texcoord];
  const float* uv01 = rasterBlock.Pixel[0][1].Uv[texcoord];

  float dudx = fabsf(uv00[0] - uv10[0]);
  float dvdx = fabsf(uv00[1] - uv10[1]);
  float dudy = fabsf(uv00[0] - uv01[0]);
  float dvdy = fabsf(uv00[1] - uv01[1]);

  if (tm0.diag_lod == LODType::Diagonal)
  {
    sDelta = dudx + dudy;
    tDelta = dvdx + dvdy;
  }
  else
  {
    sDelta = std::max(dudx, dudy);
    tDelta = std::max(dvdx, dvdy);
  }

  // get LOD in s28.4
  s32 lod = FixedLog2(std::max(sDelta, tDelta));

  // bias is s2.5
  int bias = tm0.lod_bias;
  bias >>= 1;
  lod += bias;

  *linear = ((lod > 0 && tm0.min_filter == FilterMode::Linear) ||
             (lod <= 0 && tm0.mag_filter == FilterMode::Linear));

  // NOTE: The order of comparisons for this clamp check matters.
  if (lod > static_cast<s32>(tm1.max_lod))
    lod = static_cast<s32>(tm1.max_lod);
  else if (lod < static_cast<s32>(tm1.min_lod))
    lod = static_cast<s32>(tm1.min_lod);

  *lodp = lod;
}

static void BuildBlock(RasterContext& ctx, s32 blockX, s32 blockY)
{
  const TriangleJob& job = *ctx.job;
  RasterBlock& rasterBlock = ctx.rasterBlock;

  ctx.last_block_key = GetOrderKey(ctx.job_index, blockX, blockY);

  for (s32 yi = 0; yi < BLOCK_SIZE; yi++)
  {
    for (s32 xi = 0; xi < BLOCK_SIZE; xi++)
    {
      RasterBlockPixel& pixel = rasterBlock.Pixel[xi][yi];

      s32 x = xi + blockX;
      s32 y = yi + blockY;

      float invW = 1.0f / job.WSlope.GetValue(x, y);
      pixel.InvW = invW;

      // tex coords
      for (unsigned int i = 0; i < bpmem.genMode.numtexgens; i++)
      {
        float projection = invW;
        float q = job.TexSlopes[i][2].GetValue(x, y) * invW;
        if (q != 0.0f)
          projection = invW / q;

        pixel.Uv[i][0] = job.TexSlopes[i][0].GetValue(x, y) * projection;
        pixel.Uv[i][1] = job.TexSlopes[i][1].GetValue(x, y) * projection;
      }
    }
  }

  for (unsigned int i = 0; i < bpmem.genMode.numindstages; i++)
  {
    u32 texmap = bpmem.tevindref.getTexMap(i);
    u32 texcoord = bpmem.tevindref.getTexCoord(i);

    CalculateLOD(rasterBlock, &rasterBlock.IndirectLod[i], &rasterBlock.IndirectLinear[i], texmap,
                 texcoord);
  }

  for (unsigned int i = 0; i <= bpmem.genMode.numtevstages; i++)
  {
    int stageOdd = i & 1;
    const TwoTevStageOrders& order = bpmem.tevorders[i >> 1];
    if (order.getEnable(stageOdd))
    {
      u32 texmap = order.getTexMap(stageOdd);
      u32 texcoord = order.getTexCoord(stageOdd);

      CalculateLOD(rasterBlock, &rasterBlock.TextureLod[i], &rasterBlock.TextureLinear[i], texmap,
                   texcoord);
    }
  }
}

void UpdateZSlope(const OutputVertexData* v0, const OutputVertexData* v1,
                  const OutputVertexData* v2, s32 x_off, s32 y_off)
{
  if (!bpmem.genMode.zfreeze)
  {
    const s32 X1 = iround(16.0f * (v0->screenPosition.x - x_off)) - 9;
    const s32 Y1 = iround(16.0f * (v0->screenPosition.y - y_off)) - 9;
    const SlopeContext ctx(v0, v1, v2, (X1 + 0xF) >> 4, (Y1 + 0xF) >> 4, x_off, y_off);
    ZSlope = Slope(v0->screenPosition.z, v1->screenPosition.z, v2->screenPosition.z, ctx);
  }
}

static void SetupTriangle(const OutputVertexData* v0, const OutputVertexData* v1,
                          const OutputVertexData* v2, const BPFunctions::ScissorRect& scissor)
{
  // The zslope should be updated now, even if the triangle is rejected by the scissor test, as
  // zfreeze depends on it
  UpdateZSlope(v0, v1, v2, scissor.x_off, scissor.y_off);

  // adapted from http://devmaster.net/posts/6145/advanced-rasterization

  // 28.4 fixed-point coordinates. rounded to nearest and adjusted to match hardware output
  // could also take floor and adjust -8
  const s32 Y1 = iround(16.0f * (v0->screenPosition.y - scissor.y_off)) - 9;
  const s32 Y2 = iround(16.0f * (v1->screenPosition.y - scissor.y_off)) - 9;
  const s32 Y3 = iround(16.0f * (v2->screenPosition.y - scissor.y_off)) - 9;

  const s32 X1 = iround(16.0f * (v0->screenPosition.x - scissor.x_off)) - 9;
  const s32 X2 = iround(16.0f * (v1->screenPosition.x - scissor.x_off)) - 9;
  const s32 X3 = iround(16.0f * (v2->screenPosition.x - scissor.x_off)) - 9;

  // Deltas
  const s32 DX12 = X1 - X2;
  const s32 DX23 = X2 - X3;
  const s32 DX31 = X3 - X1;

  const s32 DY12 = Y1 - Y2;
  const s32 DY23 = Y2 - Y3;
  const s32 DY31 = Y3 - Y1;

  // Bounding rectangle
  s32 minx = (std::min(std::min(X1, X2), X3) + 0xF) >> 4;
  s32 maxx = (std::max(std::max(X1, X2), X3) + 0xF) >> 4;
  s32 miny = (std::min(std::min(Y1, Y2), Y3) + 0xF) >> 4;
  s32 maxy = (std::max(std::max(Y1, Y2), Y3) + 0xF) >> 4;

  // scissor
  ASSERT(scissor.rect.left >= 0);
  ASSERT(scissor.rect.right <= static_cast<int>(EFB_WIDTH));
  ASSERT(scissor.rect.top >= 0);
  ASSERT(scissor.rect.bottom <= static_cast<int>(EFB_HEIGHT));

  minx = std::max(minx, scissor.rect.left);
  maxx = std::min(maxx, scissor.rect.right);
  miny = std::max(miny, scissor.rect.top);
  maxy = std::min(maxy, scissor.rect.bottom);

  if (minx >= maxx || miny >= maxy)
    return;

  TriangleJob& job = s_pool.AllocateJob();
  job.ZSlope = ZSlope;

  job.DX12 = DX12;
  job.DX23 = DX23;
  job.DX31 = DX31;
  job.DY12 = DY12;
  job.DY23 = DY23;
  job.DY31 = DY31;

  // Fixed-point deltas
  job.FDX12 = DX12 * 16;
  job.FDX23 = DX23 * 16;
  job.FDX31 = DX31 * 16;

  job.FDY12 = DY12 * 16;
  job.FDY23 = DY23 * 16;
  job.FDY31 = DY31 * 16;

  job.minx = minx;
  job.maxx = maxx;
  job.miny = miny;
  job.maxy = maxy;

  // Set up the remaining slopes
  const SlopeContext ctx(v0, v1, v2, (X1 + 0xF) >> 4, (Y1 + 0xF) >> 4, scissor.x_off,
                         scissor.y_off);

  float w[3] = {1.0f / v0->projectedPosition.w, 1.0f / v1->projectedPosition.w,
                1.0f / v2->projectedPosition.w};
  job.WSlope = Slope(w[0], w[1], w[2], ctx);

  for (unsigned int i = 0; i < bpmem.genMode.numcolchans; i++)
  {
    for (int comp = 0; comp < 4; comp++)
    {
      job.ColorSlopes[i][comp] =
          Slope(v0->color[i][comp], v1->color[i][comp], v2->color[i][comp], ctx);
    }
  }

  for (unsigned int i = 0; i < bpmem.genMode.numtexgens; i++)
  {
    job.TexSlopes[i][0] =
        Slope(v0->texCoords[i].x * w[0], v1->texCoords[i].x * w[1], v2->texCoords[i].x * w[2], ctx);
    job.TexSlopes[i][1] =
        Slope(v0->texCoords[i].y * w[0], v1->texCoords[i].y * w[1], v2->texCoords[i].y * w[2], ctx);
    job.TexSlopes[i][2] =
        Slope(v0->texCoords[i].z * w[0], v1->texCoords[i].z * w[1], v2->texCoords[i].z * w[2], ctx);
  }

  // Half-edge constants
  s32 C1 = DY12 * X1 - DX12 * Y1;
  s32 C2 = DY23 * X2 - DX23 * Y2;
  s32 C3 = DY31 * X3 - DX31 * Y3;

  // Correct for fill convention
  if (DY12 < 0 || (DY12 == 0 && DX12 > 0))
    C1++;
  if (DY23 < 0 || (DY23 == 0 && DX23 > 0))
    C2++;
  if (DY31 < 0 || (DY31 == 0 && DX31 > 0))
    C3++;

  job.C1 = C1;
  job.C2 = C2;
  job.C3 = C3;

  s_pool.PublishJob(u64(maxx - minx) * u64(maxy - miny));
}

static void RasterizeTriangle(RasterContext& context, int thread_index, int num_threads)
{
  const TriangleJob& job = *context.job;

  const s32 C1 = job.C1, C2 = job.C2, C3 = job.C3;
  const s32 DX12 = job.DX12, DX23 = job.DX23, DX31 = job.DX31;
  const s32 DY12 = job.DY12, DY23 = job.DY23, DY31 = job.DY31;
  const s32 FDX12 = job.FDX12, FDX23 = job.FDX23, FDX31 = job.FDX31;
  const s32 FDY12 = job.FDY12, FDY23 = job.FDY23, FDY31 = job.FDY31;
  const s32 minx = job.minx, maxx = job.maxx, miny = job.miny, maxy = job.maxy;

  // Start in corner of 2x2 block
  s32 block_minx = minx & ~(BLOCK_SIZE - 1);
  s32 block_miny = miny & ~(BLOCK_SIZE - 1);

  // Loop through blocks
  for (s32 y = block_miny & ~(BLOCK_SIZE - 1); y < maxy; y += BLOCK_SIZE)
  {
    // Skip rows that belong to other threads.
    if (num_threads > 1 && ((y >> BAND_SHIFT) % num_threads) != thread_index)
    {
      // Jump to the last block row of this band; the loop increment moves to the next band.
      y = (((y >> BAND_SHIFT) + 1) << BAND_SHIFT) - BLOCK_SIZE;
      continue;
    }

    for (s32 x = block_minx; x < maxx; x += BLOCK_SIZE)
    {
      s32 x1_ = (x + BLOCK_SIZE - 1);
      s32 y1_ = (y + BLOCK_SIZE - 1);

      // Corners of block
      s32 x0 = x << 4;
      s32 x1 = x1_ << 4;
      s32 y0 = y << 4;
      s32 y1 = y1_ << 4;

      // Evaluate half-space functions
      bool a00 = C1 + DX12 * y0 - DY12 * x0 > 0;
      bool a10 = C1 + DX12 * y0 - DY12 * x1 > 0;
      bool a01 = C1 + DX12 * y1 - DY12 * x0 > 0;
      bool a11 = C1 + DX12 * y1 - DY12 * x1 > 0;
      int a = (a00 << 0) | (a10 << 1) | (a01 << 2) | (a11 << 3);

      bool b00 = C2 + DX23 * y0 - DY23 * x0 > 0;
      bool b10 = C2 + DX23 * y0 - DY23 * x1 > 0;
      bool b01 = C2 + DX23 * y1 - DY23 * x0 > 0;
      bool b11 = C2 + DX23 * y1 - DY23 * x1 > 0;
      int b = (b00 << 0) | (b10 << 1) | (b01 << 2) | (b11 << 3);

      bool c00 = C3 + DX31 * y0 - DY31 * x0 > 0;
      bool c10 = C3 + DX31 * y0 - DY31 * x1 > 0;
      bool c01 = C3 + DX31 * y1 - DY31 * x0 > 0;
      bool c11 = C3 + DX31 * y1 - DY31 * x1 > 0;
      int c = (c00 << 0) | (c10 << 1) | (c01 << 2) | (c11 << 3);

      // Skip block when outside an edge
      if (a == 0x0 || b == 0x0 || c == 0x0)
        continue;

      BuildBlock(context, x, y);

      // Accept whole block when totally covered
      // We still need to check min/max x/y because of the scissor
      if (a == 0xF && b == 0xF && c == 0xF && x >= minx && x1_ < maxx && y >= miny && y1_ < maxy)
      {
        for (s32 iy = 0; iy < BLOCK_SIZE; iy++)
        {
          for (s32 ix = 0; ix < BLOCK_SIZE; ix++)
          {
            Draw(context, x + ix, y + iy, ix, iy);
          }
        }
      }
      else  // Partially covered block
      {
        s32 CY1 = C1 + DX12 * y0 - DY12 * x0;
        s32 CY2 = C2 + DX23 * y0 - DY23 * x0;
        s32 CY3 = C3 + DX31 * y0 - DY31 * x0;

        for (s32 iy = 0; iy < BLOCK_SIZE; iy++)
        {
          s32 CX1 = CY1;
          s32 CX2 = CY2;
          s32 CX3 = CY3;

          for (s32 ix = 0; ix < BLOCK_SIZE; ix++)
          {
            if (CX1 > 0 && CX2 > 0 && CX3 > 0)
            {
              // This check enforces the scissor rectangle, since it might not be aligned with the
              // blocks
              if (x + ix >= minx && x + ix < maxx && y + iy >= miny && y + iy < maxy)
                Draw(context, x + ix, y + iy, ix, iy);
            }

            CX1 -= FDY12;
            CX2 -= FDY23;
            CX3 -= FDY31;
          }

          CY1 += FDX12;
          CY2 += FDX23;
          CY3 += FDX31;
        }
      }
    }
  }
}

void DrawTriangleFrontFace(const OutputVertexData* v0, const OutputVertexData* v1,
                           const OutputVertexData* v2)
{
  INCSTAT(g_stats.this_frame.num_triangles_drawn);

  for (const auto& scissor : scissors)
    SetupTriangle(v0, v1, v2, scissor);
}
}  // namespace Rasterizer
