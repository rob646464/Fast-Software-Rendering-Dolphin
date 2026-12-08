// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/Rasterizer.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#elif defined(__linux__)
#include <fstream>
#include <set>
#include <string>
#include <utility>
#endif

#include <fmt/format.h>

#if defined(_M_X86_64)
#include <immintrin.h>
#elif defined(_M_ARM_64) && defined(_MSC_VER)
#include <intrin.h>
#endif

#include "Common/Assert.h"
#include "Common/CommonTypes.h"
#include "Common/Config/Config.h"
#include "Common/Thread.h"

#include "Core/Config/GraphicsSettings.h"

#include "Core/System.h"

#include "VideoBackends/Software/BatchState.h"
#include "VideoBackends/Software/Clipper.h"
#include "VideoBackends/Software/NativeVertexFormat.h"
#include "VideoBackends/Software/SWBoundingBox.h"
#include "VideoBackends/Software/SWEfbInterface.h"
#include "VideoBackends/Software/SWFrontEnd.h"
#include "VideoBackends/Software/Tev.h"
#include "VideoBackends/Software/TextureSampler.h"
#include "VideoCommon/BPFunctions.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/PerfQueryBase.h"
#include "VideoCommon/PixelShaderManager.h"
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

  float GetDX(s32 x) const { return xOff + (float)(x - x0); }
  float GetDY(s32 y) const { return yOff + (float)(y - y0); }

  // dx and dy from GetDX/GetDY of any slope created from the same SlopeContext
  float GetValueAt(float dx, float dy) const { return f0 + (dfdx * dx) + (dfdy * dy); }

  float GetValue(s32 x, s32 y) const { return GetValueAt(GetDX(x), GetDY(y)); }
};

// Everything needed to rasterize one triangle against one scissor rectangle.
//
// Like PCSX2's software renderer, triangles are set up on the GPU thread and then rasterized by
// worker threads, each of which owns interleaved bands of pixel rows. Rasterization is deferred:
// the GPU thread queues triangles (along with a snapshot of the GPU state of their batch) and moves
// on, and only waits for the workers when something needs to look at the results (EFB copies,
// clears and peeks, bounding box and perf query reads). Since every pixel row is always processed
// by the same thread, in submission order, the results are identical to rasterizing everything on
// a single thread.
struct TriangleJob
{
  enum class Type : u8
  {
    Triangle,
    Clear,
    Callback,
  };
  Type type;

  const BatchState* state;
  u64 batch_id;
  // Position of this triangle in submission order (for MergeCarryState)
  u64 order;

  Slope ZSlope;
  Slope WSlope;

  // Half-edge constants
  s32 C1, C2, C3;
  s32 DX12, DX23, DX31;
  s32 DY12, DY23, DY31;
  s32 FDX12, FDX23, FDX31;
  s32 FDY12, FDY23, FDY31;

  // Bounding rectangle (after scissor); for clears, the inclusive rectangle to clear
  s32 minx, maxx, miny, maxy;

  // Clears only
  u32 clear_color;
  u32 clear_z;

  // Callbacks only
  const std::function<void(int, int)>* callback;

  // Only the first numcolchans / numtexgens of these are set (and read). TexSlopes comes last so
  // that the unused ones don't need to be copied (see JobSize).
  Slope ColorSlopes[2][4];
  Slope TexSlopes[8][3];
};
static_assert(std::is_trivially_copyable_v<TriangleJob>);
static_assert(std::is_standard_layout_v<TriangleJob>);

// The part of a triangle job that is used when there are num_texgens texture coordinates.
static constexpr size_t JobSize(u32 num_texgens)
{
  return offsetof(TriangleJob, TexSlopes) + num_texgens * sizeof(TriangleJob::TexSlopes[0]);
}

// Per-pixel state that a batch starts from, for batches that read left-over state that they never
// write themselves (see GetCarryMode).
struct CarrySnapshot
{
  Tev tev;
  RasterBlock rasterBlock;
};

// Per-thread rasterization state
struct RasterContext
{
  RasterContext()
  {
    tev.IndirectLod = rasterBlock.IndirectLod;
    tev.IndirectLinear = rasterBlock.IndirectLinear;
    tev.TextureLod = rasterBlock.TextureLod;
    tev.TextureLinear = rasterBlock.TextureLinear;
  }
  RasterContext(const RasterContext&) = delete;
  RasterContext& operator=(const RasterContext&) = delete;

  Tev tev;
  RasterBlock rasterBlock;
#if defined(_M_X86_64)
  // The inputs of the last block drawn with Tev::DrawBlock (which keeps referring to them).
  Tev::BlockPixels block_pixels;
  // The tex coords of the block last set up by BuildBlock, as DrawBlock4 converts them.
  __m128i block_s[8];
  __m128i block_t[8];
  // For DOLPHIN_SW_BLOCKS=2 (see CheckBlock).
  std::unique_ptr<Tev> check_ref;
  std::unique_ptr<Tev> check_block;
  u64 check_batch_id = ~u64(0);
#endif
  const TriangleJob* job = nullptr;
  u64 batch_id = ~u64(0);

  // Position (in the order a single thread would process them) of the last pixel that updated
  // the Tev state, and of the last 2x2 block that updated rasterBlock. Used to work out which
  // thread holds the state that a single-threaded rasterizer would have ended up with.
  u64 last_tev_key = 0;
  u64 last_block_key = 0;
};

static inline u64 GetOrderKey(u64 job_order, s32 x, s32 y)
{
  // Blocks are processed in row-major order, then pixels within a block in row-major order.
  // Keys start at 1 << 20 so that 0 means "nothing processed".
  return ((job_order + 1) << 20) | (u64(y >> 1) << 11) | (u64(x >> 1) << 2) | (u64(y & 1) << 1) |
         u64(x & 1);
}
static_assert(EFB_WIDTH / 2 <= (1 << 9) && EFB_HEIGHT / 2 <= (1 << 9));

// Main-thread triangle setup state. Only ZSlope persists between triangles (for zfreeze).
static Slope ZSlope;

static std::vector<BPFunctions::ScissorRect> scissors;

// Rows are grouped into bands of 2^s_band_shift rows; band i is owned by lane (i % num_lanes).
// Bands must contain an even number of rows, since pixels are processed in 2x2 blocks. Set when
// the workers are started, so that every worker gets enough bands for the load to be balanced.
static int s_band_shift = 3;

static int ChooseBandShift(int num_lanes)
{
  // Prefer taller bands (better locality and less skipping), as long as every lane gets at
  // least 4 of them.
  for (int shift = 3; shift > 1; shift--)
  {
    if (((EFB_HEIGHT >> shift) / std::max(num_lanes, 1)) >= 4)
      return shift;
  }
  return 1;
}

// Returns the first row >= y in a band owned by the given worker.
static inline s32 NextOwnedRow(s32 y, int band_index, int num_bands)
{
  if (num_bands <= 1)
    return y;
  const s32 band = y >> s_band_shift;
  const int owner = band % num_bands;
  if (owner == band_index)
    return y;
  const s32 next_band = band + ((band_index - owner + num_bands) % num_bands);
  return next_band << s_band_shift;
}

// The rows of a job, for deciding quickly which lanes do any part of it, without dividing by the
// number of lanes for every lane or reading the job itself.
struct JobRows
{
  s32 first_row;
  s32 end_row;
  s32 first_band;
  // first_band % num_bands, or -1 to use NextOwnedRow (for rows above the EFB)
  s32 first_owner;
};

// More lanes balance the load better, but every lane looks at every job.
static constexpr int LANES_PER_WORKER = 8;
static constexpr int MAX_LANES = 96;
// Unclaimed lanes with work above which a worker wakes up all sleeping workers.
static constexpr int WAKE_ALL_LANES = 4;
static constexpr u64 JOB_RING_SIZE = 32768;
// Jobs queued before they're made visible to the workers (all queued jobs are made visible at the
// end of each batch and before waiting for the workers).
static constexpr u64 PUBLISH_JOBS = 8;
static constexpr u64 BATCH_RING_SIZE = 1024;
// Pauses that an idle vertex helper spins for before sleeping: batches often come in quick
// succession, and waking up a sleeping helper takes longer than transforming a small batch. Not
// much longer though: spinning helpers take time away from the hyperthreads they share a core
// with (such as the GPU thread's).
static constexpr int HELPER_SPIN = 1024;

namespace
{
inline void SpinPause()
{
#if defined(_M_X86_64)
  _mm_pause();
#elif defined(_M_ARM_64) && !defined(_MSC_VER)
  __asm__ __volatile__("yield");
#endif
}

// The current thread's host floating-point control state: the control bits of MXCSR on x86-64
// (not the exception flags), FPCR on ARM64.
inline u64 GetFloatControl()
{
#if defined(_M_X86_64)
  return _mm_getcsr() & ~u32(0x3f);
#elif defined(_M_ARM_64) && defined(_MSC_VER)
  return _ReadStatusReg(ARM64_FPCR);
#elif defined(_M_ARM_64)
  u64 fpcr;
  __asm__ __volatile__("mrs %0, fpcr" : "=r"(fpcr));
  return fpcr;
#else
  return 0;
#endif
}

inline void SetFloatControl(u64 control)
{
#if defined(_M_X86_64)
  _mm_setcsr(static_cast<u32>(control) | (_mm_getcsr() & 0x3f));
#elif defined(_M_ARM_64) && defined(_MSC_VER)
  _WriteStatusReg(ARM64_FPCR, control);
#elif defined(_M_ARM_64)
  __asm__ __volatile__("msr fpcr, %0" : : "r"(control));
#else
  (void)control;
#endif
}

// The floating-point control state this worker thread has set (see BatchState::float_control).
thread_local u64 t_float_control = 0;

inline void UseFloatControl(u64 control)
{
  if (control != t_float_control)
  {
    SetFloatControl(control);
    t_float_control = control;
  }
}

class RasterThreadPool
{
public:
  void Start(int num_workers);
  void Stop();

  // Returns the state slot for a new batch; the caller fills it in, then calls SubmitBatch.
  BatchState& AllocateBatch();
  // snapshot_carry: the batch reads per-pixel state left over from previous batches that it never
  // writes itself, so all threads can rasterize it once they start from that state.
  void SubmitBatch(bool snapshot_carry = false);
  void EndBatch();

  TriangleJob& AllocateJob();
  void PublishJob();

  // Waits until all queued triangles have been rasterized and folds the per-thread counters into
  // the global state. Must be called on the GPU thread.
  void Sync();
  // Waits until all triangles queued so far have been rasterized. May be called from any thread.
  void WaitForIdle();

  bool HasUnmergedWork() const { return m_unmerged.load(std::memory_order_acquire); }
  // Whether the caller runs a callback with this much work (see RunParallel) alone.
  bool ShouldRunInline(u32 work) const
  {
    if (m_lanes.empty())
      return false;
    return work == 0;
  }

private:
  // The EFB rows are divided between lanes (more lanes than threads). Each lane processes every
  // job in order, but only touches its own rows, and any thread can pick up a lane that has work
  // left. This balances the load between threads while keeping the results identical to
  // rasterizing everything on one thread.
  struct alignas(64) Lane
  {
    std::atomic<u64> read{0};  // jobs before this are done
    std::atomic<bool> busy{false};
  };

  void WorkerMain(int worker_index);
  void ProcessLane(int lane_index, u64 write);
  void WakeAnotherIfNeeded(u64 write, int claimed_lane);
  void WaitForWorkers(u64 target);
  void HelpWithLanes(u64 target);
  void MergeCarryState();
  void WakeSleepers();
  // Makes jobs queued so far visible to the workers.
  void PublishWrite();
  RasterContext& MainContext() { return *m_contexts[0]; }

  std::vector<std::unique_ptr<RasterContext>> m_contexts;  // [0] is the GPU thread's, then lanes
  std::vector<std::unique_ptr<Lane>> m_lanes;
  std::vector<std::thread> m_threads;
  int m_num_workers = 0;
  std::unique_ptr<TriangleJob[]> m_jobs;
  std::unique_ptr<JobRows[]> m_job_rows;  // for each job ring slot
  std::unique_ptr<BatchState[]> m_batches;
  std::unique_ptr<u64[]> m_batch_job_end;  // m_write after the last job of each batch slot
  std::vector<std::unique_ptr<CarrySnapshot>> m_carry;  // per batch slot, allocated when needed

