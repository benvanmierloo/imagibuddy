#include <unity.h>
#include <stdio.h>
#include <stdlib.h>
#include <initializer_list>
#include "core/critter.h"
#include "core/care.h"
#include "core/life.h"
#include "play/tricks.h"
#include "play/tuning.h"
#include "ui/rect.h"

// The visitor's paths (fresh-days-and-wardrobe D7): every pose of every kind, over ten minutes of wandering, a tap's
// move from many spots and the leave, stays on screen, clear of the action bar, the meters' touch strip, the arrow
// tabs, the pet's box and the treehouse's hut, the swing and the pond, and moves in steps far smaller than the icon.
using namespace critter;
using today::Scene;

void setUp(void) {}
void tearDown(void) {}

static const int HZ = 165;   // every biome's horizon today

struct Box { int x0, y0, x1, y1; };
static const Box KEEP_OUT[] = {
  {PET_X0, 34, PET_X1, 193},              // the pet's box
  {0, TAB_Y0, TAB_L_X1, TAB_Y1},          // the arrow tabs
  {TAB_R_X0, TAB_Y0, 319, TAB_Y1},
  {14, HZ - 133, 81, HZ - 92},            // the treehouse's hut, platform and canopy (above its trunk)
  {235, HZ - 69, 285, HZ + 5},            // the swing
  {281, HZ + 3, 319, HZ + 17},            // the pond (shared layout)
  {281, HZ + 10, 319, HZ + 24},           // the pond (the savanna's, lower)
  {65, HZ - 92, 74, HZ},                  // the treehouse's trunk, down to the horizon
  {63, HZ + 8, 83, HZ + 28},              // the resting ball
  {3, HZ + 18, 9, HZ + 29},               // the flowers (shared and savanna layouts: x 6, 16, 26, 241, 247, 284, 296, 308;
  {13, HZ + 17, 19, HZ + 28},             //  a flower's box is y hz + dy - 11 .. hz + dy)
  {23, HZ + 18, 29, HZ + 29},
  {238, HZ + 16, 250, HZ + 29},
  {281, HZ + 16, 311, HZ + 29},
};

static void checkPose(Scene k, const Pose& p, const char* what) {
  const Size s = sizeOf(k);
  char msg[96];
  snprintf(msg, sizeof(msg), "%s kind %d at %d,%d", what, (int)k, p.x, p.y);
  const int x1 = p.x + s.w - 1, y1 = p.y + s.h - 1;
  TEST_ASSERT_TRUE_MESSAGE(p.x >= 0 && x1 <= 319, msg);
  TEST_ASSERT_TRUE_MESSAGE(p.y > TOP_Y1 && y1 < BAR_Y0, msg);
  for (const Box& b : KEEP_OUT)
    TEST_ASSERT_FALSE_MESSAGE(p.x <= b.x1 && x1 >= b.x0 && p.y <= b.y1 && y1 >= b.y0, msg);
  int bx0, by0, bx1, by1;
  bounds(k, HZ, bx0, by0, bx1, by1);
  TEST_ASSERT_TRUE_MESSAGE(p.x >= bx0 && x1 <= bx1 && p.y >= by0 && y1 <= by1, msg);
  TEST_ASSERT_TRUE_MESSAGE(p.frame <= 1, msg);
}

// A step moves less than half the icon each way, so the old and new box overlap (one joined area).
static void checkStep(Scene k, const Pose& a, const Pose& b) {
  const Size s = sizeOf(k);
  TEST_ASSERT_LESS_OR_EQUAL_INT(s.w / 2, abs(a.x - b.x));
  TEST_ASSERT_LESS_OR_EQUAL_INT(s.h / 2, abs(a.y - b.y));
}

void test_sizes_are_about_32_px(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Size s = sizeOf((Scene)v);
    TEST_ASSERT_TRUE(s.w >= 24 && s.w <= 34);
    TEST_ASSERT_TRUE(s.h >= 18 && s.h <= 34);
  }
  TEST_ASSERT_EQUAL_UINT8(0, sizeOf(Scene::Wet).w);
}

