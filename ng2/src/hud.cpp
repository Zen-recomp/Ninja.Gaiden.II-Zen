#include "generated/default/ng2_funcs.h"

#include "hud.h"

#include "../../render/metal/core/screen.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

namespace ng2 {
namespace {

constexpr float kWidth = 1280, kHeight = 720, kAspect = kWidth / kHeight;

std::atomic<uint8_t> g_picture{0};
std::atomic<int> g_hud{1}, g_size{100}, g_fov{100};
std::atomic<bool> g_skip_intro{false};
std::atomic<bool> g_playing{false};  // the HUD of a fight is on screen

constexpr uint32_t kLists = 91;
constexpr uint32_t kEmptyDraw = 0x836E1498, kTextDraw = 0x836E8D70;  // the draw methods of an unused item and of text

struct Rect {
  float x0, y0, x1, y1;
  int kind = 0;  // only pieces of one kind make a widget
  bool Near(const Rect& o) const {
    constexpr float kGap = 14;
    return kind == o.kind && x0 - kGap < o.x1 && o.x0 - kGap < x1 && y0 - kGap < o.y1 && o.y0 - kGap < y1;
  }
  bool Has(float x, float y) const { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
};

// Render thread only.
struct Pass {
  int list = -1;       // the list being drawn, -1 = outside the pass
  uint32_t item = 0;
  bool text = false;
  bool hud_on = false;  // the lists 57..59, the health bar, are in use: menus use the other numbers for themselves
  std::vector<Rect> drawn, groups;  // this frame's pieces, and those of the last one joined to widgets
  uint64_t version = 0;
  uint32_t passes = 0;
  std::vector<uint32_t> regs;
};
Pass g_pass;

uint32_t Word(uint8_t* base, uint32_t address) {
  return address ? REX_LOAD_U32(address) : 0;
}
float Float(const uint8_t* at) {
  uint32_t v;
  std::memcpy(&v, at, 4);
  return std::bit_cast<float>(__builtin_bswap32(v));
}

// NG2_HUD_LOG=1: the pieces of some frames and the cameras.
bool Logging() {
  static const bool on = std::getenv("NG2_HUD_LOG") != nullptr;
  return on;
}

// Prompts, like the one to save, and messages: never hidden, but they have the size of the rest.
bool MessageList(int list) { return list == 20 || list == 30; }
bool HudList(int list) { return (list >= 39 && list <= 41) || (list >= 57 && list <= 61); }

void JoinGroups() {
  auto& groups = g_pass.groups;
  groups = std::move(g_pass.drawn);
  g_pass.drawn.clear();
  for (bool again = true; again;) {
    again = false;
    for (size_t i = 0; i < groups.size(); ++i) {
      for (size_t j = i + 1; j < groups.size();) {
        if (!groups[i].Near(groups[j])) { ++j; continue; }
        Rect& a = groups[i];
        const Rect b = groups[j];
        a = {std::min(a.x0, b.x0), std::min(a.y0, b.y0), std::max(a.x1, b.x1), std::max(a.y1, b.y1), a.kind};
        groups.erase(groups.begin() + long(j));
        again = true;
      }
    }
  }
}

float ScreenAspect() {
  const uint64_t drawable = metal::g_screen.drawable.load(std::memory_order_relaxed);
  const float w = float(uint32_t(drawable >> 32)), h = float(uint32_t(drawable));
  return w > 0 && h > 0 ? std::clamp(w / h, 1.25f, 3.6f) : kAspect;
}

// One axis: the new place is scale * old + offset.
struct Axis {
  float scale = 1, offset = 0;
};
// `room`: the screen's length in the game's pixels. side -1, 0, 1: near its beginning, middle, end.
// `margin`: how far the game keeps its HUD from that end.
Axis Place(int side, float length, float room, float size, float margin) {
  float from, to;  // the point that stays where it is, before and after
  if (side < 0) from = to = margin;
  else if (side > 0) from = length - margin, to = room - margin;
  else from = length / 2, to = room / 2;
  const float squeeze = length / room;
  return {size * squeeze, (to - size * from) * squeeze};
}

}  // namespace

void UsePlayOptions(const PlayOptions& o) {
  g_picture.store(uint8_t(o.picture), std::memory_order_relaxed);
  g_hud.store(o.hud, std::memory_order_relaxed);
  g_size.store(o.hud_size, std::memory_order_relaxed);
  g_fov.store(o.fov, std::memory_order_relaxed);
  g_skip_intro.store(o.skip_intro, std::memory_order_relaxed);
  metal::g_screen.fill.store(o.picture != PictureFit::kOriginal, std::memory_order_relaxed);
}
bool SkipIntro() { return g_skip_intro.load(std::memory_order_relaxed); }

float CameraAspect() {
  return PictureFit(g_picture.load(std::memory_order_relaxed)) == PictureFit::kWide ? ScreenAspect() : kAspect;
}

bool gfx::PlaceHud(const uint8_t* physical, uint32_t vertices, uint32_t bytes, uint32_t count, HudDraw& draw) {
  Pass& p = g_pass;
  if (p.list < 0) return true;
  const bool log = Logging();
  if (!log && (!p.hud_on || !(HudList(p.list) || MessageList(p.list)))) return true;
  const uint32_t stride = count ? bytes / count : 0;
  if (stride < 12 || stride > 64 || count > 4096) return true;
  Rect r{1e9f, 1e9f, -1e9f, -1e9f};
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* v = physical + vertices + i * stride;
    const float x = Float(v), y = Float(v + 4);
    r = {std::min(r.x0, x), std::min(r.y0, y), std::max(r.x1, x), std::max(r.y1, y)};
  }
  if (p.text && stride == 16) {  // letters start at 0, the item knows the place
    uint8_t* base = rex::ppc::GetBoundThread().base;
    const float x = std::bit_cast<float>(Word(base, p.item + 128)), y = std::bit_cast<float>(Word(base, p.item + 132));
    r = {r.x0 + x, r.y0 + y, r.x1 + x, r.y1 + y};
  }
  if (log) {
    if (p.passes % 120 == 0)
      std::fprintf(stderr, "NG2 hud: %u list %d%s stride %u x %.0f..%.0f y %.0f..%.0f playing %d\n", p.passes, p.list,
                   p.text ? " text" : "", stride, r.x0, r.x1, r.y0, r.y1, p.hud_on);
  }
  if (!p.hud_on || !(HudList(p.list) || MessageList(p.list))) return true;
  if (!(r.x1 > r.x0) || (r.x1 - r.x0 > 1240 && r.y1 - r.y0 > 680)) return true;  // covers the screen: no HUD
  if (HudList(p.list) && !g_hud.load(std::memory_order_relaxed)) return false;
  r.kind = p.list >= 57 ? 57 : p.list >= 39 ? 39 : p.list;
  p.drawn.push_back(r);

