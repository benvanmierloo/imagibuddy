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

// ---- the moment with the pet (visitors-stay-and-play D3)
namespace {

constexpr int TUCK_MIN = 3, TUCK_MAX = 14;   // px a ground critter tucks into the body's near edge: a fifth of its width
                                             // (a thin animal's legs stand well in from its body's widest point)
constexpr int SNAIL_CREEP = 6;     // px the snail creeps on in the play window (it wins)
constexpr int HEDGE_SQUAT = 3;     // px the hedgehog sinks as it curls (a squat, never a scale: rule 12)
constexpr int BIRD_HOP = 8;        // px the bird's three hops reach
constexpr int FLY_UP = 6;          // px above the head top the butterfly flies (its box bottom)
constexpr int ARC_UP = 16;         // ... and how much higher its arc over the head goes
constexpr int CURL_R = 6;          // the radius of its little loop by the far ear, and how far in from the edge it sits
constexpr int PERCH_SINK = 4;      // px its box bottom sinks into the head top as it settles by the ear
constexpr int LEAP_CLEAR = 2;      // px the frog's box clears the head top by at its apex
constexpr int LEAP_MIN = 20;       // its leap is at least this high (a low baby's head)
constexpr uint32_t CLIMB_MS = 1200;   // the ladybug's walk and climb in the play window; then it giggles at its perch
// The ladybug climbs onto the cheek only on a head at least this many of its widths wide (in fifths: 2.5): there it
// covers the head's outer fifth at most, beside the face. On a smaller head it sits on the body's near side.
constexpr int CHEEK_HEAD_W5 = 25;
constexpr int SIDE_DOWN_PCT = 55;  // its side perch: its middle this far down the body box (the torso, below a long neck)
constexpr int SIDE_OFF_GRASS = 4;  // ... and at least this far off the grass when it moves down below a baby's face

// A step that holds a beat shows the beat, so the beats land on any step size; otherwise the step's start. The
// beats: the arrive key and the hold for all, the bird's middle landings too (its tops at 1000, 1500, 2000 and the
// frog's turn at 1500 are on the grid already). Only the bird's: on another kind a 1250 or 1750 step would jerk.
uint32_t beat(Scene k, uint32_t dt, uint32_t step) {
  if (!step) step = STEP_MS;
  const uint32_t s = dt / step * step;
  static const uint16_t BEATS[] = {(uint16_t)MEET_AT_MS, (uint16_t)MEET_BACK_MS, 1250, 1750};
  const int n = k == Scene::Bird ? 4 : 2;
  for (int i = 0; i < n; i++)
    if (s <= BEATS[i] && BEATS[i] < s + step) return BEATS[i];
  return s;
}

int lerp(int a, int b, float u) { return a + iround((float)(b - a) * u); }

bool overlapsTab(int x, int y, Size s) {
  if (y > TAB_Y1 || y + s.h - 1 < TAB_Y0) return false;
  return x <= TAB_L_X1 || x + s.w - 1 >= TAB_R_X0;
}

// On screen, above the action bar, below the meters' strip, and clear of the arrow tabs (built after the twin, they
// would draw over it): a box in a tab's rows moves sideways out of it, toward the middle. The paths are routed so this
// is only a safety net (a step out of a tab's rows would jump back by as much as it moved).
void fit(Pose& p, Scene k) {
  const Size s = sizeOf(k);
  const int y0 = TOP_Y1 + 1, ym = BAR_Y0 - s.h;
  if (p.x < 0) p.x = 0;
  if (p.x > SCR_W - s.w) p.x = (int16_t)(SCR_W - s.w);
  if (p.y < y0) p.y = (int16_t)y0;
  if (p.y > ym) p.y = (int16_t)ym;
  if (overlapsTab(p.x, p.y, s)) {
    if (p.x <= TAB_L_X1) p.x = (int16_t)(TAB_L_X1 + 1);
    else p.x = (int16_t)(TAB_R_X0 - s.w);
  }
}

// The moment's geometry, all from the anchor: which side the visitor came from, the ground row, the head, the body.
struct Geo {
  int side;           // +1: the visitor is right of the pet (the butterfly's air lane), -1: left (the ground lane)
  int rest;           // a ground critter's box top on the grass (as wander's)
  int hx, hy, hw;     // the head's top centre and half width
  int bx0, by0, bx1, by1;   // the body's box (inclusive)
  int nearEdge;       // the body's near side (x)
  int nearX, farX;    // a ground critter's box x tucked into the body's near / far edge
};

Geo geo(Scene k, Pose from, const Anchor& a, int hz) {
  const Size s = sizeOf(k);
  Geo g;
  g.side = (from.x + s.w / 2) * 2 >= a.petX0 + a.petX1 ? 1 : -1;
  g.rest = groundBottom(hz) - s.h + 1;
  if (a.head) { g.hx = a.headX; g.hy = a.headY; g.hw = a.headHalfW; }
  else        { g.hx = (a.petX0 + a.petX1) / 2; g.hy = a.petY0; g.hw = (a.petX1 - a.petX0 + 1) / 4; }
  if (g.hw < 1) g.hw = 1;
  if (a.body && a.bodyX1 > a.bodyX0 && a.bodyY1 > a.bodyY0) {
    g.bx0 = a.bodyX0; g.by0 = a.bodyY0; g.bx1 = a.bodyX1; g.by1 = a.bodyY1;
  } else {                                         // the box's sides, from the head's bottom (as tall as wide) to the grass
    g.bx0 = a.petX0; g.bx1 = a.petX1; g.by1 = groundBottom(hz);
    g.by0 = g.hy + 2 * g.hw;
    if (g.by0 > g.by1 - 8) g.by0 = g.by1 - 8;
  }
  int tuck = (g.bx1 - g.bx0 + 1) / 5;
  tuck = tuck < TUCK_MIN ? TUCK_MIN : tuck > TUCK_MAX ? TUCK_MAX : tuck;
  const int left = g.bx0 + tuck - s.w, right = g.bx1 - tuck + 1;
  g.nearEdge = g.side < 0 ? g.bx0 : g.bx1;
  g.nearX = g.side < 0 ? left : right;
  g.farX = g.side < 0 ? right : left;
  return g;
}

// The butterfly's flying row: its box bottom FLY_UP above the head top, but low enough that its arc still rises
// under the meters' strip (a grown pet's head top is near it: then it flies in front of the head, on the twin).
int flyY(const Geo& g, Size s) {
  const int y = g.hy - FLY_UP - s.h, lo = TOP_Y1 + 1 + ARC_UP;
  return y > lo ? y : lo;
}

// How far in from the head's far edge the butterfly's middle sits: CURL_R, but it covers at most the outer half of
// the head's half width, so on a small head (a baby flamingo's) it sits beside the top corner, not over the face.
int butterflyInset(const Geo& g, Size s) {
  const int in = g.hw / 2 - s.w / 2;
  return in < CURL_R ? in : CURL_R;
}

// The ladybug's route in its play window: S (its spot on the grass) -> in front of the near leg on the grass (a
// quarter of the body in from its near edge) -> up the body's near side to its side perch (its middle a few px in
// from the edge, SIDE_DOWN_PCT down the body, but at least half its height off the grass, and clear of the face) -> on
// a big head, the cheek (centred on the head's near edge, a little below its middle: heads are about as tall as wide).
// The cheek is skipped when the arrow tab is in its way.
int ladybugRoute(const Geo& g, Size s, Pose S, Pose* pts) {
  const int bw = g.bx1 - g.bx0 + 1;
  const int cx = (g.bx0 + g.bx1) / 2;
  int n = 0;
  pts[n++] = S;
  pts[n++] = Pose{(int16_t)(cx + g.side * (bw / 4) - s.w / 2), (int16_t)g.rest, S.frame};
  Pose side{(int16_t)(g.nearEdge - g.side * (s.w / 4) - s.w / 2),
            (int16_t)(g.by0 + (g.by1 - g.by0) * SIDE_DOWN_PCT / 100 - s.h / 2), S.frame};
  if (side.y > g.rest - s.h / 2) side.y = (int16_t)(g.rest - s.h / 2);   // up off the grass on a baby's short body too
  // A baby's big head comes down over its short body: then the side perch moves clear of the face (the head's middle
  // half across, from a quarter of the way down to three quarters; heads are about as tall as wide): down below it, on
  // the body's lower side, while that leaves it a few px off the grass, or else out, onto the outer cheek.
  const int q = g.hw / 2;
  const bool faceRows = side.y <= g.hy + 3 * q - 1 && side.y + s.h - 1 >= g.hy + q + 1;
  const bool faceCols = g.side < 0 ? side.x + s.w - 1 >= g.hx - q + 1 : side.x <= g.hx + q - 1;
  if (faceRows && faceCols) {
    if (g.hy + 3 * q <= g.rest - SIDE_OFF_GRASS) side.y = (int16_t)(g.hy + 3 * q);
    else side.x = (int16_t)(g.side < 0 ? g.hx - q - s.w : g.hx + q);
  }
  fit(side, Scene::Ladybug);
  pts[n++] = side;
  if (2 * g.hw * 10 >= CHEEK_HEAD_W5 * s.w) {
    Pose cheek{(int16_t)(g.hx + g.side * g.hw - s.w / 2), (int16_t)(g.hy + g.hw + 4 - s.h / 2), S.frame};
    if (cheek.y > side.y) cheek.y = side.y;
    if (cheek.y < TOP_Y1 + 1) cheek.y = TOP_Y1 + 1;
    if (!overlapsTab(cheek.x, cheek.y, s) && cheek.x >= 0 && cheek.x + s.w <= SCR_W) pts[n++] = cheek;
  }
  return n;
}

// The point `w` (0..1) of the way along the polyline pts[0..n-1], by length.
Pose alongRoute(const Pose* pts, int n, float w) {
  float len[4] = {0, 0, 0, 0}, total = 0;
  for (int i = 1; i < n; i++) {
    const float dx = (float)(pts[i].x - pts[i - 1].x), dy = (float)(pts[i].y - pts[i - 1].y);
    len[i] = sqrtf(dx * dx + dy * dy);
    total += len[i];
  }
  if (total <= 0.f || w >= 1.f) return pts[n - 1];
  float d = w * total;
  for (int i = 1; i < n; i++) {
    if (d <= len[i] || i == n - 1) {
      const float u = len[i] > 0.f ? d / len[i] : 1.f;
      return Pose{(int16_t)lerp(pts[i - 1].x, pts[i].x, u > 1.f ? 1.f : u), (int16_t)lerp(pts[i - 1].y, pts[i].y, u > 1.f ? 1.f : u),
                  pts[i].frame};
    }
    d -= len[i];
  }
  return pts[n - 1];
}

// The frog's apex: its box clears the head top, at least LEAP_MIN above the grass, never into the meters' strip (below
// a tall head's top it passes in front of the head, on the twin).
int apex(const Geo& g, Size s) {
  int y = g.hy - LEAP_CLEAR - s.h;
  if (y > g.rest - LEAP_MIN) y = g.rest - LEAP_MIN;
  return y < TOP_Y1 + 1 ? TOP_Y1 + 1 : y;
}

}  // namespace

