// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/SWFrontEnd.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <thread>
#include <vector>

#if defined(_M_X86_64)
#include <immintrin.h>
#endif

#include "Common/Assert.h"
#include "Common/Thread.h"

#include "VideoBackends/Software/Rasterizer.h"
#include "VideoCommon/XFMemory.h"

namespace SWFrontEnd
{
namespace
{
// The queue is a ring of records, each starting with a header and taking a multiple of ALIGN
// bytes. Positions in it only ever grow (the offset in the ring is the position modulo its size).
enum class RecordType : u32
{
  Draw,     // DrawInfo, then the vertices, then the indices
  XFWrite,  // address, count, then count words to write to the XF copy
  Wrap,     // nothing (the rest of the ring is unused)
  Quit,
};

struct RecordHeader
{
  RecordType type;
  u32 size;  // of the whole record
};

constexpr size_t ALIGN = 64;
constexpr size_t RING_SIZE = size_t(64) << 20;
// Records bigger than this are drawn right away on the GPU thread instead.
constexpr size_t MAX_RECORD_SIZE = RING_SIZE / 4;
constexpr int SPIN = 4000;

constexpr size_t RoundUp(size_t n)
{
  return (n + ALIGN - 1) & ~(ALIGN - 1);
}

constexpr size_t HEADER_SIZE = RoundUp(sizeof(RecordHeader));
constexpr size_t DRAW_INFO_SIZE = RoundUp(sizeof(DrawInfo));

inline void Pause()
{
#if defined(_M_X86_64)
  _mm_pause();
#endif
}

DrawFunc s_draw = nullptr;
PrepareFunc s_prepare = nullptr;
bool s_threaded = false;
std::thread s_thread;
u8* s_ring = nullptr;
// The XF state that the front end thread draws with.
XFMemory s_xf_copy;

// GPU thread state
u64 s_write_local = 0;  // end of the records written so far
u8* s_pending_record = nullptr;
u32 s_pending_size = 0;
u32 s_pending_vertex_bytes = 0;
u32 s_pending_num_indices = 0;
bool s_pending_direct = false;
DrawInfo s_direct_info;

alignas(64) std::atomic<u64> s_write{0};  // end of the records the front end thread may read
alignas(64) std::atomic<u64> s_read{0};   // end of the records it has finished
alignas(64) std::atomic<u32> s_sleeping{0};

void Commit(u32 size)
{
  s_write_local += size;
  s_write.store(s_write_local, std::memory_order_seq_cst);
  if (s_sleeping.load(std::memory_order_seq_cst) != 0)
    s_write.notify_one();
}

void WaitForSpace(u64 end)
{
  int spins = 0;
  while (end - s_read.load(std::memory_order_acquire) > RING_SIZE)
  {
    if (++spins < SPIN)
      Pause();
    else
      std::this_thread::yield();
  }
}

// Returns room for a record of the given size (a multiple of ALIGN) at the end of the queue.
u8* Reserve(u32 size)
{
  size_t offset = s_write_local % RING_SIZE;
  if (offset + size > RING_SIZE)
  {
    const u32 pad = static_cast<u32>(RING_SIZE - offset);
    WaitForSpace(s_write_local + pad);
    RecordHeader* header = reinterpret_cast<RecordHeader*>(s_ring + offset);
    header->type = RecordType::Wrap;
    header->size = pad;
    Commit(pad);
    offset = 0;
  }
  WaitForSpace(s_write_local + size);
  return s_ring + offset;
}

void OnXFWrite(u32 address, u32 count)
{
  const u32* src = reinterpret_cast<const u32*>(&xfmem);
  if (count == ~0u)
  {
    Drain();
    std::memcpy(static_cast<void*>(&s_xf_copy), &xfmem, sizeof(XFMemory));
    return;
  }
  const u32 size = static_cast<u32>(RoundUp(HEADER_SIZE + 2 * sizeof(u32) + count * sizeof(u32)));
  u8* record = Reserve(size);
  RecordHeader* header = reinterpret_cast<RecordHeader*>(record);
  header->type = RecordType::XFWrite;
  header->size = size;
  u32* body = reinterpret_cast<u32*>(record + HEADER_SIZE);
  body[0] = address;
  body[1] = count;
  std::memcpy(body + 2, src + address, count * sizeof(u32));
  Commit(size);
}

// Processes the record at the given position on the front end thread, whose floating-point
// control state is changed to that of the batch (see Rasterizer::UseHostFloatControl).
// Returns the size of the record.
u32 ProcessRecord(u64 read, bool* quit)
{
  const u8* record = s_ring + read % RING_SIZE;
  const RecordHeader& header = *reinterpret_cast<const RecordHeader*>(record);
  switch (header.type)
  {
  case RecordType::Draw:
  {
    const DrawInfo& info = *reinterpret_cast<const DrawInfo*>(record + HEADER_SIZE);
    const u8* vertices = record + HEADER_SIZE + DRAW_INFO_SIZE;
    const u16* indices = reinterpret_cast<const u16*>(vertices + RoundUp(info.vertex_bytes));
    Rasterizer::UseHostFloatControl(info.float_control);
    s_draw(info, s_xf_copy, vertices, indices);
    break;
  }
  case RecordType::XFWrite:
  {
    const u32* body = reinterpret_cast<const u32*>(record + HEADER_SIZE);
    std::memcpy(reinterpret_cast<u32*>(&s_xf_copy) + body[0], body + 2, body[1] * sizeof(u32));
    break;
  }
  case RecordType::Wrap:
    break;
  case RecordType::Quit:
    *quit = true;
    break;
  }
  return header.size;
}

// Groups: runs of queued batches that are set up at the same time, on several threads, and drawn
// in order by the front end thread (see SWFrontEnd.h). Only batches of triangles take
// part, and only up to a size: bigger ones are split up between the helper threads on their own
// (see SWVertexLoader::DrawParallel).
constexpr u32 MAX_GROUP_BATCHES = 32;
constexpr u32 MAX_GROUP_INDICES = 768;
// A run of fewer batches than this is drawn the usual way.
constexpr u32 MIN_GROUP_BATCHES = 2;

// The XF words that transforming and clipping a batch may read: everything up to the lights (a
// matrix index from a vertex reaches up to word 255 * 4 + 11), and the registers.
constexpr u32 XF_MEMORY_WORDS = 0x680;
constexpr u32 XF_NUM_REGISTERS = XFMEM_REGISTERS_END - XFMEM_REGISTERS_START;
static_assert(offsetof(XFMemory, lights) + sizeof(XFMemory::lights) ==
              XF_MEMORY_WORDS * sizeof(u32));
static_assert(offsetof(XFMemory, error) == XFMEM_REGISTERS_START * sizeof(u32));
static_assert(offsetof(XFMemory, viewport) == XFMEM_SETVIEWPORT * sizeof(u32));
static_assert(offsetof(XFMemory, numTexGen) == XFMEM_SETNUMTEXGENS * sizeof(u32));

struct GroupBatch
{
  const DrawInfo* info;
  const u8* vertices;
  const u16* indices;
  // How many of the group's XF writes come before the batch.
  u32 num_writes;
  // The XF viewport as of the batch.
  Viewport viewport;
  Rasterizer::PreparedBatch* prepared;
};

// The current group. Written by the front end thread, between groups; the threads that
// set up its batches read it.
std::vector<GroupBatch> s_group_batches;
// The bodies of the XFWrite records in the group, in order.
std::vector<const u32*> s_group_writes;
// Changes with every group, and never has the same value twice.
u64 s_group_seq = 0;
// The XF registers as of the record that is being looked at for a group.
u32 s_scan_registers[XF_NUM_REGISTERS];
// No group starts at a record before this position: the last look found none there.
u64 s_no_group_before = 0;

// While a group is set up, s_xf_copy stays as it was before the group. Each thread that sets up
// batches has an XF state of its own instead: it starts from s_xf_copy in every group, and gets
// the XF writes that come before each batch the thread sets up (which it takes in the order of
// the queue, so the writes only ever continue).
struct ThreadXFState
{
  std::unique_ptr<XFMemory> xf;
  u64 group_seq = 0;
  u32 num_writes = 0;
};
thread_local ThreadXFState t_xf_state;

inline void ApplyXFWrite(XFMemory& xf, const u32* body)
{
  std::memcpy(reinterpret_cast<u32*>(&xf) + body[0], body + 2, body[1] * sizeof(u32));
}

// The part of an XF write that is to registers.
inline void ApplyXFWriteToRegisters(u32* registers, const u32* body)
{
  const u32 first = std::max<u32>(body[0], XFMEM_REGISTERS_START);
  const u32 last = std::min<u32>(body[0] + body[1], XFMEM_REGISTERS_END);
  if (first < last)
  {
    std::memcpy(registers + (first - XFMEM_REGISTERS_START), body + 2 + (first - body[0]),
                (last - first) * sizeof(u32));
  }
}

// Whether a batch can be set up ahead of its turn (SWVertexLoader::PrepareBatch), going by the
// XF registers as of the batch.
bool CanSetUpAhead(const DrawInfo& info, const u32* registers)
{
  // More than 8 texgens or 2 color channels (which no game should ask for) read and write past
  // the end of arrays: those batches are left to the code that has always drawn them.
  return info.primitive == OpcodeDecoder::Primitive::GX_DRAW_TRIANGLES &&
         info.num_indices <= MAX_GROUP_INDICES && info.batch.bp.genMode.numtexgens <= 8 &&
         info.batch.bp.genMode.numcolchans <= 2 &&
         (registers[XFMEM_SETNUMTEXGENS - XFMEM_REGISTERS_START] & 0xf) <= 8;
}

// Sets up a batch of the current group (on any thread).
void PrepareGroupBatch(const void*, u32 index)
{
  const GroupBatch& batch = s_group_batches[index];
  Rasterizer::UseHostFloatControl(batch.info->float_control);
  // s_xf_copy doesn't change while the group is set up, so batches before the first XF write
  // of the group use it as it is.
  if (batch.num_writes == 0)
  {
    s_prepare(*batch.info, s_xf_copy, batch.vertices, batch.indices, *batch.prepared);
    return;
  }

  ThreadXFState& state = t_xf_state;
  if (!state.xf)
    state.xf = std::make_unique<XFMemory>();
  if (state.group_seq != s_group_seq)
  {
    std::memcpy(static_cast<void*>(state.xf.get()), &s_xf_copy, XF_MEMORY_WORDS * sizeof(u32));
    std::memcpy(reinterpret_cast<u32*>(state.xf.get()) + XFMEM_REGISTERS_START,
                reinterpret_cast<const u32*>(&s_xf_copy) + XFMEM_REGISTERS_START,
                XF_NUM_REGISTERS * sizeof(u32));
    state.group_seq = s_group_seq;
    state.num_writes = 0;
  }
  ASSERT(state.num_writes <= batch.num_writes);
  for (; state.num_writes < batch.num_writes; state.num_writes++)
    ApplyXFWrite(*state.xf, s_group_writes[state.num_writes]);

  s_prepare(*batch.info, *state.xf, batch.vertices, batch.indices, *batch.prepared);
}

// For the front end thread: if the records at read (records up to write are queued)
// start with a run of batches that can be set up ahead of their turn, with XF writes in between,
// processes them as a group and returns the position after it. Otherwise, returns read.
u64 ProcessGroup(u64 read, u64 write)
{
  if (read < s_no_group_before)
    return read;
  std::memcpy(s_scan_registers, reinterpret_cast<const u32*>(&s_xf_copy) + XFMEM_REGISTERS_START,
              sizeof(s_scan_registers));
  s_group_writes.clear();
  u32 num_batches = 0;
  u64 end = read;
  u64 pos = read;
  while (pos != write && num_batches < MAX_GROUP_BATCHES)
  {
    const u8* record = s_ring + pos % RING_SIZE;
    const RecordHeader& header = *reinterpret_cast<const RecordHeader*>(record);
    if (header.type == RecordType::XFWrite)
    {
      const u32* body = reinterpret_cast<const u32*>(record + HEADER_SIZE);
      s_group_writes.push_back(body);
      ApplyXFWriteToRegisters(s_scan_registers, body);
    }
    else if (header.type == RecordType::Draw)
    {
      const DrawInfo& info = *reinterpret_cast<const DrawInfo*>(record + HEADER_SIZE);
      if (!CanSetUpAhead(info, s_scan_registers))
        break;
      GroupBatch& batch = s_group_batches[num_batches++];
      batch.info = &info;
      batch.vertices = record + HEADER_SIZE + DRAW_INFO_SIZE;
      batch.indices = reinterpret_cast<const u16*>(batch.vertices + RoundUp(info.vertex_bytes));
      batch.num_writes = static_cast<u32>(s_group_writes.size());
      std::memcpy(&batch.viewport, &s_scan_registers[XFMEM_SETVIEWPORT - XFMEM_REGISTERS_START],
                  sizeof(Viewport));
      end = pos + header.size;
    }
    else if (header.type != RecordType::Wrap)
    {
      break;
    }
    pos += header.size;
  }
  // (The records after the last batch aren't part of the group.)
  if (num_batches < MIN_GROUP_BATCHES)
  {
    // Looking again from a record in between would find even less.
    s_no_group_before = pos;
    return read;
  }

  // The scissor rectangles of each batch, in the order of the queue (see
  // Rasterizer::AddGroupBatch).
  s_group_seq++;
  Rasterizer::BeginBatchGroup();
  for (u32 i = 0; i < num_batches; i++)
  {
    GroupBatch& batch = s_group_batches[i];
    Rasterizer::UseHostFloatControl(batch.info->float_control);
    batch.prepared = &Rasterizer::AddGroupBatch(batch.info->batch.bp, batch.viewport);
  }

  // Set the batches up on the helper threads, and draw them in order as they get done. This
  // thread only sets up the batch it is waiting for, if no helper has got to it: drawing is
  // what the other threads can't do. (If another thread is using the helpers, this thread sets
  // them all up.)
  const bool on_helpers = Rasterizer::StartChunks(PrepareGroupBatch, nullptr, num_batches);
  for (u32 i = 0; i < num_batches; i++)
  {
    if (on_helpers)
      Rasterizer::WaitForChunkInOrder(i);
    else
      PrepareGroupBatch(nullptr, i);
    const DrawInfo& info = *s_group_batches[i].info;
    Rasterizer::UseHostFloatControl(info.float_control);
    Rasterizer::DrawPreparedBatch(*s_group_batches[i].prepared, info.batch, info.snapshot_carry,
                                  info.num_indices);
  }
  if (on_helpers)
    Rasterizer::FinishChunks();

  // Nothing reads s_xf_copy as the state before the group any more: bring it up to the last
  // batch of the group.
  const u32 num_writes = s_group_batches[num_batches - 1].num_writes;
  for (u32 i = 0; i < num_writes; i++)
    ApplyXFWrite(s_xf_copy, s_group_writes[i]);
  return end;
}

// Processes the record at read, or the group of records that starts there. Returns the position
// after what it processed.
u64 ProcessRecords(u64 read, u64 write, bool* quit)
{
  const u64 end = ProcessGroup(read, write);
  if (end != read)
    return end;
  return read + ProcessRecord(read, quit);
}

void ThreadMain()
{
  Common::SetCurrentThreadName("SW Front End");
  Rasterizer::SyncHostFloatControl();
  u64 read = s_read.load(std::memory_order_relaxed);
  while (true)
  {
    u64 write = s_write.load(std::memory_order_acquire);
    for (int spin = 0; write == read && spin < SPIN; spin++)
    {
      Pause();
      write = s_write.load(std::memory_order_acquire);
    }
    while (write == read)
    {
      s_sleeping.store(1, std::memory_order_seq_cst);
      write = s_write.load(std::memory_order_seq_cst);
      if (write == read)
        s_write.wait(read, std::memory_order_seq_cst);
      s_sleeping.store(0, std::memory_order_seq_cst);
      write = s_write.load(std::memory_order_acquire);
    }

    bool quit = false;
    while (read != write)
    {
      read = ProcessRecords(read, write, &quit);
      s_read.store(read, std::memory_order_release);
      if (quit)
        return;
    }
  }
}
}  // namespace

void Init(DrawFunc draw, PrepareFunc prepare)
{
  s_draw = draw;
  s_prepare = prepare;
  const char* env = std::getenv("DOLPHIN_SW_FRONTEND");
  s_threaded = Rasterizer::HasChunkHelpers() && !(env && env[0] == '0');
  if (!s_threaded)
    return;

  s_ring = static_cast<u8*>(::operator new(RING_SIZE, std::align_val_t(ALIGN)));
  s_write_local = 0;
  s_write.store(0);
  s_read.store(0);
  s_sleeping.store(0);
  std::memcpy(static_cast<void*>(&s_xf_copy), &xfmem, sizeof(XFMemory));
  s_group_batches.resize(MAX_GROUP_BATCHES);
  s_no_group_before = 0;
  g_xf_write_callback = OnXFWrite;
  s_thread = std::thread(ThreadMain);
}

void Shutdown()
{
  if (!s_threaded)
    return;
  u8* record = Reserve(static_cast<u32>(HEADER_SIZE));
  RecordHeader* header = reinterpret_cast<RecordHeader*>(record);
  header->type = RecordType::Quit;
  header->size = static_cast<u32>(HEADER_SIZE);
  Commit(static_cast<u32>(HEADER_SIZE));
  s_thread.join();
  g_xf_write_callback = nullptr;
  s_threaded = false;
  ::operator delete(s_ring, std::align_val_t(ALIGN));
  s_ring = nullptr;
}

DrawInfo& BeginDraw(u32 vertex_bytes, u32 num_indices)
{
  s_pending_vertex_bytes = vertex_bytes;
  s_pending_num_indices = num_indices;
  const size_t size = HEADER_SIZE + DRAW_INFO_SIZE + RoundUp(vertex_bytes) +
                      RoundUp(size_t(num_indices) * sizeof(u16));
  if (!s_threaded || size > MAX_RECORD_SIZE)
  {
    // Draw it right here (once everything queued before it is drawn).
    Drain();
    s_pending_direct = true;
    return s_direct_info;
  }
  s_pending_direct = false;
  s_pending_size = static_cast<u32>(size);
  s_pending_record = Reserve(s_pending_size);
  return *reinterpret_cast<DrawInfo*>(s_pending_record + HEADER_SIZE);
}

void EndDraw(const u8* vertices, const u16* indices)
{
  if (s_pending_direct)
  {
    // (Everything queued has been drawn, so the copy of the XF state is up to date.)
    s_draw(s_direct_info, s_threaded ? s_xf_copy : xfmem, vertices, indices);
    return;
  }
  u8* dst = s_pending_record + HEADER_SIZE + DRAW_INFO_SIZE;
  std::memcpy(dst, vertices, s_pending_vertex_bytes);
  std::memcpy(dst + RoundUp(s_pending_vertex_bytes), indices,
              size_t(s_pending_num_indices) * sizeof(u16));
  RecordHeader* header = reinterpret_cast<RecordHeader*>(s_pending_record);
  header->type = RecordType::Draw;
  header->size = s_pending_size;
  Commit(s_pending_size);
}

void Drain()
{
  if (!s_threaded)
    return;
  // Rather than only wait for the front end thread, run the vertex chunks it has handed out.
  // Checking for work touches shared cache lines, so only do it every few spins.
  int spins = 0;
  while (s_read.load(std::memory_order_acquire) != s_write_local)
  {
    if ((spins & 31) == 0 && Rasterizer::HelpWhileWaiting())
    {
      spins = 1;
      continue;
    }
    if (++spins < SPIN)
      Pause();
    else
      std::this_thread::yield();
  }
}

bool HasPendingWork()
{
  return s_threaded && s_read.load(std::memory_order_acquire) != s_write_local;
}
}  // namespace SWFrontEnd