  // GPU thread state
  u64 m_next_batch = 0;
  BatchState* m_current_batch = nullptr;
  u64 m_current_batch_id = 0;
  bool m_direct = true;  // rasterize jobs right away on the GPU thread
  u64 m_job_order = 0;
  u64 m_write_local = 0;
  u64 m_last_notify = 0;
  u64 m_write_published = 0;  // last value stored to m_write
  u64 m_known_done = 0;       // every lane has processed at least this many jobs

  alignas(64) std::atomic<u64> m_write{0};
  alignas(64) std::atomic<u32> m_sleepers{0};
  alignas(64) std::atomic<u64> m_wait_target{~u64(0)};
  std::atomic<bool> m_quit{false};
  // Set for every queued job, so keep it away from m_quit, which idle workers poll constantly.
  alignas(64) std::atomic<bool> m_unmerged{false};
};

RasterThreadPool s_pool;

class ChunkHelperPool
{
public:
  void Start(int num_helpers);
  void Stop();
  bool HasHelpers() const { return !m_threads.empty(); }

  // Returns false (and starts nothing) while another thread is using the helpers.
  bool StartChunks(ChunkFunc func, const void* context, u32 num_chunks);
  void WaitForChunk(u32 chunk);
  void WaitForChunkInOrder(u32 chunk);
  void FinishChunks();
  // For a thread other than the one using the helpers: runs chunks of the current set that no
  // helper has claimed yet. Returns whether it ran any.
  bool HelpFromOtherThread();

private:
  void HelperMain();
  // Claims and runs the next chunk of generation gen, if there's one left.
  bool RunNextChunk(u32 gen);

  std::vector<std::thread> m_threads;
  std::atomic<bool> m_quit{false};
  // Held by the thread using the helpers (the GPU thread or the front end thread), from
  // StartChunks to FinishChunks.
  std::mutex m_owner;

  // Generation of the current set of chunks; changed (and waited on) to start helpers.
  alignas(64) std::atomic<u32> m_gen{0};
  std::atomic<int> m_sleepers{0};
  // (generation << 32) | next chunk to claim: claiming checks the generation, so a helper still
  // looking for work from a previous set of chunks never claims a chunk of the next one.
  alignas(64) std::atomic<u64> m_claim{0};

  // Written by the GPU thread only between sets of chunks, while no chunk is running (helpers
  // looking for work from the previous set may still read them, but can't claim a chunk).
  ChunkFunc m_func = nullptr;
  const void* m_context = nullptr;
  std::atomic<u32> m_num_chunks{0};
  std::atomic<u64> m_float_control{0};
  // The generation in which each chunk last ran.
  std::unique_ptr<std::atomic<u32>[]> m_done;
  u32 m_done_capacity = 0;
};

ChunkHelperPool s_chunk_helpers;

void ChunkHelperPool::Start(int num_helpers)
{
  m_quit.store(false);
  m_gen.store(0);
  m_claim.store(0);
  // Generations count from 1 again: stamps from an earlier session must not match them.
  for (u32 i = 0; i < m_done_capacity; i++)
    m_done[i].store(0, std::memory_order_relaxed);
  for (int i = 0; i < num_helpers; i++)
    m_threads.emplace_back(&ChunkHelperPool::HelperMain, this);
}

void ChunkHelperPool::Stop()
{
  if (m_threads.empty())
    return;
  m_quit.store(true, std::memory_order_seq_cst);
  m_gen.fetch_add(1, std::memory_order_seq_cst);
  m_gen.notify_all();
  for (auto& thread : m_threads)
    thread.join();
  m_threads.clear();
}

bool ChunkHelperPool::StartChunks(ChunkFunc func, const void* context, u32 num_chunks)
{
  if (!m_owner.try_lock())
    return false;
  if (num_chunks > m_done_capacity)
  {
    m_done_capacity = std::max(num_chunks, m_done_capacity * 2);
    m_done = std::make_unique<std::atomic<u32>[]>(m_done_capacity);
    for (u32 i = 0; i < m_done_capacity; i++)
      m_done[i].store(0, std::memory_order_relaxed);
  }
  // Generation 0 is never used, as m_done starts out with zeroes.
  u32 gen = m_gen.load(std::memory_order_relaxed) + 1;
  if (gen == 0)
    gen = 1;
  // Switch m_claim to the new generation first, so that no helper can claim a chunk of the
  // previous generation with the new chunk count or function.
  m_claim.store(u64(gen) << 32, std::memory_order_seq_cst);
  m_func = func;
  m_context = context;
  m_num_chunks.store(num_chunks, std::memory_order_relaxed);
  m_float_control.store(GetFloatControl(), std::memory_order_relaxed);
  m_gen.store(gen, std::memory_order_seq_cst);
  if (m_sleepers.load(std::memory_order_seq_cst) != 0)
    m_gen.notify_all();
  return true;
}

bool ChunkHelperPool::RunNextChunk(u32 gen)
{
  u64 claim = m_claim.load(std::memory_order_acquire);
  u32 chunk;
  do
  {
    if (static_cast<u32>(claim >> 32) != gen)
      return false;
    chunk = static_cast<u32>(claim);
    if (chunk >= m_num_chunks.load(std::memory_order_relaxed))
      return false;
  } while (!m_claim.compare_exchange_weak(claim, claim + 1, std::memory_order_acq_rel));

  m_func(m_context, chunk);
  m_done[chunk].store(gen, std::memory_order_release);
  return true;
}

void ChunkHelperPool::WaitForChunk(u32 chunk)
{
  const u32 gen = m_gen.load(std::memory_order_relaxed);
  while (m_done[chunk].load(std::memory_order_acquire) != gen)
  {
    if (!RunNextChunk(gen))
      SpinPause();
  }
}

void ChunkHelperPool::WaitForChunkInOrder(u32 chunk)
{
  const u32 gen = m_gen.load(std::memory_order_relaxed);
  while (m_done[chunk].load(std::memory_order_acquire) != gen)
  {
    // Chunks are claimed in order, and the ones before this one have run, so if the next one to
    // claim isn't this one, another thread is running it.
    u64 claim = (u64(gen) << 32) | chunk;
    if (m_claim.load(std::memory_order_relaxed) == claim &&
        m_claim.compare_exchange_strong(claim, claim + 1, std::memory_order_acq_rel))
    {
      m_func(m_context, chunk);
      m_done[chunk].store(gen, std::memory_order_release);
      return;
    }
    SpinPause();
  }
}

void ChunkHelperPool::FinishChunks()
{
  const u32 num_chunks = m_num_chunks.load(std::memory_order_relaxed);
  for (u32 chunk = 0; chunk < num_chunks; chunk++)
    WaitForChunk(chunk);
  m_owner.unlock();
}

bool ChunkHelperPool::HelpFromOtherThread()
{
  if (m_threads.empty())
    return false;
  // Same as a helper: the function, context, chunk count and floating-point state are written
  // before m_gen, and a chunk is only claimed if m_claim is still at this generation (the owner
  // waits for every claimed chunk before starting another set).
  const u32 gen = m_gen.load(std::memory_order_acquire);
  const u64 claim = m_claim.load(std::memory_order_relaxed);
  if (static_cast<u32>(claim >> 32) != gen ||
      static_cast<u32>(claim) >= m_num_chunks.load(std::memory_order_relaxed))
  {
    return false;
  }
#if defined(_M_X86_64)
  // Run the chunks with the owner's floating-point state, then restore this thread's own,
  // exception flags included.
  const u32 saved_csr = _mm_getcsr();
  const u64 saved_float_control = t_float_control;
  t_float_control = GetFloatControl();
  UseFloatControl(m_float_control.load(std::memory_order_relaxed));
  bool ran = false;
  while (RunNextChunk(gen))
    ran = true;
  _mm_setcsr(saved_csr);
  t_float_control = saved_float_control;
  return ran;
#else
  return false;
#endif
}

void ChunkHelperPool::HelperMain()
{
  Common::SetCurrentThreadName("SW Vertex Helper");
  t_float_control = GetFloatControl();

  u32 seen_gen = 0;
  while (true)
  {
    // Wait for a new set of chunks: spin for a while, since another one usually follows quickly.
    u32 gen = m_gen.load(std::memory_order_acquire);
    for (int spin = 0; gen == seen_gen && spin < HELPER_SPIN; spin++)
    {
      SpinPause();
      gen = m_gen.load(std::memory_order_acquire);
    }
    while (gen == seen_gen)
    {
      m_sleepers.fetch_add(1, std::memory_order_seq_cst);
      m_gen.wait(seen_gen, std::memory_order_seq_cst);
      m_sleepers.fetch_sub(1, std::memory_order_seq_cst);
      gen = m_gen.load(std::memory_order_acquire);
    }
    seen_gen = gen;
    if (m_quit.load(std::memory_order_acquire))
      return;

    // m_float_control is written before m_gen is published.
    UseFloatControl(m_float_control.load(std::memory_order_relaxed));
    while (RunNextChunk(gen))
    {
    }
  }
}
}  // namespace

static void RasterizeTriangle(RasterContext& ctx, int band_index, int num_bands);
static void RunJob(RasterContext& ctx, int band_index, int num_bands);

static JobRows GetJobRows(const TriangleJob& job, int num_bands)
{
  JobRows rows;
  switch (job.type)
  {
  case TriangleJob::Type::Triangle:
    rows.first_row = job.miny & ~(BLOCK_SIZE - 1);
    rows.end_row = job.maxy;
    break;
  case TriangleJob::Type::Clear:
    rows.first_row = job.miny;
    rows.end_row = job.maxy < INT32_MAX ? job.maxy + 1 : INT32_MAX;
    break;
  default:
    // Every lane.
    rows.first_row = 0;
    rows.end_row = INT32_MAX;
    break;
  }
  rows.first_band = rows.first_row >> s_band_shift;
  rows.first_owner = rows.first_row >= 0 && num_bands > 1 ? rows.first_band % num_bands : -1;
  return rows;
}

// Whether any part of the job is done by the given lane: whether the first row >= first_row in
// a band owned by the lane is below end_row.
static inline bool RowsTouchLane(const JobRows& rows, int band_index, int num_bands)
{
  if (rows.first_owner < 0) [[unlikely]]
    return NextOwnedRow(rows.first_row, band_index, num_bands) < rows.end_row;
  // How many bands after the first one the next band owned by this lane is.
  int distance = band_index - rows.first_owner;
  if (distance < 0)
    distance += num_bands;
  const s32 next_row =
      distance == 0 ? rows.first_row : (rows.first_band + distance) << s_band_shift;
  return next_row < rows.end_row;
}

static void MergeThreadCounters(RasterContext& ctx);

void RasterThreadPool::Start(int num_workers)
{
  Stop();

  const int num_lanes = std::min(num_workers * LANES_PER_WORKER, MAX_LANES);

  m_jobs = std::make_unique<TriangleJob[]>(JOB_RING_SIZE);
  m_job_rows = std::make_unique<JobRows[]>(JOB_RING_SIZE);
  m_batches = std::make_unique<BatchState[]>(BATCH_RING_SIZE);
  m_batch_job_end = std::make_unique<u64[]>(BATCH_RING_SIZE);
  m_carry.clear();
  m_carry.resize(BATCH_RING_SIZE);
  m_contexts.clear();
  for (int i = 0; i < num_lanes + 1; i++)
    m_contexts.push_back(std::make_unique<RasterContext>());

  m_quit.store(false);
  m_write.store(0);
  m_write_local = 0;
  m_last_notify = 0;
  m_write_published = 0;
  m_known_done = 0;
  m_next_batch = 0;
  m_job_order = 0;
  m_current_batch = nullptr;
  m_direct = true;

  s_band_shift = ChooseBandShift(num_lanes);
  m_lanes.clear();
  for (int i = 0; i < num_lanes; i++)
    m_lanes.push_back(std::make_unique<Lane>());
  m_num_workers = num_workers;
  for (int i = 0; i < num_workers; i++)
    m_threads.emplace_back(&RasterThreadPool::WorkerMain, this, i);
}