void test_ten_minutes_of_wandering_stay_clear(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    Pose prev = wander(k, 0, HZ);
    int minX = 999, maxX = -999;
    bool sawLeft = false, sawRight = false;
    int lastDir = 0;
    for (uint32_t t = 0; t <= 600000; t += 100) {
      const Pose p = wander(k, t + 37, HZ);   // off the step grid: quantised to the step it falls in
      checkPose(k, p, "wander");
      checkStep(k, prev, p);
      const Pose again = wander(k, t, HZ);
      TEST_ASSERT_EQUAL_INT16(again.x, p.x);  // the same step gives the same pose
      TEST_ASSERT_EQUAL_INT16(again.y, p.y);
      const int dir = p.x > prev.x ? 1 : p.x < prev.x ? -1 : 0;
      if (k != Scene::Butterfly && k != Scene::Frog && dir && dir == lastDir) {   // a crawler faces the way it goes
        TEST_ASSERT_EQUAL_UINT8(dir > 0 ? 1 : 0, p.frame);                        // (a turn-round step aside)
        if (dir > 0) sawRight = true; else sawLeft = true;
      }
      if (dir) lastDir = dir;
      if (p.x < minX) minX = p.x;
      if (p.x > maxX) maxX = p.x;
      prev = p;
    }
    TEST_ASSERT_TRUE(maxX - minX >= 20);   // it really moves about
    if (k != Scene::Butterfly && k != Scene::Frog) TEST_ASSERT_TRUE(sawLeft && sawRight);
  }
}

void test_the_tap_move_stays_clear_and_ends_where_it_began(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    for (uint32_t t0 = 0; t0 < 120000; t0 += 1700) {
      const Pose from = wander(k, t0, HZ);
      Pose prev = from;
      for (uint32_t dt = 0; dt <= MOVE_MS + 500; dt += 100) {
        const Pose p = move(k, dt, from, HZ);
        checkPose(k, p, "move");
        checkStep(k, prev, p);
        prev = p;
      }
      const Pose end = move(k, MOVE_MS, from, HZ);
      TEST_ASSERT_EQUAL_INT16(from.x, end.x);
      TEST_ASSERT_EQUAL_INT16(from.y, end.y);
      if (k != Scene::Butterfly && k != Scene::Frog) TEST_ASSERT_EQUAL_UINT8(1, end.frame);   // turned to the pet
    }
  }
}

void test_it_leaves_by_the_nearest_edge_within_a_few_seconds(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    const Pose from = wander(k, 45000, HZ);
    Pose prev = from;
    bool gone = false;
    uint32_t dt = 0;
    for (; dt <= 10000 && !gone; dt += 100) {
      const Pose p = leave(k, dt, from, gone);
      TEST_ASSERT_TRUE(p.y > TOP_Y1 && p.y + sizeOf(k).h - 1 < BAR_Y0);
      checkStep(k, prev, p);
      if (k == Scene::Butterfly) TEST_ASSERT_TRUE(p.x >= from.x);
      else TEST_ASSERT_TRUE(p.x <= from.x);
      prev = p;
    }
    TEST_ASSERT_TRUE(gone);
    TEST_ASSERT_TRUE(dt <= 5000);
  }
}

// The wet day's puddle / snow pile at its default spot (D7): on the grass, clear of every keep-out and of every
// visitor's lane.
void test_the_puddle_spot_is_clear(void) {
  const int x0 = PUDDLE_X - PUDDLE_HALF_W, x1 = PUDDLE_X + PUDDLE_HALF_W;
  const int y0 = HZ + PUDDLE_DY - PUDDLE_UP, y1 = HZ + PUDDLE_DY + PUDDLE_DOWN;
  TEST_ASSERT_TRUE(y0 > HZ && y1 < BAR_Y0 && x0 >= 0 && x1 <= 319);
  for (const Box& b : KEEP_OUT) TEST_ASSERT_FALSE(x0 <= b.x1 && x1 >= b.x0 && y0 <= b.y1 && y1 >= b.y0);
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    int bx0, by0, bx1, by1;
    bounds((Scene)v, HZ, bx0, by0, bx1, by1);
    TEST_ASSERT_FALSE(x0 <= bx1 && x1 >= bx0 && y0 <= by1 && y1 >= by0);
  }
}


// ---- the moment with the pet (visitors-stay-and-play D3)

