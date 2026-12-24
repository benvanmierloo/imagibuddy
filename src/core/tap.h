#pragma once
#include <stdint.h>

// When a touch counts (safer-choices D1, D7). Pure and hardware-free: native-tested (test_tap). The panel is
// noisy: contact drops for a moment while a finger rests, and one position can jump far away as it lifts.
// ReleaseJudge is for buttons that act on lift (ui/taps wires it to LVGL), HoldTracker for a long hold that is
// read from the raw touch state (LVGL's long press is cancelled by a contact drop).
namespace tap {

constexpr int MARGIN_PX = 8;                  // the panel's jitter: a button is this much larger while the finger is down
constexpr int GLITCH_PX = 40;                 // one sample further than this from the last believed one is skipped
constexpr uint32_t HOLD_MS = 3000;            // the long holds (the pet's name; the picker's gear has the same time)
constexpr uint32_t HOLD_GRACE_MS = 160;       // a contact drop this short does not end a hold

struct Box { int x1, y1, x2, y2; };           // inclusive screen pixels

// One press on one button: press(), move() for every sample, release(). It counts when the press began on the
// box and the last believed position is on it (both with the margin).
class ReleaseJudge {
 public:
  void press(const Box& box, int x, int y);
  void move(int x, int y);
  bool inside() const;                        // the press would count if the finger lifted now
  bool release();                             // the finger lifted: does it count? Ends the press.
  void cancel() { down_ = false; }

 private:
  Box box_ = {0, 0, -1, -1};
  int x_ = 0, y_ = 0;                         // the last believed position
  bool wild_ = false;                         // the last sample was a far one, not believed yet
  bool down_ = false;
};

// A HOLD_MS hold on an area by a touch that also began there. update() once a loop pass.
class HoldTracker {
 public:
  bool update(bool touching, bool inArea, uint32_t now);   // true once, when the hold is complete
  bool holding() const { return state_ == State::Holding; }

 private:
  enum class State : uint8_t { Idle, Holding, Spent };     // Spent: this touch can't start a hold (any more)
  State state_ = State::Idle;
  bool away_ = false;                         // not touching (Spent) / not touching the area (Holding) since awayAt_
  uint32_t awayAt_ = 0, startAt_ = 0;
};

}  // namespace tap
