#include <unity.h>
#include "core/tap.h"

using tap::Box;
using tap::HoldTracker;
using tap::ReleaseJudge;

void setUp(void) {}
void tearDown(void) {}

static const Box OK_KEY = {210, 196, 313, 235};

// --- ReleaseJudge (safer-choices D1) ---

void test_release_inside_counts(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 260, 215);
  j.move(262, 214);
  TEST_ASSERT_TRUE(j.inside());
  TEST_ASSERT_TRUE(j.release());
}

void test_release_outside_does_not(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 220, 215);
  j.move(200, 215);
  j.move(180, 215);
  TEST_ASSERT_FALSE(j.inside());
  TEST_ASSERT_FALSE(j.release());
}

void test_the_margin_is_8_px(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 212, 215);
  j.move(OK_KEY.x1 - 8, 215);
  TEST_ASSERT_TRUE(j.release());
  j.press(OK_KEY, 212, 215);
  j.move(OK_KEY.x1 - 9, 215);
  TEST_ASSERT_FALSE(j.release());
  j.press(OK_KEY, 300, 230);
  j.move(OK_KEY.x2 + 8, OK_KEY.y2 + 8);
  TEST_ASSERT_TRUE(j.release());
}

void test_press_elsewhere_and_lift_on_the_box(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 150, 215);
  j.move(185, 215);
  j.move(220, 215);
  j.move(250, 215);
  TEST_ASSERT_FALSE(j.inside());
  TEST_ASSERT_FALSE(j.release());
}

void test_one_jump_as_the_finger_lifts_is_a_glitch(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 260, 215);
  j.move(261, 215);
  j.move(111, 215);   // 150 px away, and then the release
  TEST_ASSERT_TRUE(j.inside());
  TEST_ASSERT_TRUE(j.release());
}

void test_one_jump_halfway_is_a_glitch_too(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 260, 215);
  j.move(110, 60);
  j.move(261, 216);   // back where it was, and lifted at once
  TEST_ASSERT_TRUE(j.release());
}

void test_a_jump_onto_the_box_does_not_press_it(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 215, 215);
  j.move(195, 215);
  j.move(175, 215);
  j.move(260, 215);   // off the button, then a wild sample on it
  TEST_ASSERT_FALSE(j.release());
}

void test_a_real_slide_of_several_samples(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 260, 215);
  for (int x = 250; x >= 100; x -= 10) j.move(x, 215);
  TEST_ASSERT_FALSE(j.release());
}

void test_a_fast_slide_with_big_steps(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 260, 215);
  j.move(200, 215);   // 60 px: not believed yet ...
  TEST_ASSERT_TRUE(j.inside());
  j.move(165, 215);   // ... confirmed by the next one
  TEST_ASSERT_FALSE(j.inside());
  TEST_ASSERT_FALSE(j.release());
}

// While a game draws, the panel is read only every 50 ms or so: a quick swipe is a few samples, each far from the last.
void test_a_swipe_read_only_now_and_then(void) {
  const Box close = {274, 2, 317, 45};
  ReleaseJudge j;
  j.press(close, 296, 24);
  j.move(245, 60);
  j.move(190, 100);
  TEST_ASSERT_FALSE(j.inside());
  j.move(130, 120);
  TEST_ASSERT_FALSE(j.release());
}

void test_back_on_the_box_counts_again(void) {
  ReleaseJudge j;
  j.press(OK_KEY, 215, 215);
  j.move(190, 215);
  TEST_ASSERT_FALSE(j.inside());
  j.move(220, 215);
  TEST_ASSERT_TRUE(j.inside());
  TEST_ASSERT_TRUE(j.release());
}

void test_a_release_needs_a_press(void) {
  ReleaseJudge j;
  TEST_ASSERT_FALSE(j.release());
  j.press(OK_KEY, 260, 215);
  TEST_ASSERT_TRUE(j.release());
  TEST_ASSERT_FALSE(j.release());   // once
  j.press(OK_KEY, 260, 215);
  j.cancel();
  TEST_ASSERT_FALSE(j.release());
}

// --- HoldTracker (safer-choices D7) ---

// Feed `ms` of one state in 10 ms steps, `t` moves along; true when the hold completed in it.
static bool feed(HoldTracker& h, bool touching, bool inArea, uint32_t ms, uint32_t& t) {
  bool done = false;
  for (uint32_t i = 0; i < ms; i += 10) { done |= h.update(touching, inArea, t); t += 10; }
  return done;
}

void test_hold_completes_once_after_3_s(void) {
  HoldTracker h;
  uint32_t t = 5000;
  TEST_ASSERT_FALSE(feed(h, true, true, 3000, t));
  TEST_ASSERT_TRUE(h.holding());
  TEST_ASSERT_TRUE(feed(h, true, true, 10, t));
  TEST_ASSERT_FALSE(h.holding());
  TEST_ASSERT_FALSE(feed(h, true, true, 5000, t));   // the same touch: not again
}