void RasterThreadPool::Stop()
{
  if (!m_contexts.empty())
    Sync();

  if (!m_threads.empty())
  {
    // Change m_write so that sleeping workers wake up; they check m_quit before looking at jobs.
    m_quit.store(true, std::memory_order_seq_cst);
    m_write.fetch_add(1, std::memory_order_seq_cst);
    m_write.notify_all();
    for (auto& thread : m_threads)
      thread.join();
    m_threads.clear();
  }
  m_lanes.clear();
}

BatchState& RasterThreadPool::AllocateBatch()
{
  const u64 slot = m_next_batch % BATCH_RING_SIZE;
  // Wait until the workers are done with the batch that used this slot before.
  if (!m_lanes.empty())
    WaitForWorkers(m_batch_job_end[slot]);
  m_current_batch = &m_batches[slot];
  m_current_batch_id = m_next_batch++;
  return *m_current_batch;
}

void RasterThreadPool::SubmitBatch(bool snapshot_carry)
{
  m_current_batch->carry = nullptr;
  m_current_batch->float_control = GetFloatControl();
  if (m_lanes.empty())
  {
    m_direct = true;
  }
  else if (snapshot_carry && !m_current_batch->reads_carried_state)
  {
    // Every pixel of this batch sees the same left-over state (the batch never writes it), so
    // capture the state that a single-threaded rasterizer would start the batch with, and let
    // every thread start from it.
    Sync();
    MergeCarryState();
    auto& snapshot = m_carry[m_current_batch_id % BATCH_RING_SIZE];
    if (!snapshot)
      snapshot = std::make_unique<CarrySnapshot>();
    snapshot->tev.CopyCarryStateFrom(MainContext().tev);
    snapshot->rasterBlock = MainContext().rasterBlock;
    m_current_batch->carry = snapshot.get();
    m_direct = false;
  }
  else if (m_current_batch->reads_carried_state)
  {
    // Rasterize this batch right here, in order, starting from the per-pixel state that a
    // single-threaded rasterizer would have.
    Sync();
    MergeCarryState();
    m_direct = true;
  }
  else
  {
    m_direct = false;
  }
}

void RasterThreadPool::EndBatch()
{
  m_batch_job_end[m_current_batch_id % BATCH_RING_SIZE] = m_write_local;
  if (!m_direct)
    WakeSleepers();
}

TriangleJob& RasterThreadPool::AllocateJob()
{
  if (m_direct)
    return m_jobs[0];

  // Wait for a free slot in the ring.
  if (m_write_local >= JOB_RING_SIZE)
    WaitForWorkers(m_write_local - JOB_RING_SIZE + 1);
  return m_jobs[m_write_local % JOB_RING_SIZE];
}

void RasterThreadPool::PublishJob()
{
  TriangleJob& job = m_direct ? m_jobs[0] : m_jobs[m_write_local % JOB_RING_SIZE];
  job.state = m_current_batch;
  job.batch_id = m_current_batch_id;
  job.order = m_job_order++;

  if (m_direct)
  {
    RasterContext& ctx = MainContext();
    if (ctx.batch_id != job.batch_id)
    {
      ctx.tev.SetBatchState(*job.state);
      ctx.batch_id = job.batch_id;
    }
    ctx.job = &job;
    RunJob(ctx, 0, 1);
    m_unmerged.store(true, std::memory_order_release);
    return;
  }

  m_job_rows[m_write_local % JOB_RING_SIZE] = GetJobRows(job, static_cast<int>(m_lanes.size()));
  // Only write the flag when it changes (it's set once per batch of work, not per job).
  if (!m_unmerged.load(std::memory_order_relaxed))
    m_unmerged.store(true, std::memory_order_relaxed);
  m_write_local++;
  // Idle workers poll m_write, so publish jobs in small groups to keep the GPU thread from
  // fighting over that cache line for every triangle.
  if (m_write_local - m_write_published >= PUBLISH_JOBS)
    PublishWrite();
  // Waking up sleeping workers is a system call, so don't do it for every triangle.
  if (m_write_local - m_last_notify >= 64)
    WakeSleepers();
}

void RasterThreadPool::PublishWrite()
{
  if (m_write_published == m_write_local)
    return;
  m_write_published = m_write_local;
  m_write.store(m_write_local, std::memory_order_seq_cst);
}

void RasterThreadPool::WakeSleepers()
{
  PublishWrite();
  m_last_notify = m_write_local;
  // Wake up a single worker: waking up all of them costs a system call per thread on the GPU
  // thread. Woken workers wake up more workers if there's enough work (see WakeAnotherIfNeeded).
  if (m_sleepers.load(std::memory_order_seq_cst) != 0)
    m_write.notify_one();
}

void RasterThreadPool::WaitForWorkers(u64 target)
{
  // Usually the workers are already past the target (e.g. when reusing an old batch slot or job
  // ring entry), so don't pay for waking up sleeping workers in that case. The lowest lane
  // position seen is cached, so that the lanes (written by the workers) are only read again
  // once the target passes it.
  if (target <= m_known_done || m_lanes.empty())
    return;
  u64 min_read = ~u64(0);
  for (auto& lane : m_lanes)
    min_read = std::min(min_read, lane->read.load(std::memory_order_acquire));
  m_known_done = min_read;
  if (target <= min_read)
    return;

  WakeSleepers();
  HelpWithLanes(target);
  for (auto& lane : m_lanes)
  {
    for (int spin = 0; lane->read.load(std::memory_order_acquire) < target; spin++)
    {
      if (spin < 2048)
      {
        SpinPause();
        continue;
      }
      // Sleep until the lane reaches the target.
      m_wait_target.store(target, std::memory_order_seq_cst);
      const u64 read = lane->read.load(std::memory_order_seq_cst);
      if (read < target)
        lane->read.wait(read, std::memory_order_acquire);
    }
  }
  m_wait_target.store(~u64(0), std::memory_order_relaxed);
}

// Called by the GPU thread while waiting for the workers: instead of only waiting, process lanes
// that are behind the target and that no worker has claimed. Lanes have their own contexts, so
// the results don't depend on which thread processes them.
void RasterThreadPool::HelpWithLanes(u64 target)
{
#if defined(_M_X86_64)
  // Jobs set the host floating-point state they were queued with; restore the GPU thread's own
  // afterwards, exception flags included.
  const u32 saved_csr = _mm_getcsr();
  const u64 saved_float_control = t_float_control;
  t_float_control = GetFloatControl();

  const int num_lanes = static_cast<int>(m_lanes.size());
  bool did_work = true;
  while (did_work)
  {
    did_work = false;
    for (int i = 0; i < num_lanes; i++)
    {
      Lane& lane = *m_lanes[i];
      if (lane.read.load(std::memory_order_relaxed) >= target ||
          lane.busy.load(std::memory_order_relaxed) ||
          lane.busy.exchange(true, std::memory_order_acquire))
      {
        continue;
      }
      if (lane.read.load(std::memory_order_acquire) < target)
      {
        ProcessLane(i, target);
        did_work = true;
      }
      lane.busy.store(false, std::memory_order_release);
    }
  }

  _mm_setcsr(saved_csr);
  t_float_control = saved_float_control;
#else
  (void)target;
#endif
}

void RasterThreadPool::WaitForIdle()
{
  const u64 target = m_write.load(std::memory_order_acquire);
  for (auto& lane : m_lanes)
  {
    for (int spin = 0; lane->read.load(std::memory_order_acquire) < target; spin++)
    {
      if (spin < 2048)
      {
        SpinPause();
        continue;
      }
      // A lane can be left with work while every worker sleeps (a thread that held it while a
      // worker looked released it after processing only up to an older target), so wake them up.
      if ((spin & 255) == 0 && m_sleepers.load(std::memory_order_seq_cst) != 0)
        m_write.notify_all();
      std::this_thread::yield();
    }
  }
}

void RasterThreadPool::Sync()
{
  if (!m_lanes.empty())
    WaitForWorkers(m_write_local);

  if (m_unmerged.load(std::memory_order_acquire))
  {
    for (auto& context : m_contexts)
      MergeThreadCounters(*context);
    m_unmerged.store(false, std::memory_order_release);
  }
}

// Make the GPU thread's context hold the per-pixel state that it would hold had it processed
// every pixel itself (see GetCarryMode). Workers must be idle.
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

  RasterContext& main_context = MainContext();
  if (last_tev && last_tev != &main_context)
  {
    main_context.tev.CopyCarryStateFrom(last_tev->tev);
    main_context.last_tev_key = last_tev->last_tev_key;
  }
  if (last_block && last_block != &main_context)
  {
    main_context.rasterBlock = last_block->rasterBlock;
    main_context.last_block_key = last_block->last_block_key;
  }
}

void RasterThreadPool::WorkerMain(int worker_index)
{
  Common::SetCurrentThreadName(fmt::format("SW Rasterizer {}", worker_index).c_str());
  t_float_control = GetFloatControl();

  const int num_lanes = static_cast<int>(m_lanes.size());
  // Start looking at different lanes, so that workers tend to keep the same lanes.
  const int first_lane = worker_index * num_lanes / m_num_workers;

  int spin = 0;
  // m_write when this worker last looked at all lanes without finding work to do.
  u64 idle_write = ~u64(0);
  while (!m_quit.load(std::memory_order_acquire))
  {
    const u64 write = m_write.load(std::memory_order_acquire);

    // Looking at the lanes reads cache lines that other threads write, so while idle, only look
    // again once more jobs have been queued (and once in a while, in case a lane was released
    // with work left).
    if (write == idle_write && (spin & 255) != 0)
    {
      spin++;
      SpinPause();
      continue;
    }

    bool did_work = false;
    for (int i = 0; i < num_lanes; i++)
    {
      const int lane_index = (first_lane + i) % num_lanes;
      Lane& lane = *m_lanes[lane_index];
      if (lane.read.load(std::memory_order_relaxed) >= write ||
          lane.busy.load(std::memory_order_relaxed) ||
          lane.busy.exchange(true, std::memory_order_acquire))
      {
        continue;
      }
      WakeAnotherIfNeeded(write, lane_index);
      ProcessLane(lane_index, write);
      lane.busy.store(false, std::memory_order_release);
      did_work = true;
    }

    if (did_work)
    {
      spin = 0;
      idle_write = ~u64(0);
      continue;
    }
    idle_write = write;

    // Nothing to do (or all lanes with work left are being handled by other workers). Spin for a
    // while, since more work usually follows quickly, then sleep until more jobs are queued.
    if (spin++ < 1024)
    {
      SpinPause();
      continue;
    }
    m_sleepers.fetch_add(1, std::memory_order_seq_cst);
    if (m_write.load(std::memory_order_seq_cst) == write && !m_quit.load(std::memory_order_seq_cst))
      m_write.wait(write, std::memory_order_acquire);
    m_sleepers.fetch_sub(1, std::memory_order_seq_cst);
    spin = 0;
  }
}

// Called by a worker that just claimed a lane: if there are sleeping workers and other lanes have
// work that nobody has claimed, wake up one more worker, or all of them if there's a lot of work.
// This way the workers wake each other up as needed, instead of the GPU thread doing it.
void RasterThreadPool::WakeAnotherIfNeeded(u64 write, int claimed_lane)
{
  if (m_sleepers.load(std::memory_order_relaxed) == 0)
    return;
  const int num_lanes = static_cast<int>(m_lanes.size());
  int unclaimed = 0;
  for (int i = 1; i < num_lanes && unclaimed < WAKE_ALL_LANES; i++)
  {
    const Lane& lane = *m_lanes[(claimed_lane + i) % num_lanes];
    if (lane.read.load(std::memory_order_relaxed) < write &&
        !lane.busy.load(std::memory_order_relaxed))
    {
      unclaimed++;
    }
  }
  if (unclaimed >= WAKE_ALL_LANES)
    m_write.notify_all();
  else if (unclaimed > 0)
    m_write.notify_one();
}

