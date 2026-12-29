// ng2 - game hooks: frame statistics, frame dumps and fixes for timing the console guarantees.
//
// NG2_SHOT_DIR=<dir>: when <dir>/want exists, the next frame is written to <dir>/<text in want>.ppm.
// NG2_STATS=<file>:   one line per second: seconds, frames, worst frame in ms.

#include "generated/default/ng2_funcs.h"

#include "live.h"
#include "rex_resv.h"

#include <rex/kernel/heap.h>
#include <rex/ppc/mmio.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

std::atomic<uint32_t> rex_resv::g_generations[rex_resv::kEntries];

namespace {

using Clock = std::chrono::steady_clock;

u32 Load32(const u8* p) { return (u32(p[0]) << 24) | (u32(p[1]) << 16) | (u32(p[2]) << 8) | p[3]; }

// Offset in bytes of a texel in a tiled 2D 32-bit-per-pixel surface.
u32 TiledOffset32(u32 x, u32 y, u32 pitch) {
  const u32 log_bpp = 2;
  const u32 aligned = (pitch + 31) & ~31u;
  const u32 macro = ((x >> 5) + (y >> 5) * (aligned >> 5)) << (log_bpp + 7);
  const u32 micro = ((x & 7) + ((y & 6) << 2)) << log_bpp;
  const u32 off = macro + ((micro & ~15u) << 1) + (micro & 15) + ((y & 8) << (3 + log_bpp)) + ((y & 1) << 4);
  return ((off & ~511u) << 3) + ((off & 448) << 2) + (off & 63) + ((y & 16) << 7) +
         (((((y & 8) >> 2) + (x >> 3)) & 3) << 6);
}

}  // namespace

// The finished frame a texture fetch constant describes, as RGBA.
bool Ng2ReadFrameBuffer(const u8* base, const u32 fetch[6], std::vector<u8>& rgba, u32& width,
                         u32& height) {
  const u32 pitch = ((fetch[0] >> 22) & 0x1FF) << 5, tiled = fetch[0] >> 31;
  const u32 format = fetch[1] & 0x3F, endian = (fetch[1] >> 6) & 3, addr = fetch[1] & 0xFFFFF000u;
  width = (fetch[2] & 0x1FFF) + 1, height = ((fetch[2] >> 13) & 0x1FFF) + 1;
  if (width > 4096 || height > 4096) return false;
  // The 0xE0000000 view of physical memory starts one 4 KB page in.
  const u32 physical = (addr & 0x1FFFFFFFu) + (addr >= 0xE0000000u ? 0x1000u : 0u);
  const u8* src = base + (0xA0000000u | physical);
  rgba.resize(size_t(width) * height * 4);
  for (u32 y = 0; y < height; ++y) {
    for (u32 x = 0; x < width; ++x) {
      const u32 off = tiled ? TiledOffset32(x, y, pitch) : (y * pitch + x) * 4;
      u32 v = Load32(src + off);
      if (endian == 0) v = __builtin_bswap32(v);
      u8* o = &rgba[(size_t(y) * width + x) * 4];
      if (format == 7 || format == 54) {  // 2_10_10_10
        o[0] = u8((v >> 22) & 0xFF), o[1] = u8((v >> 12) & 0xFF), o[2] = u8((v >> 2) & 0xFF);
      } else {
        o[0] = u8(v >> 16), o[1] = u8(v >> 8), o[2] = u8(v);
      }
      o[3] = 255;
    }
  }
  return true;
}

namespace {

void DumpFrame(const u8* base, u32 fetch_ea, const std::string& path) {
  u32 fetch[6], w, h;
  for (int i = 0; i < 6; ++i) fetch[i] = Load32(base + fetch_ea + 4 * i);
  std::vector<u8> rgba;
  if (!Ng2ReadFrameBuffer(base, fetch, rgba, w, h)) return;
  if (std::FILE* out = std::fopen(path.c_str(), "wb")) {
    std::fprintf(out, "P6\n%u %u\n255\n", w, h);
    for (size_t i = 0; i < rgba.size(); i += 4) std::fwrite(&rgba[i], 1, 3, out);
    std::fclose(out);
    std::fprintf(stderr, "NG2 dump %s: %ux%u\n", path.c_str(), w, h);
  }
}

}  // namespace