// The pets as main sees them (stagePetBox, petHeadAnchor, petBodyBox). The species descriptors and part sets are not in
// the native build, so their numbers are copied here once from src/species/<sp>.cpp (geom: the 150-wide footprint at
// x 85, y 34 h 160, the groundhog's y 44 h 150) and src/art/<sp>_parts.c (boxFeetX/Y: the feet in the sprite box;
// feetX/Y and neckX/Y in rig space; [R_HEAD]'s and [R_BODY]'s x, y, w, h in rig space). The stage and the weight come
// from the real core: life::stageProfile, care::bodyWidth, and stageBoxAbout (ui/rect.h, main's own). The head and the
// body are placed as the rig places them (PetRig::update / show, without the breathing): the body about the feet,
// scaled by the body scale and widened by the weight; the neck carried by the body; the head about the neck by the
// head scale. The sim's `[today] visitor <kind> moment: ... head X,Y half W, body X,Y-X,Y` line matches to a px or two.
struct Part { int x, y, w, h; };
struct Sp {
  const char* name;
  int y0, h, boxFeetX, boxFeetY;     // the sprite box (x 85, w 150) and the feet in it
  int feetX, feetY, neckX, neckY;    // rig space
  Part head, body;                   // rig space
};
static const Sp SPECIES[] = {
  {"cheetah",   34, 160, 77, 157, 72, 158, 72, 81, {21,  6, 103, 75}, {33, 73,  79, 85}},
  {"dragon",    34, 160, 75, 157, 82, 158, 82, 92, {45,  8,  74, 84}, {17, 68, 131, 90}},
  {"duck",      34, 160, 78, 156, 63, 157, 63, 85, {24,  5,  79, 80}, {15, 77,  96, 80}},
  {"flamingo",  34, 160, 75, 157, 37, 157, 38, 57, {18,  7,  41, 50}, { 4, 51,  66, 106}},
  {"giraffe",   34, 160, 68, 153, 50, 154, 49, 68, {19,  4,  61, 64}, {24, 62,  53, 92}},
  {"groundhog", 44, 150, 80, 147, 68, 147, 68, 76, {28, 14,  80, 62}, {26, 67,  84, 80}},
  {"panda",     34, 160, 70, 157, 56, 158, 57, 97, { 4,  8, 106, 89}, { 6, 86, 101, 72}},
};
static const int SPRITE_X = 85, SPRITE_W = 150;

// The narrowest box (a baby at the lightest weight) and the widest (grown at the heaviest), and the two between.
struct Look { life::Stage stage; uint8_t weight; };
static const Look LOOKS[] = {{life::Stage::Baby, 10}, {life::Stage::Grown, 40}, {life::Stage::Baby, 40}, {life::Stage::Grown, 10}};

static int fround(float v) { return (int)(v < 0 ? v - 0.5f : v + 0.5f); }

// The anchor main builds at the tap: the reach toward the visitor's centre (play::visitReach, as onPuddleTap), then
// the pet's box, head and body moved by it.
static Anchor anchorFor(const Sp& sp, const Look& lk, Scene k, const Pose& from, Rect* boxOut = nullptr) {
  const life::StageProfile pr = life::stageProfile(lk.stage);
  const float width = care::bodyWidth(lk.weight);
  const Rect sprite{(int16_t)SPRITE_X, (int16_t)sp.y0, (int16_t)SPRITE_W, (int16_t)sp.h};
  const int fx = SPRITE_X + sp.boxFeetX, fy = sp.y0 + sp.boxFeetY;
  const Rect box = stageBoxAbout(sprite, fx, fy, pr.body, width);
  const int reach = play::visitReach(box.x, box.w, from.x + sizeOf(k).w / 2, 320, play_tune::VISIT_REACH_MAX);
  const float sb = pr.body, sh = pr.head;
  const float neckX = fx + (sp.neckX - sp.feetX) * sb * width, neckY = fy + (sp.neckY - sp.feetY) * sb;
  const int hx = fround(neckX + (sp.head.x + sp.head.w * 0.5f - sp.neckX) * sh);
  const int hy = fround(neckY + (sp.head.y - sp.neckY) * sh);
  const float bw = sp.body.w * sb * width, bh = sp.body.h * sb;
  const float bcx = fx + (sp.body.x + sp.body.w * 0.5f - sp.feetX) * sb * width;
  const float bcy = fy + (sp.body.y + sp.body.h * 0.5f - sp.feetY) * sb;
  const int bx0 = fround(bcx - bw * 0.5f), by0 = fround(bcy - bh * 0.5f);
  if (boxOut) *boxOut = box;
  Anchor a{};
  a.petX0 = (int16_t)(box.x + reach); a.petX1 = (int16_t)(box.x + box.w - 1 + reach); a.petY0 = box.y;
  a.headX = (int16_t)(hx + reach); a.headY = (int16_t)hy; a.headHalfW = (int16_t)fround(sp.head.w * sh / 2); a.head = true;
  a.bodyX0 = (int16_t)(bx0 + reach); a.bodyY0 = (int16_t)by0;
  a.bodyX1 = (int16_t)(bx0 + (int)bw - 1 + reach); a.bodyY1 = (int16_t)(by0 + (int)bh - 1);
  a.body = true;
  return a;
}

