// ng2 - the player's options that change the game itself: where the HUD is and how big, how the picture fits
// the screen, the camera's field of view.
//
// The game draws its 2D layer in one pass (sub_8366B0D8): 91 lists of items, in 1280x720 pixels. Which lists
// hold the HUD was found by openNG2 (BSD-3-Clause, KamiTK2); no code of it is used here.
#pragma once

#include <atomic>
#include <cstdint>

namespace ng2 {

enum class PictureFit : uint8_t { kOriginal, kWide, kStretched };

struct PlayOptions {
  PictureFit picture = PictureFit::kOriginal;
  bool hud = true;
  int hud_size = 100;  // percent, 60..140
  int fov = 100;       // percent, 80..130
  bool perf_hud = false;  // Apple's Metal overlay: frame rate and frame times
  bool skip_intro = false;
  bool operator==(const PlayOptions&) const = default;
};

// Any thread. Used from the next frame on.
void UsePlayOptions(const PlayOptions& options);
bool SkipIntro();

// Width / height the game's camera should have: 16:9, or the screen's with PictureFit::kWide.
float CameraAspect();

namespace gfx {
// The game writes the corners of a 2D piece after the draw call; this hands a waiting one on.
void FinishDraw(const uint8_t* base);
// Before a draw goes to the renderer. False: leave it out. `regs` (the block from register 0x2000 on) is
// replaced by a copy when the draw moves.
struct HudDraw {
  const uint32_t* regs = nullptr;
  uint64_t version = 0;
};
bool PlaceHud(const uint8_t* physical, uint32_t vertices, uint32_t bytes, uint32_t count, HudDraw& draw);
}  // namespace gfx
}  // namespace ng2