void test_hold_survives_a_100_ms_dropout(void) {
  HoldTracker h;
  uint32_t t = 0;
  TEST_ASSERT_FALSE(feed(h, true, true, 1500, t));
  TEST_ASSERT_FALSE(feed(h, false, false, 100, t));
  TEST_ASSERT_TRUE(h.holding());
  TEST_ASSERT_TRUE(feed(h, true, true, 1500, t));
}

void test_hold_ends_at_a_200_ms_dropout(void) {
  HoldTracker h;
  uint32_t t = 0;
  TEST_ASSERT_FALSE(feed(h, true, true, 1500, t));
  TEST_ASSERT_FALSE(feed(h, false, false, 200, t));
  TEST_ASSERT_FALSE(h.holding());
  TEST_ASSERT_FALSE(feed(h, true, true, 2900, t));   // a new hold: it needs its own 3 s
  TEST_ASSERT_TRUE(feed(h, true, true, 200, t));
}

void test_long_dropout_between_two_updates(void) {
  HoldTracker h;
  h.update(true, true, 1000);
  h.update(false, false, 2000);
  TEST_ASSERT_FALSE(h.update(true, true, 4100));     // 2.1 s without contact: not one 3.1 s hold
  TEST_ASSERT_TRUE(h.holding());
}

void test_hold_that_began_outside(void) {
  HoldTracker h;
  uint32_t t = 0;
  TEST_ASSERT_FALSE(feed(h, true, false, 500, t));
  TEST_ASSERT_FALSE(feed(h, true, true, 5000, t));
  TEST_ASSERT_FALSE(h.holding());
  TEST_ASSERT_FALSE(feed(h, false, false, 100, t));  // a contact drop on the area is still that touch
  TEST_ASSERT_FALSE(feed(h, true, true, 5000, t));
  TEST_ASSERT_FALSE(h.holding());
  TEST_ASSERT_FALSE(feed(h, false, false, 200, t));  // lifted
  TEST_ASSERT_TRUE(feed(h, true, true, 3010, t));
}

void test_hold_that_slides_off(void) {
  HoldTracker h;
  uint32_t t = 0;
  TEST_ASSERT_FALSE(feed(h, true, true, 1000, t));
  TEST_ASSERT_FALSE(feed(h, true, false, 100, t));   // jitter over the edge
  TEST_ASSERT_TRUE(h.holding());
  TEST_ASSERT_FALSE(feed(h, true, true, 100, t));
  TEST_ASSERT_FALSE(feed(h, true, false, 300, t));   // really off
  TEST_ASSERT_FALSE(h.holding());
  TEST_ASSERT_FALSE(feed(h, true, true, 5000, t));   // back on it: that touch is spent
}

void test_hold_let_go_at_2_s(void) {
  HoldTracker h;
  uint32_t t = 0;
  TEST_ASSERT_FALSE(feed(h, true, true, 2000, t));
  TEST_ASSERT_TRUE(h.holding());
  TEST_ASSERT_FALSE(feed(h, false, false, 1500, t));
  TEST_ASSERT_FALSE(h.holding());
}

void test_hold_across_the_millis_wrap(void) {
  HoldTracker h;
  uint32_t t = 0xFFFFFFFFu - 1000;
  TEST_ASSERT_FALSE(feed(h, true, true, 3000, t));
  TEST_ASSERT_TRUE(feed(h, true, true, 10, t));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_release_inside_counts);
  RUN_TEST(test_release_outside_does_not);
  RUN_TEST(test_the_margin_is_8_px);
  RUN_TEST(test_press_elsewhere_and_lift_on_the_box);
  RUN_TEST(test_one_jump_as_the_finger_lifts_is_a_glitch);
  RUN_TEST(test_one_jump_halfway_is_a_glitch_too);
  RUN_TEST(test_a_jump_onto_the_box_does_not_press_it);
  RUN_TEST(test_a_real_slide_of_several_samples);
  RUN_TEST(test_a_fast_slide_with_big_steps);
  RUN_TEST(test_a_swipe_read_only_now_and_then);
  RUN_TEST(test_back_on_the_box_counts_again);
  RUN_TEST(test_a_release_needs_a_press);
  RUN_TEST(test_hold_completes_once_after_3_s);
  RUN_TEST(test_hold_survives_a_100_ms_dropout);
  RUN_TEST(test_hold_ends_at_a_200_ms_dropout);
  RUN_TEST(test_long_dropout_between_two_updates);
  RUN_TEST(test_hold_that_began_outside);
  RUN_TEST(test_hold_that_slides_off);
  RUN_TEST(test_hold_let_go_at_2_s);
  RUN_TEST(test_hold_across_the_millis_wrap);
  return UNITY_END();
}