// NG2_SKIP_SCENES=1, for tests: every cutscene counts as watched, so A or START skips it. The place of the marks
// after IzunaRecomp (MIT).
static void MarkSceneWatched(u8* base) {
  if (REX_LOAD_U16(0x84A536EC) == 0) return;
  const u32 scene = REX_LOAD_U16(0x84C250C4), marks = REX_LOAD_U32(0x84C3B9E4);
  if (scene < 0x180 && marks >= 0x10000 && REX_LOAD_U32(0x84C23C00) == 0) REX_STORE_U8(marks + scene + 0x68, 1);
}

void Ng2OnSwap(PPCRegister& r4) {
  static const bool skip_scenes = std::getenv("NG2_SKIP_SCENES") != nullptr;
  if (skip_scenes) MarkSceneWatched(rex::ppc::GetBoundThread().base);
  static const char* shot_dir = std::getenv("NG2_SHOT_DIR");
  static std::FILE* stats = std::getenv("NG2_STATS") ? std::fopen(std::getenv("NG2_STATS"), "w") : nullptr;
  static const auto start = Clock::now();
  static auto last = start, second = start;
  static u32 frames = 0;
  static u64 total = 0;
  static double worst = 0;
  const auto now = Clock::now();
  worst = std::max(worst, std::chrono::duration<double, std::milli>(now - last).count());
  last = now, ++frames, ++total;
  if (now - second >= std::chrono::seconds(1)) {
    if (stats) {
      std::fprintf(stats, "%.1f %u %.1f\n", std::chrono::duration<double>(now - start).count(), frames, worst);
      std::fflush(stats);
    }
    second = now, frames = 0, worst = 0;
  }
  if (shot_dir && !ng2::gfx::LiveRenderer() && total % 10 == 0) {
    const std::filesystem::path want = std::filesystem::path(shot_dir) / "want";
    std::error_code ec;
    if (std::filesystem::exists(want, ec)) {
      std::string name;
      { std::ifstream(want) >> name; }
      std::filesystem::remove(want, ec);
      if (!name.empty())
        DumpFrame(rex::ppc::GetBoundThread().base, r4.u32, (std::filesystem::path(shot_dir) / (name + ".ppm")).string());
    }
  }
}

// r11 = the word of the rendezvous, one byte per hardware thread; r13+0x10C = this thread's number. Only
// the end of a round clears bytes: a worker whose own byte is gone has missed the zero, its round is over.
void Ng2AudioBarrier(PPCRegister& r11, PPCRegister& r13) {
  if (r11.u64 == 0) return;
  const u32 index = rex::ppc::GetBoundThread().base[r13.u32 + 0x10C];
  if (index < 8 && !(r11.u64 & (0xFFull << (56 - 8 * index)))) r11.u64 = 0;
}

void Ng2ChapterAward(PPCRegister& r11, PPCRegister& r8) {
  if (r11.s32 >= 2 || !r8.u32) return;
  u8* state = rex::ppc::GetBoundThread().base + r8.u32 + 88;
  state[0] = state[1] = state[2] = 0, state[3] = 2;
  r11.u64 = 2;
}

rex::kernel::GuestAddressSpace* g_ng2_space = nullptr;  // main.cpp

// r30 = an object of the effects, whose fields +8 and +0x20 are read next. In Chapter 12 it can point to memory
// that is gone: then take the way the game has for "no object". A good pointer must stay, or the chapter never ends.
void Ng2EffectObject(PPCRegister& r30) {
  if (!r30.u32 || !g_ng2_space) return;
  if (g_ng2_space->TryTranslateVirtual<const u8*>(r30.u32 + 8) &&
      g_ng2_space->TryTranslateVirtual<const u8*>(r30.u32 + 0x20))
    return;
  static std::atomic<u32> count{0};
  if (count.fetch_add(1) < 8) std::fprintf(stderr, "NG2: effect object %08X is gone\n", r30.u32);
  r30.u64 = 0;
}

