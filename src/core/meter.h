#pragma once
#include <stdint.h>

// Care bar meters (need-pacing D6): a 0-100 care value as a fill length in px and
// a colour level. Replaces the old heart count, which rounded up and hid the first
// ~2 h of decay. Pure + header-only: native-tested (test_meter).

constexpr int METER_MIN_STUB = 3;    // px: any care above 0 still shows a small stub
constexpr int METER_MID_BELOW = 60;  // Ok from here up; Mid from the low threshold up to here

enum class MeterLevel : uint8_t { Low, Mid, Ok };

// Fill length for `v` on a track `width` px long: 0 for v <= 0 (only the track shows),
// otherwise round(v * width / 100) but never less than the stub; v above 100 clamps
// to the full width. The stub itself never exceeds the track.
inline int meterFillPx(int v, int width) {
  if (v <= 0 || width <= 0) return 0;
  if (v > 100) v = 100;
  int px = (v * width + 50) / 100;
  const int stub = METER_MIN_STUB < width ? METER_MIN_STUB : width;
  if (px < stub) px = stub;
  return px > width ? width : px;
}

// Colour level: Low below `lowThreshold` (the pet's LOW_THRESHOLD, 30), Mid below
// METER_MID_BELOW (60), else Ok. Negative input is Low.
inline MeterLevel meterLevel(int v, int lowThreshold) {
  if (v < lowThreshold) return MeterLevel::Low;
  if (v < METER_MID_BELOW) return MeterLevel::Mid;
  return MeterLevel::Ok;
}