// The gap in px between two boxes (0 when they touch or overlap).
static int gap(const Box& a, const Box& b) {
  const int dx = a.x1 < b.x0 ? b.x0 - a.x1 : b.x1 < a.x0 ? a.x0 - b.x1 : 0;
  const int dy = a.y1 < b.y0 ? b.y0 - a.y1 : b.y1 < a.y0 ? a.y0 - b.y1 : 0;
  return dx > dy ? dx : dy;
}
static Box boxOf(Scene k, const Pose& p) { const Size s = sizeOf(k); return Box{p.x, p.y, p.x + s.w - 1, p.y + s.h - 1}; }
static bool overlaps(const Box& a, const Box& b) { return a.x0 <= b.x1 && a.x1 >= b.x0 && a.y0 <= b.y1 && a.y1 >= b.y0; }
// The pet's silhouette, roughly: its body part's box and its head (as tall as wide).
static Box bodyBox(const Anchor& a) { return Box{a.bodyX0, a.bodyY0, a.bodyX1, a.bodyY1}; }
static Box headBox(const Anchor& a) { return Box{a.headX - a.headHalfW, a.headY, a.headX + a.headHalfW, a.headY + 2 * a.headHalfW}; }
// Its face: the middle half of the head across, from a quarter of the way down to three quarters.
static Box faceBox(const Anchor& a) {
  const int q = a.headHalfW / 2;
  return Box{a.headX - q + 1, a.headY + q + 1, a.headX + q - 1, a.headY + 3 * q - 1};
}

static void checkMeetPose(Scene k, const Pose& p, const char* what, uint32_t dt, const char* sp) {
  const Size s = sizeOf(k);
  char msg[128];
  snprintf(msg, sizeof(msg), "%s kind %d on %s at %u ms: %d,%d", what, (int)k, sp, (unsigned)dt, p.x, p.y);
  TEST_ASSERT_TRUE_MESSAGE(p.x >= 0 && p.x + s.w - 1 <= 319, msg);
  TEST_ASSERT_TRUE_MESSAGE(p.y >= 0 && p.y + s.h - 1 < BAR_Y0, msg);
  TEST_ASSERT_TRUE_MESSAGE(p.y >= TOP_Y1 + 1, msg);             // below the meters' strip, the frog's leap too
  const Box b = boxOf(k, p);                                     // clear of the arrow tabs (they draw over the twin)
  TEST_ASSERT_FALSE_MESSAGE(overlaps(b, Box{0, TAB_Y0, TAB_L_X1, TAB_Y1}), msg);
  TEST_ASSERT_FALSE_MESSAGE(overlaps(b, Box{TAB_R_X0, TAB_Y0, 319, TAB_Y1}), msg);
  TEST_ASSERT_TRUE_MESSAGE(p.frame <= 1, msg);
}
// Two poses a step apart overlap (invariant 11: LVGL joins the old and the new box into one small area). Looser than
// checkStep's half icon: an arc over a wide head moves ~20 px a step.
static void checkOverlap(Scene k, const Pose& a, const Pose& b) {
  const Size s = sizeOf(k);
  char msg[96];
  snprintf(msg, sizeof(msg), "step kind %d: %d,%d -> %d,%d", (int)k, a.x, a.y, b.x, b.y);
  TEST_ASSERT_TRUE_MESSAGE(abs(a.x - b.x) < s.w && abs(a.y - b.y) < s.h, msg);
}
static bool samePose(const Pose& a, const Pose& b) { return a.x == b.x && a.y == b.y && a.frame == b.frame; }
static uint32_t stepOf(uint32_t dt) { return dt / STEP_MS * STEP_MS; }

