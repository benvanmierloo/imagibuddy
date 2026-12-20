#include <unity.h>
#include <stdio.h>
#include <stdlib.h>
#include "core/critter.h"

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

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_sizes_are_about_32_px);
  RUN_TEST(test_ten_minutes_of_wandering_stay_clear);
  RUN_TEST(test_the_tap_move_stays_clear_and_ends_where_it_began);
  RUN_TEST(test_it_leaves_by_the_nearest_edge_within_a_few_seconds);
  RUN_TEST(test_the_puddle_spot_is_clear);
  return UNITY_END();
}
