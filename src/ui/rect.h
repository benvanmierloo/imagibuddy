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
inline Rect scaledAbout(const Rect& r, int ax, int ay, float sx, float sy) {
  const int x = ax - (int)((ax - r.x) * sx + 0.5f), y = ay - (int)((ay - r.y) * sy + 0.5f);
  return Rect{(int16_t)x, (int16_t)y, (int16_t)(r.w * sx + 0.5f), (int16_t)(r.h * sy + 0.5f)};
}
inline Rect scaledAbout(const Rect& r, int ax, int ay, float s) { return scaledAbout(r, ax, ay, s, s); }

// The pet as drawn (main.cpp stagePetBox, the simulator's copy): the sprite box scaled about the feet
// by the life stage's body scale, and sideways by the body width (weight, visible-weight D5).
inline Rect stageBoxAbout(const Rect& sprite, int feetX, int feetY, float body, float width) {
  return scaledAbout(sprite, feetX, feetY, body * width, body);
}