// Every kind, every pet (narrowest to widest), from several wander spots: on screen, above the bar, one pose per
// 100 ms step, starting at `from`, at its spot by the arrive key, holding from the back hops; and each kind's part
// does what the spec says.
void test_meet_stays_on_screen_and_keeps_the_beat(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    for (const Sp& sp : SPECIES) for (const Look& lk : LOOKS) for (uint32_t t0 = 0; t0 < 60000; t0 += 7300) {
      const Pose from = wander(k, t0, HZ);
      const Anchor a = anchorFor(sp, lk, k, from);
      const Pose S = meetSpot(k, from, a, HZ);
      checkMeetPose(k, S, "spot", 750, sp.name);
      Pose prev = from;
      for (uint32_t dt = 0; dt <= 2600; dt += 10) {
        const Pose p = meet(k, dt, from, a, HZ);
        checkMeetPose(k, p, "meet", dt, sp.name);
        TEST_ASSERT_TRUE(samePose(p, meet(k, stepOf(dt), from, a, HZ)));   // constant within its 100 ms step
        if (k != Scene::Frog) checkOverlap(k, prev, p);                     // (the frog's leap may not: design Risks)
        prev = p;
      }
      TEST_ASSERT_TRUE(samePose(from, meet(k, 0, from, a, HZ)));
      TEST_ASSERT_TRUE(samePose(S, meet(k, MEET_AT_MS, from, a, HZ)));
      TEST_ASSERT_TRUE(samePose(S, meet(k, 700, from, a, HZ)));            // the step holding the arrive key shows it
      TEST_ASSERT_TRUE(samePose(S, meet(k, MEET_AT_MS, from, a, HZ, 50)));   // ... on 50 ms steps too
      const Pose hold = meet(k, MEET_BACK_MS, from, a, HZ);
      for (uint32_t dt = 2200; dt <= 6000; dt += 100) TEST_ASSERT_TRUE(samePose(hold, meet(k, dt, from, a, HZ)));
      const int side = (from.x + sizeOf(k).w / 2) * 2 >= a.petX0 + a.petX1 ? 1 : -1;
      const int w = sizeOf(k).w, h = sizeOf(k).h;
      if (k != Scene::Butterfly) {   // the ground spot: on the grass, by the body's near edge (its feet), not the box's
        const int facing = side < 0 ? S.x + w - 1 : S.x, edge = side < 0 ? a.bodyX0 : a.bodyX1;
        const int in = side < 0 ? facing - edge : edge - facing;   // px into the body's box
        char msg[96];
        snprintf(msg, sizeof(msg), "kind %d on %s: spot %d, body edge %d", (int)k, sp.name, S.x, edge);
        TEST_ASSERT_TRUE_MESSAGE((in >= 0 && in <= 14) || S.x <= 6 || S.x >= 320 - w - 6, msg);   // (or the screen's edge stops it)
      }
      switch (k) {
        case Scene::Bird:          // on the ground at 750, 1250, 1750, 2250; at the top at 1000, 1500, 2000
          for (uint32_t g : {750u, 1250u, 1750u, 2250u}) {
            TEST_ASSERT_EQUAL_INT16(S.y, meet(k, g, from, a, HZ).y);
            TEST_ASSERT_EQUAL_INT16(S.y, meet(k, g, from, a, HZ, 50).y);
          }
          for (uint32_t top : {1000u, 1500u, 2000u}) {
            const int y = meet(k, top, from, a, HZ).y;
            TEST_ASSERT_EQUAL_INT(S.y - 8, y);
            TEST_ASSERT_TRUE(y < meet(k, top - 100, from, a, HZ).y && y < meet(k, top + 100, from, a, HZ).y);
            TEST_ASSERT_EQUAL_INT(y, meet(k, top, from, a, HZ, 50).y);
          }
          break;
        case Scene::Frog: {        // over the head to the far side by 1500, back by 2250
          const Pose far = meet(k, 1500, from, a, HZ);
          TEST_ASSERT_EQUAL_INT16(S.y, far.y);
          TEST_ASSERT_TRUE(side * ((far.x + w / 2) * 2 - (a.petX0 + a.petX1)) < 0);   // the other side of the pet
          int top = 999;
          uint32_t topAt = 0;
          for (uint32_t dt = 800; dt < 1500; dt += 100) {
            const int y = meet(k, dt, from, a, HZ).y;
            if (y < top) { top = y; topAt = dt; }
          }
          TEST_ASSERT_TRUE(top <= TOP_Y1 + 2 || top + h - 1 < a.headY);   // clears the head, or the meters' strip stops it
                                                                            // (its apex falls between two 100 ms steps)
          TEST_ASSERT_TRUE(S.y - top >= 20);                                // a real leap, up and over
          TEST_ASSERT_TRUE(topAt >= 1000 && topAt <= 1200);                 // ... that peaks over the middle
          TEST_ASSERT_TRUE(samePose(S, hold));
          break;
        }
        case Scene::Butterfly: {   // settles by the head's far side, on its top edge
          const int cx = hold.x + w / 2;
          TEST_ASSERT_TRUE(side * (cx - a.headX) < 0);
          TEST_ASSERT_TRUE(hold.y + h - 1 >= a.headY);
          TEST_ASSERT_TRUE(gap(boxOf(k, hold), headBox(a)) == 0);                       // touching the head
          TEST_ASSERT_FALSE(overlaps(boxOf(k, hold), faceBox(a)));                       // never over the face
          TEST_ASSERT_EQUAL_UINT8(0, hold.frame);
          int y0 = 999, y1 = -999;                                                      // a real arc and settle, not a slide
          for (uint32_t dt = 750; dt <= 2250; dt += 100) { const int y = meet(k, dt, from, a, HZ).y; if (y < y0) y0 = y; if (y > y1) y1 = y; }
          TEST_ASSERT_TRUE(y1 - y0 >= 10);
          break;
        }
        case Scene::Ladybug: {     // climbs onto the pet: once off the grass, always on or against it; sits beside the face
          char msg[96];
          for (uint32_t dt = 750; dt <= 2250; dt += 50) {
            const Pose p = meet(k, dt, from, a, HZ);
            if (p.y >= S.y) continue;                                                   // still on the grass
            snprintf(msg, sizeof(msg), "ladybug off the pet on %s at %u ms: %d,%d", sp.name, (unsigned)dt, p.x, p.y);
            const Box lb = boxOf(k, p);
            TEST_ASSERT_TRUE_MESSAGE(gap(lb, bodyBox(a)) <= 2 || gap(lb, headBox(a)) <= 2, msg);
          }
          TEST_ASSERT_TRUE(hold.y <= S.y - 4);                                            // up off the grass
          snprintf(msg, sizeof(msg), "ladybug on the face of %s (stage %d, weight %d): %d,%d", sp.name, (int)lk.stage, lk.weight, hold.x, hold.y);
          TEST_ASSERT_FALSE_MESSAGE(overlaps(boxOf(k, hold), faceBox(a)), msg);
          TEST_ASSERT_TRUE(gap(boxOf(k, hold), bodyBox(a)) == 0 || gap(boxOf(k, hold), headBox(a)) == 0);
          TEST_ASSERT_EQUAL_UINT8(side < 0 ? 1 : 0, hold.frame);                         // facing the pet
          break;
        }
        case Scene::Snail:         // a few px further ahead of the pet, facing away from it
          TEST_ASSERT_EQUAL_INT(side * 6, hold.x - S.x);   // (side: the visitor's side of the pet, so away from it)
          TEST_ASSERT_EQUAL_UINT8(side < 0 ? 0 : 1, hold.frame);
          break;
        case Scene::Hedgehog:      // curled (sunk) before 1500, out and facing the pet at the hold
          TEST_ASSERT_EQUAL_INT(S.y + 3, meet(k, 1400, from, a, HZ).y);
          TEST_ASSERT_TRUE(meet(k, 1600, from, a, HZ).y < S.y);
          TEST_ASSERT_TRUE(samePose(S, hold));
          TEST_ASSERT_EQUAL_UINT8(side < 0 ? 1 : 0, hold.frame);
          break;
        default: break;
      }
    }
  }
}

