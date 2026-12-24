#include "core/tap.h"

namespace tap {

namespace {
bool near(int ax, int ay, int bx, int by) {
  const int dx = ax - bx, dy = ay - by;
  return dx * dx + dy * dy <= GLITCH_PX * GLITCH_PX;
}
}  // namespace

void ReleaseJudge::press(const Box& box, int x, int y) {
  box_ = box;
  x_ = x;
  y_ = y;
  wild_ = false;
  down_ = true;
  down_ = inside();   // a finger that came down elsewhere never presses this button
}

// One sample far away is skipped, on lift or halfway; a second one in a row means the finger really moved. (Not "the
// second one near the first": while a game draws, a quick swipe is a few samples that are all far apart.)
void ReleaseJudge::move(int x, int y) {
  wild_ = !wild_ && !near(x, y, x_, y_);
  if (wild_) return;
  x_ = x;
  y_ = y;
}

bool ReleaseJudge::inside() const {
  return down_ && x_ >= box_.x1 - MARGIN_PX && x_ <= box_.x2 + MARGIN_PX && y_ >= box_.y1 - MARGIN_PX &&
         y_ <= box_.y2 + MARGIN_PX;
}

bool ReleaseJudge::release() {
  const bool counts = inside();
  down_ = false;
  return counts;
}

bool HoldTracker::update(bool touching, bool inArea, uint32_t now) {
  const bool on = state_ == State::Holding ? touching && inArea : touching;
  bool gone = false;                          // off for longer than a contact drop
  if (state_ != State::Idle) {
    if (!on && !away_) { away_ = true; awayAt_ = now; }
    gone = away_ && now - awayAt_ > HOLD_GRACE_MS;
    if (on) away_ = false;
  }
  if (gone) {                                 // slid off (that touch is spent), or lifted
    state_ = state_ == State::Holding && touching && !inArea ? State::Spent : State::Idle;
    away_ = false;
  }
  if (state_ == State::Idle) {
    if (!touching) return false;
    state_ = inArea ? State::Holding : State::Spent;
    startAt_ = now;
    return false;
  }
  if (state_ == State::Holding && on && now - startAt_ >= HOLD_MS) {
    state_ = State::Spent;                    // once per touch
    return true;
  }
  return false;
}

}  // namespace tap
