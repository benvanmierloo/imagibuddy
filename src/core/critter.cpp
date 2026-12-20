#include "critter.h"
#include <math.h>

// See critter.h. Every pose is whole pixels on a 100 ms step; a step moves at most a few pixels, far less than
// the icon, so the old and the new box overlap and LVGL joins them into one area (architecture §6, rule 11).
namespace critter {
namespace {

using today::Scene;

constexpr int SCR_W = 320;
constexpr int GROUND_X0 = 2, GROUND_X1 = 62;                 // x 2..62: left of the trunk (x 65) and the ball (x 63)
constexpr int AIR_X0 = PET_X1 + 2, AIR_X1 = SCR_W - 2;        // x 236..318
constexpr int AIR_Y0 = 40, AIR_Y1 = TAB_Y0 - 1;               // y 40..85
constexpr float PI = 3.14159265f;

int groundBottom(int hz) { const int b = hz + 16; return b < BAR_Y0 - 1 ? b : BAR_Y0 - 1; }   // above the left flowers (y 182+)

// How far above its resting row a ground critter's hops and leaps reach (its bounds' extra rows).
int lift(Scene k) {
  switch (k) {
    case Scene::Ladybug:  return 4;
    case Scene::Snail:    return 3;
    case Scene::Bird:     return 6;
    case Scene::Hedgehog: return 6;
    case Scene::Frog:     return 14;
    default:              return 0;
  }
}

uint32_t q(uint32_t t) { return t / STEP_MS * STEP_MS; }
int iround(float v) { return (int)(v < 0 ? v - 0.5f : v + 0.5f); }

// A to-and-fro along `span` px for `d` px travelled: the offset from the start, and whether it heads right.
int pingPong(uint32_t d, int span, bool& right) {
  if (span <= 0) { right = true; return 0; }
  const uint32_t p = d % (uint32_t)(2 * span);
  right = p > 0 && p <= (uint32_t)span;           // it turns as it arrives at an end
  return p <= (uint32_t)span ? (int)p : 2 * span - (int)p;
}

// Travelled time of a walk that moves `moveMs`, then stands `stopMs`, over and over.
uint32_t walked(uint32_t t, uint32_t moveMs, uint32_t stopMs) {
  const uint32_t cyc = moveMs + stopMs, in = t % cyc;
  return t / cyc * moveMs + (in < moveMs ? in : moveMs);
}

// How far a ground critter has gone along its lane by `t` (before the to-and-fro): the ladybug crawls 3 s
// and stops 1 s at 5 px/s, the snail crawls on at 2 px/s, the hedgehog trots 1.6 s at 14 px/s and stops 2 s,
// the bird hops 8 px (0.3 s) every 1.4 s, the frog leaps 18 px (0.5 s) every 3 s.
uint32_t travelled(Scene k, uint32_t t) {
  switch (k) {
    case Scene::Ladybug:  return walked(t, 3000, 1000) * 5 / 1000;
    case Scene::Snail:    return t * 2 / 1000;
    case Scene::Hedgehog: return walked(t, 1600, 2000) * 14 / 1000;
    case Scene::Bird:     { const uint32_t in = t % 1400; return t / 1400 * 8 + (in < 300 ? in * 8 / 300 : 8u); }
    case Scene::Frog:     { const uint32_t in = t % 3000; return t / 3000 * 18 + (in < 500 ? in * 18 / 500 : 18u); }
    default:              return 0;
  }
}

void clampTo(Pose& p, Scene k, int hz) {
  int x0, y0, x1, y1;
  bounds(k, hz, x0, y0, x1, y1);
  const Size s = sizeOf(k);
  const int xm = x1 - s.w + 1, ym = y1 - s.h + 1;
  if (p.x < x0) p.x = (int16_t)x0;
  if (p.x > xm) p.x = (int16_t)xm;
  if (p.y < y0) p.y = (int16_t)y0;
  if (p.y > ym) p.y = (int16_t)ym;
}

}  // namespace

Size sizeOf(Scene k) {
  switch (k) {
    case Scene::Butterfly: return {32, 26};
    case Scene::Ladybug:   return {28, 20};
    case Scene::Snail:     return {32, 24};
    case Scene::Bird:      return {26, 26};
    case Scene::Hedgehog:  return {32, 24};
    case Scene::Frog:      return {30, 26};
    default:               return {0, 0};
  }
}

void bounds(Scene k, int hz, int& x0, int& y0, int& x1, int& y1) {
  if (k == Scene::Butterfly) { x0 = AIR_X0; y0 = AIR_Y0; x1 = AIR_X1; y1 = AIR_Y1; return; }
  const Size s = sizeOf(k);
  x0 = GROUND_X0;
  x1 = GROUND_X1;
  y1 = groundBottom(hz);
  y0 = y1 - s.h + 1 - lift(k);
}

Pose wander(Scene k, uint32_t t, int hz) {
  t = q(t);
  const Size s = sizeOf(k);
  int x0, y0, x1, y1;
  bounds(k, hz, x0, y0, x1, y1);
  const int span = (x1 - x0 + 1) - s.w;
  const int rest = y1 - s.h + 1;                 // the ground row (a ground critter's box top at rest)
  Pose p{(int16_t)x0, (int16_t)rest, 0};
  bool right = true;
  switch (k) {
    case Scene::Butterfly: {                     // flutters to and fro on a sine wave, flapping
      p.x = (int16_t)(x0 + pingPong(t * 9 / 1000, span, right));
      p.y = (int16_t)(48 + iround(6.0f * sinf((float)t / 700.0f)));
      p.frame = (uint8_t)((t / 200) & 1);
      return p;
    }
    case Scene::Ladybug: case Scene::Snail: case Scene::Hedgehog: case Scene::Bird: case Scene::Frog: {
      bool rightBefore;
      const int off = pingPong(travelled(k, t), span, right);
      const int before = t >= STEP_MS ? pingPong(travelled(k, t - STEP_MS), span, rightBefore) : off;
      p.x = (int16_t)(x0 + off);
      if (k == Scene::Bird) {
        const uint32_t in = t % 1400;
        p.y = (int16_t)(rest - (in < 300 ? iround(5.0f * sinf(PI * (float)in / 300.0f)) : 0));
      } else if (k == Scene::Frog) {
        const uint32_t in = t % 3000;
        p.y = (int16_t)(rest - (in < 500 ? iround(10.0f * sinf(PI * (float)in / 500.0f)) : 0));
      }
      if (off != before) right = off > before;   // the way this step went (a turn-round step included)
      break;
    }
    default:
      return p;
  }
  if (k == Scene::Frog) right = false;            // seen from the front: one frame
  p.frame = right ? 1 : 0;                        // the art faces left; frame 1 is its mirror
  clampTo(p, k, hz);
  return p;
}

Pose move(Scene k, uint32_t dt, Pose from, int hz) {
  dt = q(dt);
  if (dt >= MOVE_MS) dt = MOVE_MS;
  const float u = (float)dt / (float)MOVE_MS;
  Pose p = from;
  const bool late = u >= 0.5f;                    // the second half: it turns to the pet (on its right)
  switch (k) {
    case Scene::Butterfly:                        // a little figure of eight, flapping fast
      p.x = (int16_t)(from.x + iround(8.0f * sinf(2 * PI * u)));
      p.y = (int16_t)(from.y + iround(4.0f * sinf(4 * PI * u)));
      p.frame = dt >= MOVE_MS ? from.frame : (uint8_t)((dt / 100) & 1);
      break;
    case Scene::Ladybug:                          // two little hops
      p.y = (int16_t)(from.y - iround(4.0f * fabsf(sinf(2 * PI * u))));
      if (late) p.frame = 1;
      break;
    case Scene::Snail:                            // a slow peek up
      p.y = (int16_t)(from.y - iround(3.0f * sinf(PI * u)));
      if (late) p.frame = 1;
      break;
    case Scene::Bird:                             // two hops on the spot, turning round between them
      p.y = (int16_t)(from.y - iround(6.0f * fabsf(sinf(2 * PI * u))));
      if (late) p.frame = 1;
      break;
    case Scene::Hedgehog:                         // one bounce
      p.y = (int16_t)(from.y - iround(6.0f * sinf(PI * u)));
      if (late) p.frame = 1;
      break;
    case Scene::Frog:                             // a big leap straight up
      p.y = (int16_t)(from.y - iround(14.0f * sinf(PI * u)));
      break;
    default:
      break;
  }
  clampTo(p, k, hz);
  return p;
}

Pose leave(Scene k, uint32_t dt, Pose from, bool& gone) {
  dt = q(dt);
  const Size s = sizeOf(k);
  Pose p = from;
  if (k == Scene::Butterfly) {                    // flutters off to the right
    p.x = (int16_t)(from.x + (int)(dt * 50 / 1000));
    p.y = (int16_t)(from.y + iround(5.0f * sinf((float)dt / 150.0f)));
    p.frame = (uint8_t)((dt / 100) & 1);
    gone = p.x >= SCR_W;
    return p;
  }
  p.frame = 0;                                    // the ground ones turn left and go
  switch (k) {
    case Scene::Bird:                             // hops away
      p.x = (int16_t)(from.x - (int)(dt * 45 / 1000));
      p.y = (int16_t)(from.y - iround(4.0f * fabsf(sinf(PI * (float)dt / 250.0f))));
      break;
    case Scene::Frog:                             // leaps away
      p.x = (int16_t)(from.x - (int)(dt * 50 / 1000));
      p.y = (int16_t)(from.y - iround(8.0f * fabsf(sinf(PI * (float)dt / 400.0f))));
      break;
    case Scene::Snail:                            // a snail in a hurry is still a snail, but the child waits
      p.x = (int16_t)(from.x - (int)(dt * 30 / 1000));
      break;
    default:
      p.x = (int16_t)(from.x - (int)(dt * 40 / 1000));
      break;
  }
  gone = p.x + s.w <= 0;
  return p;
}

}  // namespace critter