void RasterThreadPool::ProcessLane(int lane_index, u64 write)
{
  Lane& lane = *m_lanes[lane_index];
  RasterContext& ctx = *m_contexts[lane_index + 1];
  const int num_lanes = static_cast<int>(m_lanes.size());

  u64 read = lane.read.load(std::memory_order_relaxed);
  for (; read < write; read++)
  {
    if (RowsTouchLane(m_job_rows[read % JOB_RING_SIZE], lane_index, num_lanes))
    {
      const TriangleJob& job = m_jobs[read % JOB_RING_SIZE];
      if (ctx.batch_id != job.batch_id)
      {
        ctx.tev.SetBatchState(*job.state);
        ctx.batch_id = job.batch_id;
        if (const CarrySnapshot* carry = job.state->carry)
        {
          ctx.tev.CopyCarryStateFrom(carry->tev);
          ctx.rasterBlock = carry->rasterBlock;
        }
      }
      ctx.job = &job;
      UseFloatControl(job.state->float_control);
      RunJob(ctx, lane_index, num_lanes);
      lane.read.store(read + 1, std::memory_order_release);
    }
    else if ((read & 63) == 63)
    {
      // Every other thread polls the lane positions, so only publish progress over skipped jobs
      // once in a while.
      lane.read.store(read + 1, std::memory_order_release);
    }
  }
  lane.read.store(read, std::memory_order_release);

  // Wake up the GPU thread if it's waiting for this lane.
  std::atomic_thread_fence(std::memory_order_seq_cst);
  if (read >= m_wait_target.load(std::memory_order_seq_cst))
    lane.read.notify_all();
}

// The number of physical cores (not hardware threads) available, or the number of hardware threads
// where that isn't known.
static int GetPhysicalCoreCount()
{
  const int hw_threads = std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
#ifdef _WIN32
  DWORD length = 0;
  GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &length);
  if (GetLastError() == ERROR_INSUFFICIENT_BUFFER && length != 0)
  {
    std::vector<u8> buffer(length);
    auto* const first = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data());
    if (GetLogicalProcessorInformationEx(RelationProcessorCore, first, &length))
    {
      int cores = 0;
      for (DWORD offset = 0; offset < length;)
      {
        const auto* const info = reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(
            buffer.data() + offset);
        if (info->Size == 0)
          break;
        if (info->Relationship == RelationProcessorCore)
          cores++;
        offset += info->Size;
      }
      if (cores > 0)
        return std::min(cores, hw_threads);
    }
  }
#elif defined(__APPLE__)
  int cores = 0;
  size_t size = sizeof(cores);
  if (sysctlbyname("hw.physicalcpu", &cores, &size, nullptr, 0) == 0 && cores > 0)
    return std::min(cores, hw_threads);
#elif defined(__linux__)
  std::set<std::pair<std::string, std::string>> cores;
  for (int cpu = 0; cpu < hw_threads; cpu++)
  {
    const std::string dir = fmt::format("/sys/devices/system/cpu/cpu{}/topology/", cpu);
    std::ifstream package_file(dir + "physical_package_id");
    std::ifstream core_file(dir + "core_id");
    std::string package, core;
    if (!(package_file >> package) || !(core_file >> core))
      return hw_threads;
    cores.emplace(package, core);
  }
  if (!cores.empty())
    return static_cast<int>(cores.size());
#endif
  return hw_threads;
}

void Init()
{
  // The other slopes are set each for each primitive drawn, but zfreeze means that the z slope
  // needs to be set to an (untested) default value.
  ZSlope = Slope();

  // The GPU thread sets up triangles, and the worker threads rasterize them. The GPU thread spends
  // much of its time waiting for the workers, so use one worker per physical core: a second worker
  // on the same core mostly adds contention, as rasterization is bound by the core's execution
  // units.
  int num_threads = Config::Get(Config::GFX_SW_RASTERIZER_THREADS);
  if (num_threads <= 0)
    num_threads = GetPhysicalCoreCount();
  num_threads = std::clamp(num_threads, 1, 64);
  s_pool.Start(num_threads == 1 ? 0 : num_threads);

  // Vertex helpers mostly run while the rasterizer threads are waiting for triangles, so use the
  // hardware threads that the rasterizer threads leave over (or at least one).
  if (num_threads > 1)
  {
    const int hw_threads = static_cast<int>(std::thread::hardware_concurrency());
    s_chunk_helpers.Start(std::clamp(hw_threads - num_threads, 1, 3));
  }
}

void Shutdown()
{
  SWFrontEnd::Drain();
  s_chunk_helpers.Stop();
  s_pool.Stop();
  TextureSampler::ClearCache();
}

bool HasChunkHelpers()
{
  return s_chunk_helpers.HasHelpers();
}

bool StartChunks(ChunkFunc func, const void* context, u32 num_chunks)
{
  return s_chunk_helpers.HasHelpers() && s_chunk_helpers.StartChunks(func, context, num_chunks);
}

void WaitForChunk(u32 chunk)
{
  s_chunk_helpers.WaitForChunk(chunk);
}

void WaitForChunkInOrder(u32 chunk)
{
  s_chunk_helpers.WaitForChunkInOrder(chunk);
}

void FinishChunks()
{
  s_chunk_helpers.FinishChunks();
}

bool HelpWhileWaiting()
{
  // Only the vertex chunks: the front end thread waits for them, while the raster lanes have
  // workers of their own (helping with those as well measured no better).
  return s_chunk_helpers.HelpFromOtherThread();
}

void Sync()
{
  SWFrontEnd::Drain();
  s_pool.Sync();
  // Nothing is queued or being rasterized now, so no batch refers to the texture cache. (Not so
  // in WaitForIdle, which other threads call, nor in s_pool.Sync, which also runs while a batch
  // is being drawn.)
  TextureSampler::Trim();
}

void WaitForIdle()
{
  SWFrontEnd::Drain();
  s_pool.WaitForIdle();
}

bool HasUnmergedWork()
{
  return SWFrontEnd::HasPendingWork() || s_pool.HasUnmergedWork();
}

u64 GetHostFloatControl()
{
  return GetFloatControl();
}

void UseHostFloatControl(u64 control)
{
  UseFloatControl(control);
}

void SyncHostFloatControl()
{
  t_float_control = GetFloatControl();
}

// Whether, with the given GPU state, a pixel may read Tev or raster block state that it didn't set
// itself, i.e. state left over from whichever pixel was drawn before it.
enum class CarryMode
{
  // Every pixel sets everything it reads.
  None,
  // Pixels read left-over state that no pixel of the batch writes, so they all see the state that
  // the batch starts with. Any thread can rasterize them once it starts from that state.
  StartState,
  // Pixels may read state left over from the previous pixel of the same batch. Such batches have
  // to be rasterized on a single thread, in order, to give the same results.
  Ordered,
};

static CarryMode GetCarryMode(const BPMemory& bp)
{
  const u32 num_tex_gens = bp.genMode.numtexgens;
  const u32 num_color_chans = bp.genMode.numcolchans;
  const u32 num_ind_stages = bp.genMode.numindstages;
  const u32 num_tev_stages = bp.genMode.numtevstages + 1;

  bool any_tex_enabled = false;
  for (u32 stage = 0; stage < num_tev_stages; stage++)
  {
    if (bp.tevorders[stage >> 1].getEnable(stage & 1))
      any_tex_enabled = true;
  }

  bool start_state = false;

  // Indirect stages sample using Uv[0] when there are no tex gens, and compute the LOD from the
  // raster block's coordinates for the given tex coord. Neither is written for tex coords that
  // don't exist.
  if (num_ind_stages > 0 && num_tex_gens == 0)
    start_state = true;
  for (u32 i = 0; i < num_ind_stages; i++)
  {
    if (bp.tevindref.getTexCoord(i) >= num_tex_gens)
      start_state = true;
  }

  // With fb_addprev, the first stage adds to the texture coordinates computed by the last stage
  // of the previous pixel.
  if (bp.tevind[0].fb_addprev)
    return CarryMode::Ordered;

  bool tex_color_set = false;
  for (u32 stage = 0; stage < num_tev_stages; stage++)
  {
    const int odd = stage & 1;
    const TwoTevStageOrders& order = bp.tevorders[stage >> 1];
    const TevStageCombiner::ColorCombiner& cc = bp.combiners[stage].colorC;
    const TevStageCombiner::AlphaCombiner& ac = bp.combiners[stage].alphaC;
    const TevStageIndirect& indirect = bp.tevind[stage];

    // Indirect() bails out early on invalid values, keeping the previous stage's (or pixel's)
    // results.
    if (indirect.matrix_id.Value() > IndMtxId::T)
      return CarryMode::Ordered;
    // Indirect() reads the indirect texture of stage bt, which is only sampled for existing
    // indirect stages.
    if (indirect.bt >= num_ind_stages &&
        (indirect.bs != IndTexBumpAlpha::Off || indirect.matrix_index != IndMtxIndex::Off))
    {
      start_state = true;
    }

    if (order.getEnable(odd))
    {
      tex_color_set = true;
      // The LOD is computed from the raster block's coordinates for this tex coord, which
      // aren't written for tex coords that don't exist.
      if (order.getTexCoord(odd) >= num_tex_gens)
        start_state = true;
    }

    const auto uses_color_arg = [&](TevColorArg arg) {
      return cc.a == arg || cc.b == arg || cc.c == arg || cc.d == arg;
    };
    const auto uses_alpha_arg = [&](TevAlphaArg arg) {
      return ac.a == arg || ac.b == arg || ac.c == arg || ac.d == arg;
    };

    // The texture color is only written by stages that sample a texture.
    const bool uses_tex = uses_color_arg(TevColorArg::TexColor) ||
                          uses_color_arg(TevColorArg::TexAlpha) ||
                          uses_alpha_arg(TevAlphaArg::TexAlpha);
    if (uses_tex && !tex_color_set)
    {
      if (any_tex_enabled)
        return CarryMode::Ordered;
      start_state = true;
    }

    // Colors are only written for existing color channels.
    const bool uses_ras = uses_color_arg(TevColorArg::RasColor) ||
                          uses_color_arg(TevColorArg::RasAlpha) ||
                          uses_alpha_arg(TevAlphaArg::RasAlpha);
    const RasColorChan chan = order.getColorChan(odd);
    if (uses_ras && ((chan == RasColorChan::Color0 && num_color_chans < 1) ||
                     (chan == RasColorChan::Color1 && num_color_chans < 2)))
    {
      start_state = true;
    }
  }

  // Z textures use the raw color of the last sampled texture, which is only written by stages
  // that sample a texture.
  if (bp.ztex2.op != ZTexOp::Disabled && !tex_color_set)
    start_state = true;

  return start_state ? CarryMode::StartState : CarryMode::None;
}

// The parts of CalculateLOD that only depend on bp, for each TEV stage that samples a texture.
static void PrepareLodPrograms(BatchState& state)
{
  const BPMemory& bp = state.bp;
  state.num_lod_programs = 0;
  for (unsigned int i = 0; i <= bp.genMode.numtevstages; i++)
  {
    const int stageOdd = i & 1;
    const TwoTevStageOrders& order = bp.tevorders[i >> 1];
    if (!order.getEnable(stageOdd))
      continue;
    const auto& texUnit = bp.tex.GetUnit(order.getTexMap(stageOdd));
    const TexMode0& tm0 = texUnit.texMode0;
    const TexMode1& tm1 = texUnit.texMode1;
    BatchState::LodProgram& program = state.lod_programs[state.num_lod_programs++];
    program.stage = static_cast<u8>(i);
    program.texcoord = static_cast<u8>(order.getTexCoord(stageOdd));
    program.diagonal = tm0.diag_lod == LODType::Diagonal;
    // bias is s2.5
    int bias = tm0.lod_bias;
    bias >>= 1;
    program.bias = bias;
    program.min_linear = tm0.min_filter == FilterMode::Linear;
    program.mag_linear = tm0.mag_filter == FilterMode::Linear;
    program.min_lod = static_cast<s32>(tm1.min_lod);
    program.max_lod = static_cast<s32>(tm1.max_lod);
  }
}

void PrepareBatch(BatchState& state, bool* snapshot_carry)
{
  // The texture cache can only be trimmed while no queued batch refers to it.
  if (TextureSampler::NeedsEviction())
  {
    SWFrontEnd::Drain();
    s_pool.Sync();
    TextureSampler::Evict();
  }

  auto& pixel_shader_manager = Core::System::GetInstance().GetPixelShaderManager();
  std::memcpy(static_cast<void*>(&state.bp), &bpmem, sizeof(BPMemory));
  state.colors = pixel_shader_manager.constants.colors;
  state.kcolors = pixel_shader_manager.constants.kcolors;
  state.viewport_wd = xfmem.viewport.wd;
  PrepareLodPrograms(state);
  const CarryMode carry_mode = GetCarryMode(state.bp);
  state.reads_carried_state = carry_mode == CarryMode::Ordered;
  TextureSampler::ResolveTextures(state);
  *snapshot_carry = carry_mode == CarryMode::StartState;
}

