// When there is time for a made picture between two frames of the game.
#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>

namespace ng2::metal {

// Decides per frame whether there is time for the extra picture. The game always comes first: as soon as it
// is behind its own clock, the extra pictures stop, longer each time, until it has kept up for a while.
class FrameGenGate {
 public:
  // `behind`: how late the game's frame began, `frame`: how long it should last, in seconds.
  bool Allow(double behind, double frame) {
    // One late frame is nothing: the frames in work make up for it. Late again and again, or by a whole frame, is.
    late_ = behind > frame * kLate ? late_ + 1 : 0;
    if (late_ >= kInARow || behind > frame) {
      if (pause_ == 0) {
        // Again soon after the last time: this Mac has no time for the extra pictures. Any other hitch is just that.
        if (good_ < kGood) {
          too_much_ = late_ >= kInARow || wait_ > kShortest;
          wait_ = std::min(wait_ * 4, kLongest);
        }
        pause_ = wait_;
      }
      good_ = 0;
      return false;
    }
    if (pause_ > 0) {
      --pause_;
      return false;
    }
    if (good_ < kGood && ++good_ == kGood) wait_ = kShortest;
    return true;
  }

  // A long pause: the game runs meanwhile as if there were no extra pictures. Rest() counts its frames.
  bool Resting() const { return pause_ > kShortest; }
  void Rest() { --pause_; }

  // True once after each time the extra pictures were too much.
  bool TooMuch() { return std::exchange(too_much_, false); }

 private:
  static constexpr double kLate = 0.3;
  static constexpr uint32_t kShortest = 8, kLongest = 7200, kGood = 300, kInARow = 4;  // frames of the game
  uint32_t pause_ = 0, wait_ = kShortest, good_ = 0, late_ = 0;
  bool too_much_ = false;
};

}  // namespace ng2::metal