Pose meetSpot(Scene k, Pose from, const Anchor& a, int hz) {
  const Size s = sizeOf(k);
  const Geo g = geo(k, from, a, hz);
  const uint8_t toPet = g.side < 0 ? 1 : 0;      // the side-view art faces left; frame 1 is its mirror
  Pose p{(int16_t)g.nearX, (int16_t)g.rest, toPet};
  switch (k) {
    case Scene::Butterfly:                        // just above the head's near side, wings open
      p = Pose{(int16_t)(g.hx + g.side * g.hw - s.w / 2), (int16_t)flyY(g, s), 0};
      break;
    case Scene::Snail:                            // it races: it faces away from the pet, with room to creep on
      p.frame = toPet ^ 1;
      if (g.side < 0 && p.x < SNAIL_CREEP) p.x = SNAIL_CREEP;
      if (g.side > 0 && p.x > SCR_W - s.w - SNAIL_CREEP) p.x = (int16_t)(SCR_W - s.w - SNAIL_CREEP);
      break;
    case Scene::Frog:                             // seen from the front: one frame
      p.frame = 0;
      break;
    case Scene::Ladybug: case Scene::Bird: case Scene::Hedgehog:
      break;
    default:
      return from;
  }
  fit(p, k);
  return p;
}

Pose meet(Scene k, uint32_t dt, Pose from, const Anchor& a, int hz, uint32_t step) {
  if (!today::isVisitor(k)) return from;
  const uint32_t t = beat(k, dt, step);
  if (t == 0) return from;
  const Size s = sizeOf(k);
  const Geo g = geo(k, from, a, hz);
  const Pose S = meetSpot(k, from, a, hz);
  Pose p = S;
  if (t < MEET_AT_MS) {                            // the go: to the spot by the pet's arrive key
    const float u = (float)t / (float)MEET_AT_MS;
    p.x = (int16_t)lerp(from.x, S.x, u);
    p.y = (int16_t)lerp(from.y, S.y, u);
    p.frame = S.x > from.x ? 1 : S.x < from.x ? 0 : from.frame;   // the side-view ones face the way they go
    switch (k) {
      case Scene::Butterfly:                       // flies, flapping, with a flutter
        p.y = (int16_t)(p.y - iround(4.0f * sinf(2 * PI * u)));
        p.frame = (uint8_t)((t / 100) & 1);
        break;
      case Scene::Bird:     p.y = (int16_t)(p.y - iround(5.0f * fabsf(sinf(3 * PI * u)))); break;   // three hops
      case Scene::Frog:     p.y = (int16_t)(p.y - iround(10.0f * fabsf(sinf(2 * PI * u)))); p.frame = 0; break;   // two leaps
      default:              break;                 // the ladybug, the snail and the hedgehog walk
    }
    fit(p, k);
    return p;
  }
  const uint32_t v = (t < MEET_BACK_MS ? t : MEET_BACK_MS) - MEET_AT_MS;   // 0..1500 into its part (then it holds)
  switch (k) {
    case Scene::Butterfly: {
      const int y0 = flyY(g, s);
      const int farCx = g.hx - g.side * g.hw;      // the head's far side
      const int in = butterflyInset(g, s);
      if (v < 800) {                               // an arc over the head, near side to far side
        const float th = PI * (float)v / 800.0f;
        p.x = (int16_t)(g.hx + iround((float)(g.side * g.hw) * cosf(th)) - s.w / 2);
        p.y = (int16_t)(y0 - iround((float)ARC_UP * sinf(th)));
      } else if (v < 1200) {                       // a little loop out and up by the far ear
        const float ph = 2 * PI * (float)(v - 800) / 400.0f;
        p.x = (int16_t)(farCx - g.side * iround((float)CURL_R * sinf(ph)) - s.w / 2);
        p.y = (int16_t)(y0 - iround((float)CURL_R * (1.0f - cosf(ph))));
      } else {                                     // settles by the ear: a little in from the far side, onto the head top
        const float w = (float)(v - 1200) / 300.0f;
        p.x = (int16_t)(farCx + g.side * iround((float)in * w) - s.w / 2);
        p.y = (int16_t)lerp(y0, g.hy + PERCH_SINK - s.h, w);
      }
      p.frame = v >= 1500 ? 0 : (uint8_t)((v / 100) & 1);   // flapping (wings open at the spot) until it sits
      break;
    }
    case Scene::Ladybug: {                         // walks in front of the near leg, climbs the body's side, then giggles
      Pose pts[4];
      const int n = ladybugRoute(g, s, S, pts);
      if (v < CLIMB_MS) {
        p = alongRoute(pts, n, (float)v / (float)CLIMB_MS);
      } else {
        p = pts[n - 1];
        p.y = (int16_t)(p.y - (v < 1500 && ((t / 100) & 1) ? 1 : 0));
      }
      p.frame = S.frame;                           // facing the pet all the way
      break;
    }
    case Scene::Snail:                             // creeps on ahead, and stretches up as it wins
      p.x = (int16_t)(S.x + g.side * (int)(v * SNAIL_CREEP / 1500));   // away from the pet
      if (v >= 1000) p.y = (int16_t)(S.y - iround(3.0f * sinf(PI * (float)(v - 1000) / 500.0f)));
      break;
    case Scene::Bird:                              // three hops in step with the pet's
      p.y = (int16_t)(S.y - iround((float)BIRD_HOP * fabsf(sinf(PI * (float)v / 500.0f))));
      break;
    case Scene::Hedgehog:                          // curls up (turning, sinking), stays a ball, pops out at 1500
      if (v >= 100 && v < 500) {
        p.frame = (uint8_t)((t / 100) & 1);
        p.y = (int16_t)(S.y + (int)((v - 100) / 100 + 1 < HEDGE_SQUAT ? (v - 100) / 100 + 1 : HEDGE_SQUAT));
      } else if (v >= 500 && v < 750) {
        p.y = (int16_t)(S.y + HEDGE_SQUAT);
      } else if (v >= 750 && v < 1050) {
        p.y = (int16_t)(S.y - iround(6.0f * sinf(PI * (float)(v - 750) / 300.0f)));
      }
      break;
    case Scene::Frog: {                            // leapfrog: over the head to the far side, and back
      const int top = apex(g, s);
      const bool out = v < 750;
      const float w = (float)(out ? v : v - 750) / 750.0f;
      p.x = (int16_t)(out ? lerp(S.x, g.farX, w) : lerp(g.farX, S.x, w));
      p.y = (int16_t)(S.y - iround((float)(S.y - top) * 4.0f * w * (1.0f - w)));
      break;
    }
    default:
      break;
  }
  fit(p, k);
  return p;
}

Pose rejoin(Scene k, uint32_t dt, Pose from, uint32_t t, int hz, uint32_t step) {
  const Pose to = wander(k, t, hz);
  if (!step) step = STEP_MS;
  dt = dt / step * step;
  if (dt >= REJOIN_MS) return to;
  if (dt == 0 || !today::isVisitor(k)) return from;
  const float u = (float)dt / (float)REJOIN_MS;
  int up = 0;                                      // the butterfly and the hoppers arc a little (the ladybug drops off the head)
  switch (k) {
    case Scene::Butterfly: case Scene::Bird: up = 6; break;
    case Scene::Frog:      up = 12; break;
    default:               break;
  }
  Pose p{(int16_t)lerp(from.x, to.x, u), (int16_t)(lerp(from.y, to.y, u) - iround((float)up * sinf(PI * u))), 0};
  if (k == Scene::Butterfly) p.frame = (uint8_t)((dt / 100) & 1);
  else if (k != Scene::Frog) p.frame = to.x > from.x ? 1 : to.x < from.x ? 0 : to.frame;
  fit(p, k);
  return p;
}

}  // namespace critter
