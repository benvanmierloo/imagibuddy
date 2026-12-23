#include <unity.h>
#include "core/sky.h"

// Golden-reference values captured from the pre-extraction code (Story 1.1
// baseline). solarTimes/sunPos/skyPhaseFor were moved verbatim from
// ui.cpp into core/sky.cpp; these pins prove the move changed no math.

void setUp(void) {}
void tearDown(void) {}

// --- sunrise/sunset (Almanac algorithm) — project defaults (Austin-ish) ---
// lat 30.0858, lon -97.8403. tzOffsetMin is minutes east of UTC (DST included).

void test_solar_summer_solstice(void) {
  int rise, set;
  solarTimes(2026, 6, 21, 30.0858f, -97.8403f, -300, rise, set);  // CDT = UTC-5
  TEST_ASSERT_EQUAL_INT(390, rise);   // 06:30
  TEST_ASSERT_EQUAL_INT(1236, set);   // 20:36
}

void test_solar_winter_solstice(void) {
  int rise, set;
  solarTimes(2026, 12, 21, 30.0858f, -97.8403f, -360, rise, set);  // CST = UTC-6
  TEST_ASSERT_EQUAL_INT(443, rise);   // 07:23
  TEST_ASSERT_EQUAL_INT(1056, set);   // 17:36
}

// --- phase mapping across the 8 bands (R=390 6:30, S=1200 20:00) ---
void test_phase_bands(void) {
  const int R = 390, S = 1200;
  TEST_ASSERT_EQUAL_INT(PHASE_NIGHT,     skyPhaseFor(300,  R, S));  // before R-60
  TEST_ASSERT_EQUAL_INT(PHASE_DAWN,      skyPhaseFor(340,  R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_SUNRISE,   skyPhaseFor(380,  R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_MORNING,   skyPhaseFor(420,  R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_DAY,       skyPhaseFor(700,  R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_AFTERNOON, skyPhaseFor(1150, R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_SUNSET,    skyPhaseFor(1190, R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_DUSK,      skyPhaseFor(1230, R, S));
  TEST_ASSERT_EQUAL_INT(PHASE_NIGHT,     skyPhaseFor(1270, R, S));  // after S+60
}

// --- the sun's arc: low at rise, high at midday, gone at night ---
void test_sun_midday_peak(void) {
  int cx, cy;
  TEST_ASSERT_TRUE(sunPos(795, 390, 1200, cx, cy));   // day midpoint
  TEST_ASSERT_EQUAL_INT(160, cx);   // centre
  TEST_ASSERT_EQUAL_INT(50, cy);    // peak (125 - 75)
}

void test_sun_rises_low_in_the_east(void) {
  int cx, cy;
  TEST_ASSERT_TRUE(sunPos(390, 390, 1200, cx, cy));   // exactly at rise
  TEST_ASSERT_EQUAL_INT(20, cx);    // east edge
  TEST_ASSERT_EQUAL_INT(125, cy);   // horizon base
}

void test_no_sun_at_night(void) {
  int cx, cy;
  TEST_ASSERT_FALSE(sunPos(0, 390, 1200, cx, cy));
  TEST_ASSERT_FALSE(sunPos(389, 390, 1200, cx, cy));
  TEST_ASSERT_FALSE(sunPos(1200, 390, 1200, cx, cy));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_solar_summer_solstice);
  RUN_TEST(test_solar_winter_solstice);
  RUN_TEST(test_phase_bands);
  RUN_TEST(test_sun_midday_peak);
  RUN_TEST(test_sun_rises_low_in_the_east);
  RUN_TEST(test_no_sun_at_night);
  return UNITY_END();
}