  const float size = float(g_size.load(std::memory_order_relaxed)) / 100;
  const float aspect = CameraAspect();
  if (size == 1 && aspect == kAspect) return true;

  // All pieces of a widget must move alike: take the place of the whole one, as it was in the last frame.
  Rect whole = r;
  const float cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2;
  for (const Rect& g : p.groups)
    if (g.kind == r.kind && g.Has(cx, cy)) { whole = g; break; }
  const float mx = (whole.x0 + whole.x1) / 2, my = (whole.y0 + whole.y1) / 2;
  const int side_x = mx < 0.38f * kWidth ? -1 : mx > 0.62f * kWidth ? 1 : 0;
  const int side_y = my < 0.33f * kHeight ? -1 : my > 0.67f * kHeight ? 1 : 0;
  const float room_x = std::max(kWidth, kHeight * aspect), room_y = std::max(kHeight, kWidth / aspect);
  Axis x = Place(side_x, kWidth, room_x, size, 64);
  Axis y = Place(side_y, kHeight, room_y, size, side_y < 0 ? 16 : 38);

  // What was on the screen stays on it.
  const auto keep = [](Axis& a, float from, float to, float length) {
    if (from < 0 || to > length || a.scale * (to - from) > length) return;
    a.offset += std::max(0.f, -(a.scale * from + a.offset));
    a.offset -= std::max(0.f, a.scale * to + a.offset - length);
  };
  keep(x, whole.x0, whole.x1, kWidth), keep(y, whole.y0, whole.y1, kHeight);

