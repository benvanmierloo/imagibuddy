#pragma once
#include <stdint.h>

// Simple axis-aligned rect with a hit-test (shared by ui.h and ui/actionbar.h;
// no LVGL dependency so the pure helpers and the simulator can use it).
struct Rect {
  int16_t x, y, w, h;
  bool contains(int px, int py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

// `r` scaled by `s` about the point (ax, ay): the pet's drawn box at a life stage (the rig grows the
// pet about its feet, so the sprite box shrinks toward them).
inline Rect scaledAbout(const Rect& r, int ax, int ay, float s) {
  const int x = ax - (int)((ax - r.x) * s + 0.5f), y = ay - (int)((ay - r.y) * s + 0.5f);
  return Rect{(int16_t)x, (int16_t)y, (int16_t)(r.w * s + 0.5f), (int16_t)(r.h * s + 0.5f)};
}
