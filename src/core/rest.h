#pragma once
#include <stdint.h>

// Care button rests (need-pacing D4): after a taken meal / snack FEED (and the snack
// button) rests for 5 min, after a drink DRINK rests for 3 min. A pure timer on the
// millis() clock, owned by main (not saved: a restart clears it). millis() keeps
// running through the dark device's light sleep, so a rest is real time.
// Header-only, hardware-free: native-tested (test_rest).

constexpr uint32_t FEED_REST_MS  = 300000;   // 5 min: FEED and the snack button share it
constexpr uint32_t DRINK_REST_MS = 180000;   // 3 min

struct Rest {
  uint32_t startMs = 0, lenMs = 0;   // lenMs == 0: ready (never started, or cleared)

  void start(uint32_t now, uint32_t len) { startMs = now; lenMs = len; }

  // Wrap-safe (unsigned subtraction) as long as `now` is not before the start.
  bool ready(uint32_t now) const { return lenMs == 0 || now - startMs >= lenMs; }

  // How far the rest is, in 0..steps, rounded down; `steps` once ready.
  uint8_t progress(uint32_t now, uint8_t steps) const {
    if (ready(now)) return steps;
    return (uint8_t)((uint64_t)(now - startMs) * steps / lenMs);
  }

  // Forget a rest that is over, so a ~49.7-day-old start can never wrap back into
  // "resting". Call it once per loop pass.
  void clearIfReady(uint32_t now) { if (lenMs && ready(now)) lenMs = 0; }
};