// CP_RB_WPTR, the write position of the command ring. The runtime's worker idles while it holds 0xBAADF00D
// (its value before the first command), so the read position cannot move while the ring is replaced.
constexpr u32 kRingWritePointer = 0x7FC80000u + 0x01C5 * 4;

void Ng2RingParked() {
  rex::ppc::MMIOStore32(kRingWritePointer, 0xBAADF00Du);
  std::this_thread::sleep_for(std::chrono::milliseconds(5));  // a pass that already started ends
}

void Ng2RingEmpty() {
  rex::ppc::MMIOStore32(kRingWritePointer, 0);
  std::fprintf(stderr, "NG2 ring: started\n");
}

// The present interval Swap is about to use. With the Metal renderer the frame pacer keeps the rhythm.
void Ng2PresentInterval(PPCRegister& r10) {
  if (ng2::gfx::Live* live = ng2::gfx::LiveRenderer()) r10.u64 = live->PresentInterval(r10.u32);
}

// Rounds of the job threads. The kick waits until all four are done before it starts a round, so a thread
// that has seen this round's number already holds a count that belongs to another one.
static std::atomic<u32> g_job_round{0};
static std::mutex g_job_mutex;
static std::condition_variable g_job_kick;

void Ng2JobsKicked() {
  { std::lock_guard lock(g_job_mutex); g_job_round.fetch_add(1, std::memory_order_release); }
  g_job_kick.notify_all();
}

void Ng2JobThreadWoken(PPCRegister& r31) {
  static u32 seen[4];  // each slot is used by one thread
  static std::atomic<u32> returned{0};
  const rex::ppc::BoundThread thread = rex::ppc::GetBoundThread();
  PPCContext ctx = *thread.ctx;  // the wait's result is not used, no register has to change
  u8* base = thread.base;
  u32& mine = seen[REX_LOAD_U32(r31.u32) & 3];
  while (mine == g_job_round.load(std::memory_order_acquire)) {
    const u32 n = ++returned;
    if (n == 1 || n % 10000 == 0) std::fprintf(stderr, "NG2 jobs: count returned %u times\n", n);
    const u32 semaphore = REX_LOAD_U32(0x83BF1824);
    ctx.r3.u64 = semaphore, ctx.r4.u64 = 1, ctx.r5.u64 = 0;
    sub_8380DFF0(ctx, base);  // ReleaseSemaphore
    {  // stay out of the line until the next round; the time limit lets the thread be ended by the runtime
      std::unique_lock lock(g_job_mutex);
      g_job_kick.wait_for(lock, std::chrono::milliseconds(100), [&] { return mine != g_job_round.load(); });
    }
    ctx.r3.u64 = semaphore, ctx.r4.u64 = 0xFFFFFFFF, ctx.r5.u64 = 0;
    sub_83818F90(ctx, base);  // WaitForSingleObjectEx
  }
  mine = g_job_round.load(std::memory_order_acquire);
}

static void Rest() { std::this_thread::sleep_for(std::chrono::microseconds(50)); }
void Ng2RestWhileSet(PPCRegister& word) { if (word.u32) Rest(); }
void Ng2RestWhileClear(PPCRegister& word) { if (!word.u32) Rest(); }

// Loads the stage of the request at 0x84299F78 (u16 entry, u16 stage). The chapters are the stages 9 to 22; entry
// 0xFFFF is the stage's own start. NG2_STAGE=<hex>, for tests: a new game starts there instead of in Chapter 1.
REX_EXTERN(__imp__sub_82443448);
REX_HOOK_RAW(sub_82443448) {
  static const u32 wanted = [] {
    const char* e = std::getenv("NG2_STAGE");
    return e ? u32(std::strtoul(e, nullptr, 16)) : 0;
  }();
  static std::atomic<bool> used{false};
  const u32 entry = REX_LOAD_U16(0x84299F78), stage = REX_LOAD_U16(0x84299F7A);
  if (wanted && stage == 9 && entry == 0xFFFF && !used.exchange(true)) REX_STORE_U16(0x84299F7A, u16(wanted));
  std::fprintf(stderr, "NG2: stage %u entry %04X\n", u32(REX_LOAD_U16(0x84299F7A)), entry);
  __imp__sub_82443448(ctx, base);
}