// The scissor rectangles depend on BP and XF registers, which can't change during a batch.
// Returns whether they were computed anew.
static bool UpdateScissors(const BPMemory& bp, const Viewport& viewport)
{
  static bool s_valid = false;
  static u32 s_tl, s_br, s_offset;
  static Viewport s_viewport;
  if (s_valid && s_tl == bp.scissorTL.hex && s_br == bp.scissorBR.hex &&
      s_offset == bp.scissorOffset.hex &&
      std::memcmp(&s_viewport, &viewport, sizeof(Viewport)) == 0)
  {
    return false;
  }
  s_valid = true;
  s_tl = bp.scissorTL.hex;
  s_br = bp.scissorBR.hex;
  s_offset = bp.scissorOffset.hex;
  s_viewport = viewport;
  auto scissor_result =
      BPFunctions::ComputeScissorRects(bp.scissorTL, bp.scissorBR, bp.scissorOffset, viewport);
  scissors = std::move(scissor_result.rectangles);
  return true;
}

void BeginPreparedBatch(const BatchState& prepared, bool snapshot_carry, const Viewport& viewport)
{
  BatchState& state = s_pool.AllocateBatch();
  std::memcpy(static_cast<void*>(&state), &prepared, sizeof(BatchState));
  UpdateScissors(state.bp, viewport);
  s_pool.SubmitBatch(snapshot_carry);
}

void EndBatch()
{
  s_pool.EndBatch();
}

void QueueClear()
{
  SWFrontEnd::Drain();
  // Clears only depend on BP state, but go through the same queue as triangles.
  if (TextureSampler::NeedsEviction())
  {
    s_pool.Sync();
    TextureSampler::Evict();
  }

  BatchState& state = s_pool.AllocateBatch();
  std::memcpy(static_cast<void*>(&state.bp), &bpmem, sizeof(BPMemory));
  state.reads_carried_state = false;
  for (auto& levels : state.tex_levels)
    levels.fill(nullptr);
  s_pool.SubmitBatch();

  TriangleJob& job = s_pool.AllocateJob();
  job.type = TriangleJob::Type::Clear;
  job.clear_color = (bpmem.clearcolorAR & 0xff) << 24 | bpmem.clearcolorGB << 8 |
                    (bpmem.clearcolorAR & 0xff00) >> 8;
  job.clear_z = bpmem.clearZValue;
  job.minx = bpmem.copyTexSrcXY.x;
  job.miny = bpmem.copyTexSrcXY.y;
  job.maxx = std::min(job.minx + bpmem.copyTexSrcWH.x, EFB_WIDTH - 1);
  job.maxy = std::min(job.miny + bpmem.copyTexSrcWH.y, EFB_HEIGHT - 1);
  s_pool.PublishJob();

  s_pool.EndBatch();
}

static void RunClear(const TriangleJob& job, int band_index, int num_bands)
{
  const BPMemory& bp = job.state->bp;
  u32 clear_color = job.clear_color;

  for (s32 y = NextOwnedRow(job.miny, band_index, num_bands); y <= job.maxy;
       y = NextOwnedRow(y + 1, band_index, num_bands))
  {
    for (s32 x = job.minx; x <= job.maxx; x++)
    {
      EfbInterface::SetColor(bp, static_cast<u16>(x), static_cast<u16>(y),
                             reinterpret_cast<u8*>(&clear_color));
      EfbInterface::SetDepth(bp, static_cast<u16>(x), static_cast<u16>(y), job.clear_z);
    }
  }
}

static void RunJob(RasterContext& ctx, int band_index, int num_bands)
{
  switch (ctx.job->type)
  {
  case TriangleJob::Type::Triangle:
    RasterizeTriangle(ctx, band_index, num_bands);
    break;
  case TriangleJob::Type::Clear:
    RunClear(*ctx.job, band_index, num_bands);
    break;
  case TriangleJob::Type::Callback:
    (*ctx.job->callback)(band_index, num_bands);
    break;
  }
}

