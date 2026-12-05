#include <unity.h>
#include "core/meter.h"

void setUp(void) {}
void tearDown(void) {}

static const int W = 30;     // the bar width in hud.cpp
static const int LOW = 30;   // Pet::LOW_THRESHOLD

void test_meter_zero_is_empty(void) {
  TEST_ASSERT_EQUAL_INT(0, meterFillPx(0, W));
}

void test_meter_one_is_a_stub(void) {
  TEST_ASSERT_EQUAL_INT(METER_MIN_STUB, meterFillPx(1, W));
  TEST_ASSERT_TRUE(meterFillPx(1, W) > 0);
}

void test_meter_full_is_the_whole_track(void) {
  TEST_ASSERT_EQUAL_INT(W, meterFillPx(100, W));
}

void test_meter_half(void) {
  TEST_ASSERT_EQUAL_INT(W / 2, meterFillPx(50, W));
  TEST_ASSERT_EQUAL_INT(16, meterFillPx(50, 32));
}

void test_meter_progress_is_visible(void) {
  TEST_ASSERT_TRUE(meterFillPx(90, W) < meterFillPx(100, W));
  TEST_ASSERT_EQUAL_INT(27, meterFillPx(90, W));
}

void test_meter_never_shrinks_as_value_grows(void) {
  int prev = 0;
  for (int v = 0; v <= 100; v++) {
    const int px = meterFillPx(v, W);
    TEST_ASSERT_TRUE(px >= prev);
    TEST_ASSERT_TRUE(px <= W);
    prev = px;
  }
}

void test_meter_clamped(void) {
  TEST_ASSERT_EQUAL_INT(W, meterFillPx(101, W));
  TEST_ASSERT_EQUAL_INT(W, meterFillPx(255, W));
  TEST_ASSERT_EQUAL_INT(0, meterFillPx(-5, W));
}

void test_meter_stub_never_exceeds_the_track(void) {
  TEST_ASSERT_EQUAL_INT(2, meterFillPx(1, 2));
  TEST_ASSERT_EQUAL_INT(0, meterFillPx(50, 0));
}

void test_meter_levels_at_the_boundaries(void) {
  TEST_ASSERT_TRUE(meterLevel(29, LOW) == MeterLevel::Low);
  TEST_ASSERT_TRUE(meterLevel(30, LOW) == MeterLevel::Mid);
  TEST_ASSERT_TRUE(meterLevel(59, LOW) == MeterLevel::Mid);
  TEST_ASSERT_TRUE(meterLevel(60, LOW) == MeterLevel::Ok);
}

void test_meter_levels_at_the_ends(void) {
  TEST_ASSERT_TRUE(meterLevel(0, LOW) == MeterLevel::Low);
  TEST_ASSERT_TRUE(meterLevel(1, LOW) == MeterLevel::Low);
  TEST_ASSERT_TRUE(meterLevel(100, LOW) == MeterLevel::Ok);
  TEST_ASSERT_TRUE(meterLevel(255, LOW) == MeterLevel::Ok);
  TEST_ASSERT_TRUE(meterLevel(-5, LOW) == MeterLevel::Low);
}

void test_meter_low_threshold_is_a_parameter(void) {
  TEST_ASSERT_TRUE(meterLevel(39, 40) == MeterLevel::Low);
  TEST_ASSERT_TRUE(meterLevel(40, 40) == MeterLevel::Mid);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_meter_zero_is_empty);
  RUN_TEST(test_meter_one_is_a_stub);
  RUN_TEST(test_meter_full_is_the_whole_track);
  RUN_TEST(test_meter_half);
  RUN_TEST(test_meter_progress_is_visible);
  RUN_TEST(test_meter_never_shrinks_as_value_grows);
  RUN_TEST(test_meter_clamped);
  RUN_TEST(test_meter_stub_never_exceeds_the_track);
  RUN_TEST(test_meter_levels_at_the_boundaries);
  RUN_TEST(test_meter_levels_at_the_ends);
  RUN_TEST(test_meter_low_threshold_is_a_parameter);
  return UNITY_END();
}