// The narrowest and the widest pet really differ, and the widest's reach takes the ground spot to the screen's edge.
void test_meet_pets_span_narrowest_to_widest(void) {
  const Pose from = wander(Scene::Snail, 0, HZ);
  Rect narrow, wide;
  anchorFor(SPECIES[4], LOOKS[0], Scene::Snail, from, &narrow);
  anchorFor(SPECIES[4], LOOKS[1], Scene::Snail, from, &wide);
  TEST_ASSERT_TRUE(narrow.w < 70 && wide.w > 180);
  // The body is much narrower than the box on a thin animal (the flamingo's legs are in its middle), and the ground spot
  // follows the body: the snail ends by the flamingo's feet, not at its box's edge.
  const Anchor a = anchorFor(SPECIES[3], LOOKS[3], Scene::Snail, from);
  TEST_ASSERT_TRUE(a.bodyX0 - a.petX0 >= 30);
  const Pose S = meetSpot(Scene::Snail, from, a, HZ);
  TEST_ASSERT_TRUE(S.x + sizeOf(Scene::Snail).w - 1 > a.bodyX0);
}

// A missing body (petBodyBox said no): the box's sides stand in, and the moment stays on screen, clear of the tabs.
void test_meet_without_a_body(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    for (const Sp& sp : SPECIES) for (const Look& lk : LOOKS) {
      const Pose from = wander(k, 12345, HZ);
      Anchor a = anchorFor(sp, lk, k, from);
      a.body = false;
      a.bodyX0 = a.bodyY0 = a.bodyX1 = a.bodyY1 = 0;
      for (uint32_t dt = 0; dt <= 2400; dt += 100) checkMeetPose(k, meet(k, dt, from, a, HZ), "bodiless", dt, sp.name);
      a.head = false;
      a.headX = a.headY = a.headHalfW = 0;
      for (uint32_t dt = 0; dt <= 2400; dt += 100) checkMeetPose(k, meet(k, dt, from, a, HZ), "no rig", dt, sp.name);
    }
  }
}