void RunParallel(const std::function<void(int index, int count)>& func, u32 work)
{
  SWFrontEnd::Drain();
  s_pool.Sync();

  if (s_pool.ShouldRunInline(work))
  {
    func(0, 1);
    return;
  }

  BatchState& state = s_pool.AllocateBatch();
  std::memcpy(static_cast<void*>(&state.bp), &bpmem, sizeof(BPMemory));
  state.reads_carried_state = false;
  for (auto& levels : state.tex_levels)
    levels.fill(nullptr);
  s_pool.SubmitBatch();

  TriangleJob& job = s_pool.AllocateJob();
  job.type = TriangleJob::Type::Callback;
  job.callback = &func;
  s_pool.PublishJob();

  s_pool.EndBatch();
  s_pool.Sync();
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
  // The scissors are computed for each batch (see UpdateScissors).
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

static void DrawPixel(RasterContext& ctx, Tev& tev, s32 x, s32 y, s32 xi, s32 yi)
{
  const TriangleJob& job = *ctx.job;
  RasterBlock& rasterBlock = ctx.rasterBlock;

  tev.counters.rasterized_pixels++;

  const BPMemory& bp = job.state->bp;

  s32 z = (s32)std::clamp<float>(job.ZSlope.GetValue(x, y), 0.0f, 16777215.0f);

  if (bp.GetEmulatedZ() == EmulatedZ::Early)
  {
    // TODO: Test if perf regs are incremented even if test is disabled
    tev.IncPerfCounterQuadCount(PQ_ZCOMP_INPUT_ZCOMPLOC);
    if (bp.zmode.test_enable)
    {
      // early z
      if (!EfbInterface::ZCompare(bp, x, y, z))
        return;
    }
    tev.IncPerfCounterQuadCount(PQ_ZCOMP_OUTPUT_ZCOMPLOC);
  }

  RasterBlockPixel& pixel = rasterBlock.Pixel[xi][yi];

  ctx.last_tev_key = GetOrderKey(job.order, x, y);

  tev.Position[0] = x;
  tev.Position[1] = y;
  tev.Position[2] = z;

  //  colors
  // (All slopes except ZSlope are created from the same context as WSlope)
  const float dx = job.WSlope.GetDX(x);
  const float dy = job.WSlope.GetDY(y);
#if defined(_M_X86_64)
  const __m128 vdx = _mm_set1_ps(dx);
  const __m128 vdy = _mm_set1_ps(dy);
  for (unsigned int i = 0; i < bp.genMode.numcolchans; i++)
  {
    // Same as the scalar loop below, including NaN (which ends up as 0 either way).
    const Slope* s = job.ColorSlopes[i];
    const __m128 f0 = _mm_setr_ps(s[0].f0, s[1].f0, s[2].f0, s[3].f0);
    const __m128 dfdx = _mm_setr_ps(s[0].dfdx, s[1].dfdx, s[2].dfdx, s[3].dfdx);
    const __m128 dfdy = _mm_setr_ps(s[0].dfdy, s[1].dfdy, s[2].dfdy, s[3].dfdy);
    __m128 color = _mm_add_ps(_mm_add_ps(f0, _mm_mul_ps(dfdx, vdx)), _mm_mul_ps(dfdy, vdy));
    color = _mm_max_ps(_mm_setzero_ps(), _mm_min_ps(_mm_set1_ps(255.0f), color));
    __m128i bytes = _mm_cvttps_epi32(color);
    bytes = _mm_packs_epi32(bytes, bytes);
    bytes = _mm_packus_epi16(bytes, bytes);
    const u32 packed = static_cast<u32>(_mm_cvtsi128_si32(bytes));
    std::memcpy(tev.Color[i], &packed, sizeof(packed));
  }
  if constexpr (false)
#endif
    for (unsigned int i = 0; i < bp.genMode.numcolchans; i++)
    {
      for (int comp = 0; comp < 4; comp++)
      {
        const float color = job.ColorSlopes[i][comp].GetValueAt(dx, dy);
        tev.Color[i][comp] = (u8)std::clamp<float>(color, 0.0f, 255.0f);
      }
    }

  // tex coords
  for (unsigned int i = 0; i < bp.genMode.numtexgens; i++)
  {
    // multiply by 128 because TEV stores UVs as s17.7
    tev.Uv[i].s = (s32)(pixel.Uv[i][0] * 128);
    tev.Uv[i].t = (s32)(pixel.Uv[i][1] * 128);
  }

  // The Tev reads the LODs straight from rasterBlock (see RasterContext).
  tev.Draw();
}

static void Draw(RasterContext& ctx, s32 x, s32 y, s32 xi, s32 yi)
{
  DrawPixel(ctx, ctx.tev, x, y, xi, yi);
}

#if defined(_M_X86_64)
// DOLPHIN_SW_BLOCKS=2: every block drawn with Tev::DrawBlock is also run through Tev::Draw (up to
// the fog factor, without touching the EFB), and the results are compared. Mismatches go to the
// file named by DOLPHIN_SW_BLOCKS_LOG (or the log).
static bool CheckBlocks()
{
  static const bool check = [] {
    const char* env = std::getenv("DOLPHIN_SW_BLOCKS");
    return env && env[0] == '2';
  }();
  return check;
}

static void ReportBlockCheck(const char* what, const TriangleJob& job, s32 x, s32 y, int lane,
                             u32 got, u32 expected)
{
  static std::mutex mutex;
  static std::FILE* file = [] {
    const char* path = std::getenv("DOLPHIN_SW_BLOCKS_LOG");
    return path ? std::fopen(path, "a") : nullptr;
  }();
  static u64 reports = 0;
  std::lock_guard lock(mutex);
  if (++reports > 1000)
    return;
  const BPMemory& bp = job.state->bp;
  const std::string line = fmt::format(
      "block check {} mismatch at ({}, {}) lane {}: got {:08x} expected {:08x} (stages {} "
      "texgens {} colchans {} fog {} zmode {})",
      what, x, y, lane, got, expected, bp.genMode.numtevstages + 1, bp.genMode.numtexgens,
      bp.genMode.numcolchans, static_cast<u32>(bp.fog.c_proj_fsel.fsel.Value()), bp.zmode.hex);
  if (file)
  {
    std::fprintf(file, "%s\n", line.c_str());
    std::fflush(file);
  }
  else
  {
    ERROR_LOG_FMT(VIDEO, "{}", line);
  }
}

static void ReportBlockCount()
{
  static std::atomic<u64> blocks{0};
  const u64 n = blocks.fetch_add(1, std::memory_order_relaxed) + 1;
  if ((n & ((u64(1) << 22) - 1)) != 0)
    return;
  const char* path = std::getenv("DOLPHIN_SW_BLOCKS_LOG");
  if (std::FILE* file = path ? std::fopen(path, "a") : nullptr)
  {
    std::fprintf(file, "checked %llu blocks\n", static_cast<unsigned long long>(n));
    std::fclose(file);
  }
}

#endif

#if defined(_M_X86_64)
// Draw for the pixels of a block whose bits are set in cover (bit xi + 2 * yi), with the TEV
// stages run for all of them at once (Tev::DrawBlock). Same results as calling Draw for them in
// that order.
static void DrawBlock4Impl(RasterContext& ctx, s32 x, s32 y, u32 cover)
{
  const TriangleJob& job = *ctx.job;
  Tev& tev = ctx.tev;
  const BPMemory& bp = job.state->bp;

  // z for the 4 pixels, as in Draw: std::clamp, then a conversion that turns NaN into INT_MIN.
  alignas(16) s32 z_values[4];
  {
    const Slope& zs = job.ZSlope;
    const s32 rx = x - zs.x0;
    const s32 ry = y - zs.y0;
    const __m128 dx =
        _mm_add_ps(_mm_set1_ps(zs.xOff), _mm_cvtepi32_ps(_mm_setr_epi32(rx, rx + 1, rx, rx + 1)));
    const __m128 dy =
        _mm_add_ps(_mm_set1_ps(zs.yOff), _mm_cvtepi32_ps(_mm_setr_epi32(ry, ry, ry + 1, ry + 1)));
    const __m128 value =
        _mm_add_ps(_mm_add_ps(_mm_set1_ps(zs.f0), _mm_mul_ps(_mm_set1_ps(zs.dfdx), dx)),
                   _mm_mul_ps(_mm_set1_ps(zs.dfdy), dy));
    const __m128 clamped =
        _mm_min_ps(_mm_max_ps(value, _mm_setzero_ps()), _mm_set1_ps(16777215.0f));
    const __m128 nan = _mm_cmpunord_ps(value, value);
    const __m128i z = _mm_blendv_epi8(_mm_cvttps_epi32(clamped), _mm_set1_epi32(INT32_MIN),
                                      _mm_castps_si128(nan));
    _mm_store_si128(reinterpret_cast<__m128i*>(z_values), z);
  }

  const u32 covered = static_cast<u32>(std::popcount(cover));
  tev.counters.rasterized_pixels += covered;
  u32 mask = cover;
  if (bp.GetEmulatedZ() == EmulatedZ::Early)
  {
    // TODO: Test if perf regs are incremented even if test is disabled
    tev.counters.perf_quad_calls[PQ_ZCOMP_INPUT_ZCOMPLOC] += covered;
    if (bp.zmode.test_enable)
      mask = EfbInterface::ZCompareBlock(bp, static_cast<u16>(x), static_cast<u16>(y), z_values,
                                         cover);
    tev.counters.perf_quad_calls[PQ_ZCOMP_OUTPUT_ZCOMPLOC] += static_cast<u32>(std::popcount(mask));
  }
  if (mask == 0)
    return;
  // (Only now: the Tev may still refer to the inputs of the previous block.)
  Tev::BlockPixels& px = ctx.block_pixels;
  px.mask = mask;
  px.x = x;
  px.y = y;
  std::memcpy(px.z, z_values, sizeof(px.z));

  const u32 last = 31 - static_cast<u32>(std::countl_zero(mask));
  ctx.last_tev_key =
      GetOrderKey(job.order, x + static_cast<s32>(last & 1), y + static_cast<s32>(last >> 1));

  // colors, as in Draw (lanes: pixels (0, 0), (1, 0), (0, 1), (1, 1))
  const float dx0 = job.WSlope.GetDX(x);
  const float dx1 = job.WSlope.GetDX(x + 1);
  const float dy0 = job.WSlope.GetDY(y);
  const float dy1 = job.WSlope.GetDY(y + 1);
  const __m128 vdx = _mm_setr_ps(dx0, dx1, dx0, dx1);
  const __m128 vdy = _mm_setr_ps(dy0, dy0, dy1, dy1);
  const u32 num_colchans = bp.genMode.numcolchans;
  for (u32 i = 0; i < 2; i++)
  {
    for (int comp = 0; comp < 4; comp++)
    {
      if (i >= num_colchans)
      {
        px.color[i][comp] = _mm_set1_epi32(tev.Color[i][comp]);
        continue;
      }
      const Slope& s = job.ColorSlopes[i][comp];
      __m128 color = _mm_add_ps(_mm_add_ps(_mm_set1_ps(s.f0), _mm_mul_ps(_mm_set1_ps(s.dfdx), vdx)),
                                _mm_mul_ps(_mm_set1_ps(s.dfdy), vdy));
      color = _mm_max_ps(_mm_setzero_ps(), _mm_min_ps(_mm_set1_ps(255.0f), color));
      // NaN converts to INT_MIN, which Draw turns into 0 as well.
      px.color[i][comp] = _mm_max_epi32(_mm_cvttps_epi32(color), _mm_setzero_si128());
    }
  }

  // tex coords, as s17.7 values in 24 bits
  // (converted by BuildBlock)
  const u32 num_texgens = bp.genMode.numtexgens;
  for (u32 i = 0; i < num_texgens; i++)
  {
    px.s[i] = ctx.block_s[i];
    px.t[i] = ctx.block_t[i];
  }
  if (num_texgens == 0)
  {
    px.s[0] = _mm_set1_epi32(tev.Uv[0].s);
    px.t[0] = _mm_set1_epi32(tev.Uv[0].t);
  }

  tev.DrawBlock(px);
}

static void MergeCounters(Tev::Counters& into, const Tev::Counters& from)
{
  for (int i = 0; i < PQ_NUM_MEMBERS; i++)
    into.perf_quad_calls[i] += from.perf_quad_calls[i];
  into.rasterized_pixels += from.rasterized_pixels;
  into.tev_pixels_in += from.tev_pixels_in;
  into.tev_pixels_out += from.tev_pixels_out;
  if (from.bbox_updated)
  {
    into.bbox_updated = true;
    into.bbox_left = std::min(into.bbox_left, from.bbox_left);
    into.bbox_right = std::max(into.bbox_right, from.bbox_right);
    into.bbox_top = std::min(into.bbox_top, from.bbox_top);
    into.bbox_bottom = std::max(into.bbox_bottom, from.bbox_bottom);
  }
}

static bool SameCounters(const Tev::Counters& a, const Tev::Counters& b)
{
  return a.perf_quad_calls == b.perf_quad_calls && a.rasterized_pixels == b.rasterized_pixels &&
         a.tev_pixels_in == b.tev_pixels_in && a.tev_pixels_out == b.tev_pixels_out &&
         a.bbox_updated == b.bbox_updated &&
         (!a.bbox_updated || (a.bbox_left == b.bbox_left && a.bbox_right == b.bbox_right &&
                              a.bbox_top == b.bbox_top && a.bbox_bottom == b.bbox_bottom));
}

// DrawBlock4, checked against drawing the pixels with Draw: the EFB pixels of the block, the
// counters and the per-pixel state left behind must all be the same.
static void CheckedDrawBlock4(RasterContext& ctx, s32 x, s32 y, u32 cover)
{
  const TriangleJob& job = *ctx.job;
  if (!ctx.check_ref)
  {
    ctx.check_ref = std::make_unique<Tev>();
    ctx.check_block = std::make_unique<Tev>();
    for (Tev* tev : {ctx.check_ref.get(), ctx.check_block.get()})
    {
      tev->IndirectLod = ctx.rasterBlock.IndirectLod;
      tev->IndirectLinear = ctx.rasterBlock.IndirectLinear;
      tev->TextureLod = ctx.rasterBlock.TextureLod;
      tev->TextureLinear = ctx.rasterBlock.TextureLinear;
    }
  }
  Tev& ref = *ctx.check_ref;
  if (ctx.check_batch_id != job.batch_id)
  {
    ref.SetBatchState(*job.state);
    ctx.check_block->SetBatchState(*job.state);
    ctx.check_batch_id = job.batch_id;
  }
  // The state before the block (ctx.tev may still refer to the inputs of the previous block).
  ref.CopyCarryStateFrom(ctx.tev);

  u32 efb_before[8];
  EfbInterface::ReadBlockRaw(static_cast<u16>(x), static_cast<u16>(y), efb_before);

  // The block.
  const Tev::Counters counters = ctx.tev.counters;
  ctx.tev.counters = {};
  DrawBlock4Impl(ctx, x, y, cover);
  const Tev::Counters block_counters = ctx.tev.counters;
  ctx.tev.counters = counters;
  MergeCounters(ctx.tev.counters, block_counters);
  u32 efb_block[8];
  EfbInterface::ReadBlockRaw(static_cast<u16>(x), static_cast<u16>(y), efb_block);
  const u64 block_key = ctx.last_tev_key;

  // The pixels one by one, from the same EFB contents.
  EfbInterface::WriteBlockRaw(static_cast<u16>(x), static_cast<u16>(y), efb_before);
  ref.counters = {};
  for (u32 i = 0; i < 4; i++)
  {
    if ((cover >> i) & 1)
    {
      const s32 xi = static_cast<s32>(i & 1);
      const s32 yi = static_cast<s32>(i >> 1);
      DrawPixel(ctx, ref, x + xi, y + yi, xi, yi);
    }
  }
  u32 efb_ref[8];
  EfbInterface::ReadBlockRaw(static_cast<u16>(x), static_cast<u16>(y), efb_ref);
  EfbInterface::WriteBlockRaw(static_cast<u16>(x), static_cast<u16>(y), efb_block);

  for (int i = 0; i < 4; i++)
  {
    if (efb_block[i] != efb_ref[i])
      ReportBlockCheck("color", job, x, y, i, efb_block[i], efb_ref[i]);
    if (efb_block[4 + i] != efb_ref[4 + i])
      ReportBlockCheck("depth", job, x, y, i, efb_block[4 + i], efb_ref[4 + i]);
  }
  if (!SameCounters(block_counters, ref.counters))
  {
    ReportBlockCheck("counters", job, x, y, 0, block_counters.tev_pixels_out,
                     ref.counters.tev_pixels_out);
  }
  if (ctx.last_tev_key != block_key)
    ReportBlockCheck("key", job, x, y, 0, u32(block_key), u32(ctx.last_tev_key));
  // (DrawPixel doesn't set the key when no pixel passes early depth; DrawBlock4 doesn't either.)
  Tev& block = *ctx.check_block;
  block.CopyCarryStateFrom(ctx.tev);
  if (!block.SameCarryState(ref))
    ReportBlockCheck("state", job, x, y, 0, cover, 0);
  ReportBlockCount();
}

static void DrawBlock4(RasterContext& ctx, s32 x, s32 y, u32 cover)
{
  if (CheckBlocks()) [[unlikely]]
    CheckedDrawBlock4(ctx, x, y, cover);
  else
    DrawBlock4Impl(ctx, x, y, cover);
}
#endif

static inline void CalculateLOD(const BPMemory& bp, const RasterBlock& rasterBlock, s32* lodp,
                                bool* linear, u32 texmap, u32 texcoord)
{
  const auto& texUnit = bp.tex.GetUnit(texmap);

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

  ctx.last_block_key = GetOrderKey(job.order, blockX, blockY);
  const BPMemory& bp = job.state->bp;
  const unsigned int num_texgens = bp.genMode.numtexgens;

#if defined(_M_X86_64)
  // The same float operations as the scalar code below, done for the 4 pixels of the block at
  // once. Lanes are pixels (0,0), (1,0), (0,1), (1,1).
  {
    const Slope& w_slope = job.WSlope;
    const s32 rx = blockX - w_slope.x0;
    const s32 ry = blockY - w_slope.y0;
    const __m128 dx = _mm_add_ps(_mm_set1_ps(w_slope.xOff),
                                 _mm_cvtepi32_ps(_mm_setr_epi32(rx, rx + 1, rx, rx + 1)));
    const __m128 dy = _mm_add_ps(_mm_set1_ps(w_slope.yOff),
                                 _mm_cvtepi32_ps(_mm_setr_epi32(ry, ry, ry + 1, ry + 1)));
    const auto value_at = [&](const Slope& slope) {
      return _mm_add_ps(_mm_add_ps(_mm_set1_ps(slope.f0), _mm_mul_ps(_mm_set1_ps(slope.dfdx), dx)),
                        _mm_mul_ps(_mm_set1_ps(slope.dfdy), dy));
    };

    const __m128 inv_w = _mm_div_ps(_mm_set1_ps(1.0f), value_at(w_slope));
    alignas(16) float lanes[4];
    _mm_store_ps(lanes, inv_w);
    rasterBlock.Pixel[0][0].InvW = lanes[0];
    rasterBlock.Pixel[1][0].InvW = lanes[1];
    rasterBlock.Pixel[0][1].InvW = lanes[2];
    rasterBlock.Pixel[1][1].InvW = lanes[3];

    for (unsigned int i = 0; i < num_texgens; i++)
    {
      const __m128 q = _mm_mul_ps(value_at(job.TexSlopes[i][2]), inv_w);
      const __m128 nonzero = _mm_cmpneq_ps(q, _mm_setzero_ps());
      const __m128 projection =
          _mm_or_ps(_mm_and_ps(nonzero, _mm_div_ps(inv_w, q)), _mm_andnot_ps(nonzero, inv_w));
      const __m128 u = _mm_mul_ps(value_at(job.TexSlopes[i][0]), projection);
      const __m128 v = _mm_mul_ps(value_at(job.TexSlopes[i][1]), projection);
      // s17.7 values in 24 bits (see DrawBlock4Impl)
      const __m128 scale = _mm_set1_ps(128.0f);
      ctx.block_s[i] = _mm_srai_epi32(_mm_slli_epi32(_mm_cvttps_epi32(_mm_mul_ps(u, scale)), 8), 8);
      ctx.block_t[i] = _mm_srai_epi32(_mm_slli_epi32(_mm_cvttps_epi32(_mm_mul_ps(v, scale)), 8), 8);
      // (u0 v0 u1 v1) and (u2 v2 u3 v3)
      const __m128 uv01 = _mm_unpacklo_ps(u, v);
      const __m128 uv23 = _mm_unpackhi_ps(u, v);
      _mm_storel_pi(reinterpret_cast<__m64*>(rasterBlock.Pixel[0][0].Uv[i]), uv01);
      _mm_storeh_pi(reinterpret_cast<__m64*>(rasterBlock.Pixel[1][0].Uv[i]), uv01);
      _mm_storel_pi(reinterpret_cast<__m64*>(rasterBlock.Pixel[0][1].Uv[i]), uv23);
      _mm_storeh_pi(reinterpret_cast<__m64*>(rasterBlock.Pixel[1][1].Uv[i]), uv23);
    }
  }
  if constexpr (false)
#endif
    for (s32 yi = 0; yi < BLOCK_SIZE; yi++)
    {
      for (s32 xi = 0; xi < BLOCK_SIZE; xi++)
      {
        RasterBlockPixel& pixel = rasterBlock.Pixel[xi][yi];

        s32 x = xi + blockX;
        s32 y = yi + blockY;

        // (All slopes except ZSlope are created from the same context as WSlope)
        const float dx = job.WSlope.GetDX(x);
        const float dy = job.WSlope.GetDY(y);

        float invW = 1.0f / job.WSlope.GetValueAt(dx, dy);
        pixel.InvW = invW;

        // tex coords
        for (unsigned int i = 0; i < num_texgens; i++)
        {
          float projection = invW;
          float q = job.TexSlopes[i][2].GetValueAt(dx, dy) * invW;
          if (q != 0.0f)
            projection = invW / q;

          pixel.Uv[i][0] = job.TexSlopes[i][0].GetValueAt(dx, dy) * projection;
          pixel.Uv[i][1] = job.TexSlopes[i][1].GetValueAt(dx, dy) * projection;
        }
      }
    }

  for (unsigned int i = 0; i < bp.genMode.numindstages; i++)
  {
    u32 texmap = bp.tevindref.getTexMap(i);
    u32 texcoord = bp.tevindref.getTexCoord(i);

    CalculateLOD(bp, rasterBlock, &rasterBlock.IndirectLod[i], &rasterBlock.IndirectLinear[i],
                 texmap, texcoord);
  }

  // CalculateLOD for each TEV stage that samples a texture, with what only depends on bp done
  // beforehand (PrepareLodPrograms).
  const BatchState& state = *job.state;
  for (u32 k = 0; k < state.num_lod_programs; k++)
  {
    const BatchState::LodProgram& program = state.lod_programs[k];
    const float* uv00 = rasterBlock.Pixel[0][0].Uv[program.texcoord];
    const float* uv10 = rasterBlock.Pixel[1][0].Uv[program.texcoord];
    const float* uv01 = rasterBlock.Pixel[0][1].Uv[program.texcoord];

    const float dudx = fabsf(uv00[0] - uv10[0]);
    const float dvdx = fabsf(uv00[1] - uv10[1]);
    const float dudy = fabsf(uv00[0] - uv01[0]);
    const float dvdy = fabsf(uv00[1] - uv01[1]);
    const float sDelta = program.diagonal ? dudx + dudy : std::max(dudx, dudy);
    const float tDelta = program.diagonal ? dvdx + dvdy : std::max(dvdx, dvdy);

    // get LOD in s28.4
    s32 lod = FixedLog2(std::max(sDelta, tDelta)) + program.bias;
    rasterBlock.TextureLinear[program.stage] = lod > 0 ? program.min_linear : program.mag_linear;
    // NOTE: The order of comparisons for this clamp check matters.
    if (lod > program.max_lod)
      lod = program.max_lod;
    else if (lod < program.min_lod)
      lod = program.min_lod;
    rasterBlock.TextureLod[program.stage] = lod;
  }
}

// The slope used for depth: computed for every triangle (even ones that end up rejected by the
// scissor test, or culled) unless zfreeze is enabled, in which case the last one stays in use.
static Slope ComputeZSlope(const OutputVertexData* v0, const OutputVertexData* v1,
                           const OutputVertexData* v2, s32 x_off, s32 y_off)
{
  const s32 X1 = iround(16.0f * (v0->screenPosition.x - x_off)) - 9;
  const s32 Y1 = iround(16.0f * (v0->screenPosition.y - y_off)) - 9;
  const SlopeContext ctx(v0, v1, v2, (X1 + 0xF) >> 4, (Y1 + 0xF) >> 4, x_off, y_off);
  return Slope(v0->screenPosition.z, v1->screenPosition.z, v2->screenPosition.z, ctx);
}

void UpdateZSlope(const BPMemory& bp, const OutputVertexData* v0, const OutputVertexData* v1,
                  const OutputVertexData* v2, s32 x_off, s32 y_off)
{
  if (!bp.genMode.zfreeze)
    ZSlope = ComputeZSlope(v0, v1, v2, x_off, y_off);
}

namespace
{
// 28.4 fixed-point vertex positions of a triangle and its bounding rectangle within a scissor
// rectangle.
struct TriangleEdges
{
  s32 X1, X2, X3;
  s32 Y1, Y2, Y3;
  s32 minx, maxx, miny, maxy;
};
}  // namespace

// Returns false if the triangle doesn't cover any of the scissor rectangle.
static bool ComputeTriangleEdges(const OutputVertexData* v0, const OutputVertexData* v1,
                                 const OutputVertexData* v2,
                                 const BPFunctions::ScissorRect& scissor, TriangleEdges& e)
{
  // adapted from http://devmaster.net/posts/6145/advanced-rasterization

  // 28.4 fixed-point coordinates. rounded to nearest and adjusted to match hardware output
  // could also take floor and adjust -8
  e.Y1 = iround(16.0f * (v0->screenPosition.y - scissor.y_off)) - 9;
  e.Y2 = iround(16.0f * (v1->screenPosition.y - scissor.y_off)) - 9;
  e.Y3 = iround(16.0f * (v2->screenPosition.y - scissor.y_off)) - 9;

  e.X1 = iround(16.0f * (v0->screenPosition.x - scissor.x_off)) - 9;
  e.X2 = iround(16.0f * (v1->screenPosition.x - scissor.x_off)) - 9;
  e.X3 = iround(16.0f * (v2->screenPosition.x - scissor.x_off)) - 9;

  // Bounding rectangle
  s32 minx = (std::min(std::min(e.X1, e.X2), e.X3) + 0xF) >> 4;
  s32 maxx = (std::max(std::max(e.X1, e.X2), e.X3) + 0xF) >> 4;
  s32 miny = (std::min(std::min(e.Y1, e.Y2), e.Y3) + 0xF) >> 4;
  s32 maxy = (std::max(std::max(e.Y1, e.Y2), e.Y3) + 0xF) >> 4;

  // scissor
  ASSERT(scissor.rect.left >= 0);
  ASSERT(scissor.rect.right <= static_cast<int>(EFB_WIDTH));
  ASSERT(scissor.rect.top >= 0);
  ASSERT(scissor.rect.bottom <= static_cast<int>(EFB_HEIGHT));

  e.minx = std::max(minx, scissor.rect.left);
  e.maxx = std::min(maxx, scissor.rect.right);
  e.miny = std::max(miny, scissor.rect.top);
  e.maxy = std::min(maxy, scissor.rect.bottom);

  return e.minx < e.maxx && e.miny < e.maxy;
}

static void FillTriangleJob(TriangleJob& job, const BPMemory& bp, const TriangleEdges& e,
                            const OutputVertexData* v0, const OutputVertexData* v1,
                            const OutputVertexData* v2, const BPFunctions::ScissorRect& scissor,
                            const Slope& zslope)
{
  const s32 X1 = e.X1, X2 = e.X2, X3 = e.X3;
  const s32 Y1 = e.Y1, Y2 = e.Y2, Y3 = e.Y3;

  // Deltas
  const s32 DX12 = X1 - X2;
  const s32 DX23 = X2 - X3;
  const s32 DX31 = X3 - X1;

  const s32 DY12 = Y1 - Y2;
  const s32 DY23 = Y2 - Y3;
  const s32 DY31 = Y3 - Y1;

  job.type = TriangleJob::Type::Triangle;
  job.ZSlope = zslope;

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

  job.minx = e.minx;
  job.maxx = e.maxx;
  job.miny = e.miny;
  job.maxy = e.maxy;

  // Set up the remaining slopes
  const SlopeContext ctx(v0, v1, v2, (X1 + 0xF) >> 4, (Y1 + 0xF) >> 4, scissor.x_off,
                         scissor.y_off);

  float w[3] = {1.0f / v0->projectedPosition.w, 1.0f / v1->projectedPosition.w,
                1.0f / v2->projectedPosition.w};
  job.WSlope = Slope(w[0], w[1], w[2], ctx);

  for (unsigned int i = 0; i < bp.genMode.numcolchans; i++)
  {
    for (int comp = 0; comp < 4; comp++)
    {
      job.ColorSlopes[i][comp] =
          Slope(v0->color[i][comp], v1->color[i][comp], v2->color[i][comp], ctx);
    }
  }

  for (unsigned int i = 0; i < bp.genMode.numtexgens; i++)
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
}

static void SetupTriangle(const BPMemory& bp, const OutputVertexData* v0,
                          const OutputVertexData* v1, const OutputVertexData* v2,
                          const BPFunctions::ScissorRect& scissor)
{
  // The zslope should be updated now, even if the triangle is rejected by the scissor test, as
  // zfreeze depends on it
  UpdateZSlope(bp, v0, v1, v2, scissor.x_off, scissor.y_off);

  TriangleEdges edges;
  if (!ComputeTriangleEdges(v0, v1, v2, scissor, edges))
    return;

  TriangleJob& job = s_pool.AllocateJob();
  FillTriangleJob(job, bp, edges, v0, v1, v2, scissor, ZSlope);
  s_pool.PublishJob();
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
  // (skipping rows that belong to other threads)
  for (s32 y = NextOwnedRow(block_miny, thread_index, num_threads); y < maxy;
       y = NextOwnedRow(y + BLOCK_SIZE, thread_index, num_threads))
  {
#if defined(_M_X86_64)
    // The half-space functions at the 4 corners of the block (lanes: x0 y0, x1 y0, x0 y1, x1 y1)
    // for each edge. They are linear in x, so they're stepped from block to block, with the same
    // integer results as evaluating them for every block.
    const auto corners = [&](s32 C, s32 DX, s32 DY) {
      const s32 x0 = block_minx << 4;
      const s32 x1 = (block_minx + BLOCK_SIZE - 1) << 4;
      const s32 y0 = y << 4;
      const s32 y1 = (y + BLOCK_SIZE - 1) << 4;
      return _mm_setr_epi32(C + DX * y0 - DY * x0, C + DX * y0 - DY * x1, C + DX * y1 - DY * x0,
                            C + DX * y1 - DY * x1);
    };
    __m128i edge_a = corners(C1, DX12, DY12);
    __m128i edge_b = corners(C2, DX23, DY23);
    __m128i edge_c = corners(C3, DX31, DY31);
    const __m128i step_a = _mm_set1_epi32(DY12 * (BLOCK_SIZE << 4));
    const __m128i step_b = _mm_set1_epi32(DY23 * (BLOCK_SIZE << 4));
    const __m128i step_c = _mm_set1_epi32(DY31 * (BLOCK_SIZE << 4));
    const __m128i zero = _mm_setzero_si128();
#endif

    for (s32 x = block_minx; x < maxx; x += BLOCK_SIZE)
    {
      s32 x1_ = (x + BLOCK_SIZE - 1);
      s32 y1_ = (y + BLOCK_SIZE - 1);

      // Corners of block
      s32 x0 = x << 4;
      s32 y0 = y << 4;

#if defined(_M_X86_64)
      const int a = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(edge_a, zero)));
      const int b = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(edge_b, zero)));
      const int c = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpgt_epi32(edge_c, zero)));
      edge_a = _mm_sub_epi32(edge_a, step_a);
      edge_b = _mm_sub_epi32(edge_b, step_b);
      edge_c = _mm_sub_epi32(edge_c, step_c);
