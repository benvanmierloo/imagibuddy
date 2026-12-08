#include "battery.h"

namespace battery {

const char* levelName(Level l) {
  switch (l) {
    case Level::Unknown: return "Unknown";
    case Level::Ok:      return "Ok";
    case Level::Low:     return "Low";
    case Level::VeryLow: return "VeryLow";
    case Level::Empty:   return "Empty";
  }
  return "?";
}

int percentFromMv(int mv) {
  if (mv >= CURVE[0].mv) return CURVE[0].percent;
  if (mv <= CURVE[CURVE_POINTS - 1].mv) return CURVE[CURVE_POINTS - 1].percent;
  for (int i = 1; i < CURVE_POINTS; i++) {
    if (mv < CURVE[i].mv) continue;
    const CurvePoint& hi = CURVE[i - 1];
    const CurvePoint& lo = CURVE[i];
    const int num = (mv - lo.mv) * (hi.percent - lo.percent);
    const int den = hi.mv - lo.mv;
    return lo.percent + (2 * num + den) / (2 * den);   // round to nearest, all terms >= 0
  }
  return 0;   // not reached: the end clamps above cover every mv
}

int iconSteps(int percent) {
  if (percent >= 75) return 4;
  if (percent >= 50) return 3;
  if (percent >= 25) return 2;
  return percent > 0 ? 1 : 0;
}

Tone iconTone(Level level, int percent) {
  switch (level) {
    case Level::Unknown: return Tone::None;
    case Level::Low:
    case Level::VeryLow:
    case Level::Empty:   return Tone::Red;
    default:             return percent > ICON_GREEN_ABOVE ? Tone::Green : Tone::Orange;
  }
}

const char* toneName(Tone t) {
  switch (t) {
    case Tone::None:   return "none";
    case Tone::Green:  return "green";
    case Tone::Orange: return "orange";
    case Tone::Red:    return "red";
  }
  return "?";
}

namespace {

bool plausible(int mv, int spreadMv) {
  return mv >= PLAUSIBLE_MIN_MV && mv <= PLAUSIBLE_MAX_MV && spreadMv <= MAX_SPREAD_MV;
}

// Does this one reading enter / leave a level (the thresholds in battery.h)?
bool enters(Level l, int mv) {
  switch (l) {
    case Level::Low:     return percentFromMv(mv) < LOW_PERCENT;
    case Level::VeryLow: return percentFromMv(mv) < VERY_LOW_PERCENT;
    case Level::Empty:   return mv <= EMPTY_MV;
    default:             return false;
  }
}

bool leaves(Level l, int mv) {
  switch (l) {
    case Level::Low:     return percentFromMv(mv) >= LOW_PERCENT + EXIT_MARGIN_PERCENT;
    case Level::VeryLow: return percentFromMv(mv) >= VERY_LOW_PERCENT + EXIT_MARGIN_PERCENT;
    case Level::Empty:   return mv >= EMPTY_EXIT_MV;
    default:             return false;
  }
}

// The level a single reading gives by the enter thresholds (used when leaving Unknown).
Level levelFor(int mv) {
  if (enters(Level::Empty, mv))   return Level::Empty;
  if (enters(Level::VeryLow, mv)) return Level::VeryLow;
  if (enters(Level::Low, mv))     return Level::Low;
  return Level::Ok;
}

Level oneStepUp(Level l) {
  switch (l) {
    case Level::Empty:   return Level::VeryLow;
    case Level::VeryLow: return Level::Low;
    default:             return Level::Ok;   // Low -> Ok
  }
}

}  // namespace

bool Monitor::allEnter(Level l) const {
  for (int i = 0; i < RUN_READINGS; i++)
    if (!enters(l, run_[i])) return false;
  return true;
}

bool Monitor::allExit(Level l) const {
  for (int i = 0; i < RUN_READINGS; i++)
    if (!leaves(l, run_[i])) return false;
  return true;
}

int Monitor::percent() const {
  return level_ == Level::Unknown ? -1 : percentFromMv(mv_);
}

void Monitor::feed(int mv, int spreadMv, uint32_t /*nowMs*/) {
  if (!plausible(mv, spreadMv)) {
    n_ = 0;                                   // an implausible reading breaks any run
    if (bad_ < RUN_READINGS) bad_++;
    if (bad_ >= RUN_READINGS && level_ != Level::Unknown) {
      level_ = Level::Unknown;
      mv_ = 0;
    }
    return;
  }

  bad_ = 0;
  mv_ = mv;
  if (n_ < RUN_READINGS) {
    run_[n_++] = mv;
  } else {                                    // slide the window: the last N readings
    for (int i = 1; i < RUN_READINGS; i++) run_[i - 1] = run_[i];
    run_[RUN_READINGS - 1] = mv;
  }
  if (n_ < RUN_READINGS) return;              // no full run yet

  if (level_ == Level::Unknown) {
    settle(levelFor(mv));                     // straight to the latest reading's level
    return;
  }

  // Down: Empty first (a deep drop skips the steps), else one step per run.
  if (level_ != Level::Empty && allEnter(Level::Empty)) { settle(Level::Empty); return; }
  if (level_ == Level::Ok  && allEnter(Level::Low))     { settle(Level::Low);     return; }
  if (level_ == Level::Low && allEnter(Level::VeryLow)) { settle(Level::VeryLow); return; }

  // Up: rise one step at a time while the WHOLE run still clears the next exit margin.
  Level l = level_;
  while (l != Level::Ok && allExit(l)) l = oneStepUp(l);
  if (l != level_) settle(l);
}

}  // namespace battery
