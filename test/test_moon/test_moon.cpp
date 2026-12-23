#include <unity.h>
#include "core/moon.h"

// UTC seconds of a day in January 2027 at an hour.
static int64_t jan27(int day, int hour) { return 1798761600LL + (int64_t)(day - 1) * 86400 + hour * 3600; }

void setUp(void) {}
void tearDown(void) {}

// Share of the disc that is lit, measured over its middle row.
static float litShare(float p) { const moon::Span s = moon::lit(p, 1.0f); return (s.to - s.from) / 2; }

void test_the_four_quarters_of_january_2027(void) {
  const float nw = moon::phase(jan27(7, 20)), first = moon::phase(jan27(15, 20)), full = moon::phase(jan27(22, 20)), last = moon::phase(jan27(29, 20));
  TEST_ASSERT_TRUE(nw < 0.03f || nw > 0.97f);
  TEST_ASSERT_FLOAT_WITHIN(0.03f, 0.25f, first);
  TEST_ASSERT_FLOAT_WITHIN(0.03f, 0.50f, full);
  TEST_ASSERT_FLOAT_WITHIN(0.03f, 0.75f, last);
  TEST_ASSERT_TRUE(litShare(nw) < 0.02f);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.5f, litShare(first));
  TEST_ASSERT_TRUE(litShare(full) > 0.98f);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.5f, litShare(last));
}

void test_right_half_while_growing_left_half_while_shrinking(void) {
  const moon::Span g = moon::lit(0.25f, 16), s = moon::lit(0.75f, 16);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0, g.from);  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16, g.to);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -16, s.from); TEST_ASSERT_FLOAT_WITHIN(0.01f, 0, s.to);
}

void test_grows_until_full_then_shrinks(void) {
  float before = litShare(moon::phase(jan27(8, 20)));
  for (int d = 9; d <= 21; d++) { const float x = litShare(moon::phase(jan27(d, 20))); TEST_ASSERT_TRUE(x > before); before = x; }
  before = litShare(moon::phase(jan27(23, 20)));
  for (int d = 24; d <= 31; d++) { const float x = litShare(moon::phase(jan27(d, 20))); TEST_ASSERT_TRUE(x < before); before = x; }
}

void test_no_jump_over_a_year_end(void) {
  float before = moon::phase(jan27(1, 0) - 3 * 86400);
  for (int h = -71; h <= 72; h++) {
    const float p = moon::phase(jan27(1, 0) + h * 3600);
    float step = p - before;
    if (step < -0.5f) step += 1;          // past a new moon
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 1 / (29.530588853f * 24), step);
    before = p;
  }
}

void test_always_in_range(void) {
  for (int64_t t = -3000000000LL; t < 4200000000LL; t += 7654321) {
    const float p = moon::phase(t);
    TEST_ASSERT_TRUE(p >= 0 && p < 1);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_the_four_quarters_of_january_2027);
  RUN_TEST(test_right_half_while_growing_left_half_while_shrinking);
  RUN_TEST(test_grows_until_full_then_shrinks);
  RUN_TEST(test_no_jump_over_a_year_end);
  RUN_TEST(test_always_in_range);
  return UNITY_END();
}