#else
      s32 x1 = x1_ << 4;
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
#endif

      // Skip block when outside an edge
      if (a == 0x0 || b == 0x0 || c == 0x0)
        continue;

      BuildBlock(context, x, y);

      // Accept whole block when totally covered
      // We still need to check min/max x/y because of the scissor
      if (a == 0xF && b == 0xF && c == 0xF && x >= minx && x1_ < maxx && y >= miny && y1_ < maxy)
      {
#if defined(_M_X86_64)
        if (context.tev.CanDrawBlocks())
        {
          DrawBlock4(context, x, y, 0xf);
          continue;
        }
#endif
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

        // The pixels to draw: bit ix + 2 * iy.
        u32 cover = 0;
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
                cover |= 1u << (ix + BLOCK_SIZE * iy);
            }

            CX1 -= FDY12;
            CX2 -= FDY23;
            CX3 -= FDY31;
          }

          CY1 += FDX12;
          CY2 += FDX23;
          CY3 += FDX31;
        }

#if defined(_M_X86_64)
        if (context.tev.CanDrawBlocks())
        {
          if (cover != 0)
            DrawBlock4(context, x, y, cover);
          continue;
        }
#endif
        for (u32 i = 0; i < 4; i++)
        {
          if ((cover >> i) & 1)
          {
            const s32 ix = static_cast<s32>(i & 1);
            const s32 iy = static_cast<s32>(i >> 1);
            Draw(context, x + ix, y + iy, ix, iy);
          }
        }
      }
    }
  }
}