// A missing head (petHeadAnchor said no) still gives an on-screen moment, from a head guessed from the box.
void test_meet_without_a_head(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    const Pose from = wander(k, 12345, HZ);
    Anchor a = anchorFor(SPECIES[6], LOOKS[1], k, from);
    a.head = false;
    a.headX = a.headY = a.headHalfW = 0;
    for (uint32_t dt = 0; dt <= 2400; dt += 100) checkMeetPose(k, meet(k, dt, from, a, HZ), "headless", dt, "panda");
  }
}

// Rejoin: from the hold (or a cut-short pose) back onto the wander path in about 600 ms, chasing the live wander
// clock, and exactly on it from REJOIN_MS.
void test_rejoin_lands_on_the_wander_path(void) {
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {
    const Scene k = (Scene)v;
    for (const Sp& sp : SPECIES) for (const Look& lk : LOOKS) for (uint32_t t0 = 0; t0 < 60000; t0 += 11300) {
      const Pose from0 = wander(k, t0, HZ);
      const Anchor a = anchorFor(sp, lk, k, from0);
      for (uint32_t cut : {300u, 1100u, 1900u, (uint32_t)MEET_BACK_MS}) {
        const Pose from = meet(k, cut, from0, a, HZ);
        const uint32_t tBase = t0 + 400;   // the wander clock at the rejoin's start (the moment paused it: ui/visitor's lag)
        TEST_ASSERT_TRUE(samePose(from, rejoin(k, 0, from, tBase, HZ)));
        Pose prev = from;
        for (uint32_t dt = 0; dt <= 900; dt += 10) {
          const Pose p = rejoin(k, dt, from, tBase + dt, HZ);
          checkMeetPose(k, p, "rejoin", dt, sp.name);
          TEST_ASSERT_TRUE(samePose(p, rejoin(k, stepOf(dt), from, tBase + dt, HZ)));   // one pose a step
          if (k != Scene::Frog) checkOverlap(k, prev, p);   // (cut short mid-leap, the frog drops from high up)
          prev = p;
        }
        for (uint32_t t : {tBase + REJOIN_MS, tBase + 5000, tBase + 61234})
          TEST_ASSERT_TRUE(samePose(wander(k, t, HZ), rejoin(k, REJOIN_MS, from, t, HZ)));
      }
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_sizes_are_about_32_px);
  RUN_TEST(test_ten_minutes_of_wandering_stay_clear);
  RUN_TEST(test_the_tap_move_stays_clear_and_ends_where_it_began);
  RUN_TEST(test_it_leaves_by_the_nearest_edge_within_a_few_seconds);
  RUN_TEST(test_the_puddle_spot_is_clear);
  RUN_TEST(test_meet_stays_on_screen_and_keeps_the_beat);
  RUN_TEST(test_meet_pets_span_narrowest_to_widest);
  RUN_TEST(test_meet_without_a_head);
  RUN_TEST(test_meet_without_a_body);
  RUN_TEST(test_rejoin_lands_on_the_wander_path);
  return UNITY_END();
}