  p.regs.assign(draw.regs, draw.regs + 0x1000);
  const auto change = [&](uint32_t reg, float scale, float offset) {
    uint32_t& v = p.regs[reg - 0x2000];
    v = std::bit_cast<uint32_t>(std::bit_cast<float>(v) * scale + offset);
  };
  change(0x210F, x.scale, 0), change(0x2110, x.scale, x.offset);  // PA_CL_VPORT_XSCALE, XOFFSET
  change(0x2111, y.scale, 0), change(0x2112, y.scale, y.offset);
  // PA_SC_WINDOW_SCISSOR_TL, BR: some bars are cut to their length with it.
  uint32_t &tl = p.regs[0x81], &br = p.regs[0x82];
  const uint32_t left = tl & 0x7FFF, top = tl >> 16 & 0x7FFF, right = br & 0x7FFF, bottom = br >> 16 & 0x7FFF;
  if (left || top || right < uint32_t(kWidth) || bottom < uint32_t(kHeight)) {
    const auto map = [](const Axis& a, uint32_t v, float limit) {
      return uint32_t(std::lround(std::clamp(a.scale * float(v) + a.offset, 0.f, limit)));
    };
    tl = (tl & 0x80008000) | map(x, left, kWidth) | map(y, top, kHeight) << 16;
    br = (br & 0x80008000) | map(x, right, kWidth) | map(y, bottom, kHeight) << 16;
  }
  draw.regs = p.regs.data();
  draw.version = 0x8000000000000000ull | ++p.version;
  return true;
}

}  // namespace ng2

// The loop over the lists: r28 counts down from 91, r29 is the list's head, r30 the item about to be drawn.
void Ng2HudItem(PPCRegister& r28, PPCRegister& r29, PPCRegister& r30) {
  using namespace ng2;
  uint8_t* base = rex::ppc::GetBoundThread().base;
  gfx::FinishDraw(base);
  Pass& p = g_pass;
  const int list = int(kLists - r28.u32);
  if (p.list < 0) {
    JoinGroups();
    p.hud_on = false, ++p.passes;
    const uint32_t heads = r29.u32 - uint32_t(list) * 4;
    for (uint32_t l = 57; l <= 59 && !p.hud_on; ++l)
      for (uint32_t item = Word(base, heads + l * 4), n = 0; item && n < 256; item = Word(base, item + 4), ++n)
        if (Word(base, Word(base, item) + 4) != kEmptyDraw) { p.hud_on = true; break; }
    g_playing.store(p.hud_on, std::memory_order_relaxed);
  }
  p.list = list, p.item = r30.u32;
  p.text = Word(base, Word(base, p.item) + 4) == kTextDraw;
}

void Ng2HudDone() {
  ng2::gfx::FinishDraw(rex::ppc::GetBoundThread().base);
  ng2::g_pass.list = -1;
}

// Before the camera's projection is made: field of view (up and down, radians) and width / height.
void Ng2Projection(PPCRegister& fov, PPCRegister& aspect) {
  using namespace ng2;
  if (Logging()) {
    static std::atomic<uint32_t> calls{0};
    if (calls.fetch_add(1) % 601 < 4)
      std::fprintf(stderr, "NG2 camera: fov %.4f aspect %.4f -> %.4f playing %d\n", fov.f64, aspect.f64,
                   CameraAspect(), int(g_playing.load(std::memory_order_relaxed)));
  }
  if (std::fabs(aspect.f64 - 16.0 / 9) > 0.01 || !(fov.f64 > 0.01) || fov.f64 > 3) return;
  double tangent = std::tan(fov.f64 / 2);
  if (g_playing.load(std::memory_order_relaxed)) tangent *= g_fov.load(std::memory_order_relaxed) / 100.0;
  const double wanted = CameraAspect();
  if (wanted < aspect.f64) tangent *= aspect.f64 / wanted;  // a taller screen shows more above and below
  fov.f64 = double(float(2 * std::atan(std::min(tangent, 3.0))));
  aspect.f64 = double(float(wanted));
}

// Plays film number r3 until it ends. The first one at the start is the game's opening video: leave it out the
// way the game itself does when the file is missing (no player, "film over", result 0).
REX_EXTERN(__imp__sub_8363D8F0);
REX_HOOK_RAW(sub_8363D8F0) {
  static bool first = true;
  std::fprintf(stderr, "NG2: film %u\n", ctx.r3.u32);
  if (ctx.r3.u32 == 0 && std::exchange(first, false) && ng2::SkipIntro()) {
    REX_STORE_U32(0x84C3B800, 0);
    REX_STORE_U32(0x84C3B80C, 1);
    REX_STORE_U32(0x84A53948, 1);
    ctx.r3.u64 = 0;
    std::fprintf(stderr, "NG2: opening video left out\n");
    return;
  }
  __imp__sub_8363D8F0(ctx, base);
}
