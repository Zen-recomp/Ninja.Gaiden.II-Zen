// The picture between two frames of the game, made by MetalFX (macOS 26), for displays that are faster
// than the game. The game moves by one step a frame, so only the number of pictures can go up, never the
// number of its frames. Encode thread only.
#pragma once

#import <Metal/Metal.h>

#include <atomic>
#include <cstdint>
#include <memory>

#include "core/frame_gen_gate.h"

namespace ng2::metal {

class FrameGenerator {
 public:
  static bool Supported(id<MTLDevice> device);

  // Where the frame's finished picture goes (BGRA8, a render target), or nil: not possible here. It has at most the
  // size of the frame, and fewer lines while the Mac has no time for more: the cost grows with the pixels.
  id<MTLTexture> Target(id<MTLDevice> device, uint32_t width, uint32_t height);
  // After Target() was drawn in `cb`: the picture between the frame before and this one. Nil when there was no frame
  // before, or `make` is false; the picture is remembered for the next frame either way.
  id<MTLTexture> Between(id<MTLCommandBuffer> cb, bool make, double seconds);
  // The extra pictures took too long: smaller ones from now on.
  void Smaller();
  // The next frame does not follow the last one.
  void Forget() { have_previous_ = false; }
  void Release() { if (frame_height_) *this = {}; }

 private:
  bool Build(id<MTLDevice> device, uint32_t width, uint32_t height);

  id effect_ = nil;  // id<MTLFXFrameInterpolator>, which older SDKs do not know
  id<MTLTexture> picture_[2] = {nil, nil}, out_[2] = {nil, nil}, depth_ = nil, motion_ = nil;
  uint32_t frame_width_ = 0, frame_height_ = 0;  // of the game's frame
  uint32_t lines_ = 0, most_lines_ = 0;          // of the pictures here; more than most_lines_ was too much a while ago
  uint32_t width_ = 0, height_ = 0, now_ = 0, turn_ = 0, in_a_row_ = 0;
  bool have_previous_ = false, cleared_ = false, reset_ = true;
  std::shared_ptr<std::atomic<float>> cost_ms_;  // GPU time of a picture, smoothed; written when it is done
};

}  // namespace ng2::metal
