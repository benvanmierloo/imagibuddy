// The sim's stand-in for src/anim/pet_view.cpp (that file owns the board's rig): only what the
// REAL src/anim/engine.cpp calls, over the sim's rig, so the sim draws the firmware's foreground
// effects (the thought bubble: books-tricks-wishes 4.4). anchors() is pet_view.cpp's derivation.
#include "anim/pet_view.h"
#include "species/registry.h"
#include "app.h"

namespace pet_view {

namespace {
int s_lookX = 0, s_lookY = 0;
uint8_t s_lookPrio = 0;
}

SpeciesAnchors anchors() {
  RigAnchors r;
  if (!app::rig().anchors(r)) return activeSpecies().anchors;
  SpeciesAnchors a;
  a.mouthX = r.mouthX;
  a.mouthY = r.mouthY;
  a.foodDropY = r.headY + 11;
  a.sleepX0 = r.headX + r.headHalfW + 12;
  a.sleepY0 = r.headY + 40;
  a.sleepX1 = a.sleepX0 + 14;
  a.sleepY1 = r.headY - 4 < 34 ? 34 : r.headY - 4;
  a.dreamCx = r.headX + r.headHalfW + 21;
  a.dreamCy = r.headY + 1 < 63 ? 63 : r.headY + 1;    // the cloud clears the top bar
  return a;
}

void lookAt(int x, int y, uint8_t prio) {
  if (prio < s_lookPrio) return;
  s_lookPrio = prio;
  s_lookX = x;
  s_lookY = y;
}

void mouthCue(Mouth) {}
void showEmotion(Emotion) {}          // the sim sets its expression itself (app::setEmotion)
void showIdleFrame(const char*) {}

// Sim only: this frame's look target (cleared after the read, as pet_view::tick does).
bool simTakeLook(int& x, int& y) {
  const bool on = s_lookPrio != 0;
  x = s_lookX; y = s_lookY;
  s_lookPrio = 0;
  return on;
}

}  // namespace pet_view

// pet_view.cpp's live head anchor over the sim's rig (engine.cpp mirrors the thought bubble about the head
// when its right side would reach the arrow tab; the sim shows no tabs but the bubble moves the same).
bool petHeadAnchor(int& x, int& y, int& halfW) {
  RigAnchors r;
  if (!app::rig().anchors(r)) return false;
  x = r.headX;
  y = r.headY;
  halfW = r.headHalfW;
  return true;
}
bool petBodyBox(int& x0, int& y0, int& x1, int& y1) {
  int32_t a, b, c, d;
  if (!app::rig().bodyBox(a, b, c, d)) return false;
  x0 = a; y0 = b; x1 = c; y1 = d;
  return true;
}