void DrawTriangleFrontFace(const BPMemory& bp, const OutputVertexData* v0,
                           const OutputVertexData* v1, const OutputVertexData* v2)
{
  INCSTAT(g_stats.this_frame.num_triangles_drawn);

  for (const auto& scissor : scissors)
    SetupTriangle(bp, v0, v1, v2, scissor);
}

namespace
{
// The triangles that a chunk of a triangle list turned into, set up on a helper thread.
struct PreparedChunk
{
  // The first num_jobs are this chunk's jobs; the vector only grows, so that jobs aren't
  // constructed over and over.
  std::vector<TriangleJob> jobs;
  u32 num_jobs = 0;
  u32 rejected = 0;
  u32 culled = 0;
  u32 clipped = 0;
  u32 drawn = 0;
  // The last value ZSlope was set to while processing the chunk, if any.
  bool has_zslope = false;
  Slope zslope;
};

// Does what ProcessTriangle -> DrawTriangleFrontFace -> SetupTriangle do, but records the jobs
// and the changes to global state instead. It reads no global state: bp and scissor_rects are
// those of the batch, and frozen_zslope is the slope its triangles get if zfreeze is on.
class PreparingSink final : public Clipper::TriangleSink
{
public:
  PreparingSink(PreparedChunk& out, const BPMemory& bp,
                const std::vector<BPFunctions::ScissorRect>& scissor_rects,
                const Slope& frozen_zslope)
      : m_out(out), m_bp(bp), m_scissors(scissor_rects), m_frozen_zslope(frozen_zslope),
        m_zfreeze(bp.genMode.zfreeze)
  {
  }

  void Rejected() override { m_out.rejected++; }

  void Culled(const OutputVertexData* v0, const OutputVertexData* v1,
              const OutputVertexData* v2) override
  {
    m_out.culled++;
    SetZSlope(v0, v1, v2, m_bp.scissorOffset.x * 2, m_bp.scissorOffset.y * 2);
  }

  void Clipped() override { m_out.clipped++; }

  void Draw(const OutputVertexData* v0, const OutputVertexData* v1,
            const OutputVertexData* v2) override
  {
    m_out.drawn++;
    for (const auto& scissor : m_scissors)
    {
      SetZSlope(v0, v1, v2, scissor.x_off, scissor.y_off);
      TriangleEdges edges;
      if (!ComputeTriangleEdges(v0, v1, v2, scissor, edges))
        continue;
      if (m_out.num_jobs == m_out.jobs.size())
        m_out.jobs.emplace_back();
      FillTriangleJob(m_out.jobs[m_out.num_jobs++], m_bp, edges, v0, v1, v2, scissor,
                      m_zfreeze ? m_frozen_zslope : m_out.zslope);
    }
  }

private:
  void SetZSlope(const OutputVertexData* v0, const OutputVertexData* v1, const OutputVertexData* v2,
                 s32 x_off, s32 y_off)
  {
    if (m_zfreeze)
      return;
    m_out.zslope = ComputeZSlope(v0, v1, v2, x_off, y_off);
    m_out.has_zslope = true;
  }

  PreparedChunk& m_out;
  const BPMemory& m_bp;
  const std::vector<BPFunctions::ScissorRect>& m_scissors;
  const Slope& m_frozen_zslope;
  bool m_zfreeze;
};

std::vector<PreparedChunk> s_prepared_chunks;
thread_local std::unique_ptr<Clipper::ClipContext, Clipper::ClipContextDeleter> t_clip_context;

// Clips and sets up triangles first to last - 1 of a triangle list (see DrawTriangleList) into
// out. Other than out, it only writes to memory of the calling thread.
void PrepareTriangles(PreparedChunk& out, const XFMemory& xf, const BPMemory& bp,
                      const std::vector<BPFunctions::ScissorRect>& scissor_rects,
                      const Slope& frozen_zslope, const OutputVertexData* vertices,
                      u32 first_index, const u16* indices, u32 first, u32 last)
{
  if (!t_clip_context)
    t_clip_context = Clipper::CreateContext();
  out.num_jobs = 0;
  out.rejected = out.culled = out.clipped = out.drawn = 0;
  out.has_zslope = false;
  PreparingSink sink(out, bp, scissor_rects, frozen_zslope);

  for (u32 t = first; t < last; t++)
  {
    // Each triangle gets its own copies of its vertices, which clipping modifies.
    OutputVertexData v[3];
    for (int k = 0; k < 3; k++)
    {
      std::memcpy(static_cast<void*>(&v[k]), &vertices[indices[3 * t + k] - first_index],
                  sizeof(OutputVertexData));
    }
    Clipper::ProcessTriangle(*t_clip_context, sink, xf, bp, &v[0], &v[1], &v[2]);
  }
}
}  // namespace

void DrawTriangleList(const XFMemory& xf, const BPMemory& bp, const OutputVertexData* vertices,
                      u32 first_index, const u16* indices, u32 num_triangles)
{
  constexpr u32 TRIANGLES_PER_CHUNK = 16;
  const u32 num_chunks = (num_triangles + TRIANGLES_PER_CHUNK - 1) / TRIANGLES_PER_CHUNK;
  if (s_prepared_chunks.size() < num_chunks)
    s_prepared_chunks.resize(num_chunks);

  // Nothing changes the scissors, bp or xf until this returns, and ZSlope is only written below
  // (and only when zfreeze is off, in which case the helpers don't read it).
  const Slope frozen_zslope = ZSlope;
  const size_t job_size = JobSize(bp.genMode.numtexgens);

  const auto prepare_chunk = [&](u32 chunk) {
    const u32 first = chunk * TRIANGLES_PER_CHUNK;
    const u32 last = std::min(first + TRIANGLES_PER_CHUNK, num_triangles);
    PrepareTriangles(s_prepared_chunks[chunk], xf, bp, scissors, frozen_zslope, vertices,
                     first_index, indices, first, last);
  };
  const bool on_helpers = StartChunks(prepare_chunk, num_chunks);

  for (u32 chunk = 0; chunk < num_chunks; chunk++)
  {
    if (on_helpers)
      WaitForChunk(chunk);
    else
      prepare_chunk(chunk);
    const PreparedChunk& out = s_prepared_chunks[chunk];
    const u32 first = chunk * TRIANGLES_PER_CHUNK;
    const u32 count = std::min(first + TRIANGLES_PER_CHUNK, num_triangles) - first;
    ADDSTAT(g_stats.this_frame.num_triangles_in, count);
    ADDSTAT(g_stats.this_frame.num_triangles_rejected, out.rejected);
    ADDSTAT(g_stats.this_frame.num_triangles_culled, out.culled);
    ADDSTAT(g_stats.this_frame.num_triangles_clipped, out.clipped);
    ADDSTAT(g_stats.this_frame.num_triangles_drawn, out.drawn);

    for (u32 i = 0; i < out.num_jobs; i++)
    {
      TriangleJob& job = s_pool.AllocateJob();
      std::memcpy(static_cast<void*>(&job), &out.jobs[i], job_size);
      s_pool.PublishJob();
    }
    if (out.has_zslope)
      ZSlope = out.zslope;
  }

  if (on_helpers)
    FinishChunks();
}

struct PreparedBatch
{
  PreparedChunk out;
  // The scissor rectangles of the batch (see AddGroupBatch).
  const std::vector<BPFunctions::ScissorRect>* scissor_rects = nullptr;
};

namespace
{
// The batches of the current group and the sets of scissor rectangles they use. (Deques, since
// their elements stay where they are when one is added.)
std::deque<PreparedBatch> s_group_batches;
u32 s_group_size = 0;
std::deque<std::vector<BPFunctions::ScissorRect>> s_group_scissors;
u32 s_group_scissors_used = 0;
// What triangles are set up with ahead of their turn if zfreeze is on (see DrawPreparedBatch).
const Slope s_unset_zslope;
}  // namespace

void BeginBatchGroup()
{
  s_group_size = 0;
  s_group_scissors_used = 0;
}

PreparedBatch& AddGroupBatch(const BPMemory& bp, const Viewport& viewport)
{
  // The rectangles are computed just as BeginPreparedBatch would (this is called for the same
  // batches, in the same order, with the same floating-point control state), but the batch gets
  // a copy, since those of later batches replace them before it is set up.
  if (UpdateScissors(bp, viewport) || s_group_scissors_used == 0)
  {
    if (s_group_scissors_used == s_group_scissors.size())
      s_group_scissors.emplace_back();
    s_group_scissors[s_group_scissors_used++] = scissors;
  }
  if (s_group_size == s_group_batches.size())
    s_group_batches.emplace_back();
  PreparedBatch& batch = s_group_batches[s_group_size++];
  batch.scissor_rects = &s_group_scissors[s_group_scissors_used - 1];
  return batch;
}

void PrepareTriangleList(PreparedBatch& prepared, const XFMemory& xf, const BPMemory& bp,
                         const OutputVertexData* vertices, u32 first_index, const u16* indices,
                         u32 num_triangles)
{
  PrepareTriangles(prepared.out, xf, bp, *prepared.scissor_rects, s_unset_zslope, vertices,
                   first_index, indices, 0, num_triangles);
}

void DrawPreparedBatch(const PreparedBatch& prepared, const BatchState& prepared_state,
                       bool snapshot_carry, u32 num_indices)
{
  BatchState& state = s_pool.AllocateBatch();
  std::memcpy(static_cast<void*>(&state), &prepared_state, sizeof(BatchState));
  s_pool.SubmitBatch(snapshot_carry);

  const PreparedChunk& out = prepared.out;
  ADDSTAT(g_stats.this_frame.num_vertices_loaded, num_indices);
  ADDSTAT(g_stats.this_frame.num_triangles_in, num_indices / 3);
  ADDSTAT(g_stats.this_frame.num_triangles_rejected, out.rejected);
  ADDSTAT(g_stats.this_frame.num_triangles_culled, out.culled);
  ADDSTAT(g_stats.this_frame.num_triangles_clipped, out.clipped);
  ADDSTAT(g_stats.this_frame.num_triangles_drawn, out.drawn);

  // With zfreeze, every triangle of the batch gets the slope that the batches before it left
  // (which wasn't known when it was set up); otherwise, the batch leaves its own last one.
  const bool zfreeze = state.bp.genMode.zfreeze;
  const size_t job_size = JobSize(state.bp.genMode.numtexgens);
  for (u32 i = 0; i < out.num_jobs; i++)
  {
    TriangleJob& job = s_pool.AllocateJob();
    std::memcpy(static_cast<void*>(&job), &out.jobs[i], job_size);
    if (zfreeze)
      job.ZSlope = ZSlope;
    s_pool.PublishJob();
  }
  if (out.has_zslope)
    ZSlope = out.zslope;

  s_pool.EndBatch();
}
}  // namespace Rasterizer
