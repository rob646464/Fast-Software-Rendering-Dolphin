// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/SWFrontEnd.h"

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <new>
#include <thread>

#if defined(_M_X86_64)
#include <immintrin.h>
#endif

#include "Common/Assert.h"
#include "Common/Thread.h"

#include "VideoBackends/Software/Rasterizer.h"
#include "VideoBackends/Software/SWGpuState.h"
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

void ThreadMain()
{
  Common::SetCurrentThreadName("SW Front End");
  u64 read = s_read.load(std::memory_order_relaxed);
  u64 float_control = ~u64(0);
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

    while (read != write)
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
        if (info.float_control != float_control)
        {
          Rasterizer::SetHostFloatControl(info.float_control);
          float_control = info.float_control;
        }
        s_draw(info, vertices, indices);
        break;
      }
      case RecordType::XFWrite:
      {
        const u32* body = reinterpret_cast<const u32*>(record + HEADER_SIZE);
        std::memcpy(reinterpret_cast<u32*>(&s_xf_copy) + body[0], body + 2,
                    body[1] * sizeof(u32));
        break;
      }
      case RecordType::Wrap:
        break;
      case RecordType::Quit:
        s_read.store(read + header.size, std::memory_order_release);
        return;
      }
      read += header.size;
      s_read.store(read, std::memory_order_release);
    }
  }
}
}  // namespace

void Init(DrawFunc draw)
{
  s_draw = draw;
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
  SWGpuState::g_xf = &s_xf_copy;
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
  SWGpuState::g_xf = &xfmem;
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
    s_draw(s_direct_info, vertices, indices);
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
