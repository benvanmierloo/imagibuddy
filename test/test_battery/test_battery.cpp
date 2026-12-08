#include <unity.h>
#include "core/battery.h"

using battery::Level;
using battery::Monitor;
using battery::percentFromMv;

void setUp(void) {}
void tearDown(void) {}

// Readings used below (mV -> percent on the table): 3900 -> 64, 3700 -> 27, 3695 -> 26,
// 3690 -> 25, 3685 -> 24, 3680 -> 23, 3670 -> 21, 3660 -> 19, 3655 -> 18, 3633 -> 15,
// 3632 -> 14, 3620 -> 13, 3600 -> 10, 3440 -> 0.
static const int OK_MV = 3900;

static uint32_t g_now = 0;

// n readings of the same value, 30 s apart, clean spread.
static void feed(Monitor& m, int mv, int n = 1, int spread = 5) {
  for (int i = 0; i < n; i++) { g_now += 30000; m.feed(mv, spread, g_now); }
}

// A Monitor settled by a boot burst of three readings at `mv` (lands straight in that level).
static Monitor settledAt(int mv) {
  Monitor m;
  feed(m, mv, battery::RUN_READINGS);
  return m;
}

// --- Table ----------------------------------------------------------------------------

void test_table_end_points_and_midpoint(void) {
  TEST_ASSERT_EQUAL(100, percentFromMv(4200));
  TEST_ASSERT_EQUAL(100, percentFromMv(4350));   // clamps above full
  TEST_ASSERT_EQUAL(0,   percentFromMv(3450));
  TEST_ASSERT_EQUAL(0,   percentFromMv(3000));   // clamps below empty
  TEST_ASSERT_EQUAL(0,   percentFromMv(-5));
  TEST_ASSERT_EQUAL(64,  percentFromMv(3900));   // a table point
  TEST_ASSERT_EQUAL(18,  percentFromMv(3655));   // midpoint of 3650..3700, rounded
  TEST_ASSERT_EQUAL(13,  percentFromMv(3620));   // 12.8 rounds up
  TEST_ASSERT_EQUAL(19,  percentFromMv(3660));
  TEST_ASSERT_EQUAL(20,  percentFromMv(3665));
}

void test_table_hits_every_point_and_is_monotonic(void) {
  for (int i = 0; i < battery::CURVE_POINTS; i++)
    TEST_ASSERT_EQUAL(battery::CURVE[i].percent, percentFromMv(battery::CURVE[i].mv));
  int prev = percentFromMv(3000);
  for (int mv = 3001; mv <= 4400; mv++) {
    const int p = percentFromMv(mv);
    TEST_ASSERT_TRUE(p >= prev);
    TEST_ASSERT_TRUE(p >= 0 && p <= 100);
    prev = p;
  }
}

void test_level_names(void) {
  TEST_ASSERT_EQUAL_STRING("Unknown", battery::levelName(Level::Unknown));
  TEST_ASSERT_EQUAL_STRING("Ok",      battery::levelName(Level::Ok));
  TEST_ASSERT_EQUAL_STRING("Low",     battery::levelName(Level::Low));
  TEST_ASSERT_EQUAL_STRING("VeryLow", battery::levelName(Level::VeryLow));
  TEST_ASSERT_EQUAL_STRING("Empty",   battery::levelName(Level::Empty));
}

// --- Debounce -------------------------------------------------------------------------

void test_debounce_two_low_then_normal_stays_ok(void) {
  Monitor m = settledAt(OK_MV);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  feed(m, 3655, 2);
  feed(m, OK_MV);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_debounce_three_in_a_row_make_low(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3655, 2);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  feed(m, 3655);
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  TEST_ASSERT_EQUAL(18, m.percent());
}

void test_debounce_a_normal_reading_restarts_the_run(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3655, 2); feed(m, OK_MV); feed(m, 3655, 2);   // low low ok low low: never 3 in a row
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  feed(m, 3655);                                        // now low low low
  TEST_ASSERT_EQUAL(Level::Low, m.level());
}

void test_a_busy_moment_dip_is_ignored(void) {
  Monitor m = settledAt(3700);                          // 27%
  feed(m, 3655);                                        // one reading would count as 18%
  feed(m, 3700, 5);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_two_runs_of_two_make_no_level(void) {
  Monitor m = settledAt(OK_MV);
  for (int i = 0; i < 5; i++) { feed(m, 3655, 2); feed(m, OK_MV); }
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

// --- Exit margin ----------------------------------------------------------------------

void test_exit_margin_low_stays_until_25_percent(void) {
  Monitor m = settledAt(3660);                          // 19%: Low from the start
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  feed(m, 3670, 3);                                     // 21%
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  feed(m, 3685, 3);                                     // 24%: still inside the margin
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  feed(m, 3695, 3);                                     // 26%
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_exit_margin_25_percent_exactly_leaves(void) {
  Monitor m = settledAt(3660);
  feed(m, 3690, 3);                                     // 25% = threshold 20 + 5 points
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_exit_margin_every_reading_of_the_run_must_clear_it(void) {
  Monitor m = settledAt(3660);
  feed(m, 3695, 2); feed(m, 3670);                      // 26 26 21
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  feed(m, 3695, 2);                                     // 21 26 26 : the 21 is still in the window
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  feed(m, 3695);                                        // 26 26 26
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_no_flapping_around_the_low_threshold(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3655, 3);                                     // Low at 18%
  for (int i = 0; i < 10; i++) { feed(m, 3665, 2); feed(m, 3655); }   // 20% / 20% / 18% hover
  TEST_ASSERT_EQUAL(Level::Low, m.level());
}

void test_very_low_exit_margin(void) {
  Monitor m = settledAt(3620);                          // 13%: VeryLow
  TEST_ASSERT_EQUAL(Level::VeryLow, m.level());
  feed(m, 3633, 3);                                     // 15%: not past 15 + 5
  TEST_ASSERT_EQUAL(Level::VeryLow, m.level());
  feed(m, 3670, 3);                                     // 21%: leaves VeryLow, not yet 25 for Low
  TEST_ASSERT_EQUAL(Level::Low, m.level());
}

// --- Order ----------------------------------------------------------------------------

void test_order_empty_from_ok_by_three_readings(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3440, 2);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  feed(m, 3440);
  TEST_ASSERT_EQUAL(Level::Empty, m.level());           // straight from Ok, not via Low
  TEST_ASSERT_EQUAL(0, m.percent());
}

void test_order_empty_is_checked_at_3450_mV_inclusive(void) {
  Monitor a = settledAt(OK_MV);
  feed(a, 3450, 3);
  TEST_ASSERT_EQUAL(Level::Empty, a.level());
  Monitor b = settledAt(OK_MV);
  feed(b, 3451, 3);                                     // 0% on the table, but above the cut-off
  TEST_ASSERT_EQUAL(Level::Low, b.level());
}

void test_order_empty_from_low_and_very_low(void) {
  Monitor l = settledAt(3655);
  TEST_ASSERT_EQUAL(Level::Low, l.level());
  feed(l, 3440, 3);
  TEST_ASSERT_EQUAL(Level::Empty, l.level());
  Monitor v = settledAt(3620);
  TEST_ASSERT_EQUAL(Level::VeryLow, v.level());
  feed(v, 3440, 3);
  TEST_ASSERT_EQUAL(Level::Empty, v.level());
}

void test_order_mixed_low_readings_step_to_low_not_empty(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3440); feed(m, 3620); feed(m, 3440);          // all below Low, but not all at Empty
  TEST_ASSERT_EQUAL(Level::Low, m.level());
}

void test_order_one_step_down_per_run(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3620, 3);                                     // 13% is below both thresholds ...
  TEST_ASSERT_EQUAL(Level::Low, m.level());             // ... but one step per run
  feed(m, 3620, 2);
  TEST_ASSERT_EQUAL(Level::Low, m.level());             // the next step needs a fresh run
  feed(m, 3620);
  TEST_ASSERT_EQUAL(Level::VeryLow, m.level());
}

void test_order_empty_is_left_only_at_3600_mV_times_three(void) {
  Monitor m = settledAt(3440);
  TEST_ASSERT_EQUAL(Level::Empty, m.level());
  feed(m, 3590, 5);                                     // 9%: better, still Empty
  TEST_ASSERT_EQUAL(Level::Empty, m.level());
  feed(m, 3600, 2);
  TEST_ASSERT_EQUAL(Level::Empty, m.level());           // two are not enough
  feed(m, 3590);
  feed(m, 3600, 2);                                     // 3590 3600 3600
  TEST_ASSERT_EQUAL(Level::Empty, m.level());           // the 3590 is still in the window
  feed(m, 3600);
  TEST_ASSERT_NOT_EQUAL(Level::Empty, m.level());       // 3600 3600 3600
}

// --- Rising by many steps (the recovery rule) -----------------------------------------

void test_rise_from_empty_lands_where_the_run_supports(void) {
  Monitor a = settledAt(3440);
  feed(a, 3600, 3);                                     // 10%: clears Empty, not the VeryLow margin
  TEST_ASSERT_EQUAL(Level::VeryLow, a.level());

  Monitor b = settledAt(3440);
  feed(b, 3680, 3);                                     // 23%: clears Empty and VeryLow (20), not Low (25)
  TEST_ASSERT_EQUAL(Level::Low, b.level());

  Monitor c = settledAt(3440);
  feed(c, 3900, 3);                                     // 64%: clears every margin at once
  TEST_ASSERT_EQUAL(Level::Ok, c.level());
}

void test_rise_the_weakest_reading_of_the_run_governs(void) {
  Monitor m = settledAt(3440);
  feed(m, 3900, 2); feed(m, 3600);                      // 64 64 10
  TEST_ASSERT_EQUAL(Level::VeryLow, m.level());
}

void test_rise_from_very_low_to_ok_in_one_run(void) {
  Monitor m = settledAt(3620);
  feed(m, 3900, 3);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_rise_next_step_needs_a_fresh_run(void) {
  Monitor m = settledAt(3440);
  feed(m, 3600, 3);                                     // -> VeryLow
  TEST_ASSERT_EQUAL(Level::VeryLow, m.level());
  feed(m, 3900, 2);                                     // the 3600s are gone from the run, 2 are not 3
  TEST_ASSERT_EQUAL(Level::VeryLow, m.level());
  feed(m, 3900);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_rise_then_a_dip_does_not_flap_back_down(void) {
  Monitor m = settledAt(3440);
  feed(m, 3900, 3);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  feed(m, 3440, 2);                                     // two empty-looking readings: no Empty
  feed(m, 3900);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

// --- Plausibility ---------------------------------------------------------------------

void test_unknown_percent_is_minus_one(void) {
  Monitor m;
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  TEST_ASSERT_EQUAL(-1, m.percent());
  TEST_ASSERT_EQUAL(0, m.mv());
}

void test_plausibility_out_of_range_three_times_is_unknown(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 2500, 2);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());              // two are not enough
  TEST_ASSERT_EQUAL(64, m.percent());
  feed(m, 2500);
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  TEST_ASSERT_EQUAL(-1, m.percent());
  TEST_ASSERT_EQUAL(0, m.mv());
}

void test_plausibility_wild_spread_three_times_is_unknown(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, OK_MV, 3, 300);                               // a fine mean, but jumping about
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  TEST_ASSERT_EQUAL(-1, m.percent());
}

void test_plausibility_three_plausible_readings_leave_unknown(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 2500, 3);
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  feed(m, OK_MV, 2);
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  feed(m, OK_MV);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  TEST_ASSERT_EQUAL(64, m.percent());
}

void test_plausibility_bounds_are_inclusive(void) {
  Monitor lo; feed(lo, 2800, 3);                        // lowest plausible, far under Empty
  TEST_ASSERT_EQUAL(Level::Empty, lo.level());
  Monitor hi; feed(hi, 4500, 3);                        // highest plausible
  TEST_ASSERT_EQUAL(Level::Ok, hi.level());
  TEST_ASSERT_EQUAL(100, hi.percent());
  Monitor under; feed(under, 2799, 3);
  TEST_ASSERT_EQUAL(Level::Unknown, under.level());
  Monitor over; feed(over, 4501, 3);
  TEST_ASSERT_EQUAL(Level::Unknown, over.level());
  Monitor s150; feed(s150, OK_MV, 3, 150);              // spread <= 150 is fine
  TEST_ASSERT_EQUAL(Level::Ok, s150.level());
  Monitor s151; feed(s151, OK_MV, 3, 151);
  TEST_ASSERT_EQUAL(Level::Unknown, s151.level());
}

void test_plausibility_a_good_reading_breaks_the_implausible_run(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 2500, 2); feed(m, OK_MV); feed(m, 2500, 2);   // bad bad ok bad bad
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_plausibility_an_implausible_reading_breaks_a_down_run(void) {
  Monitor m = settledAt(OK_MV);
  feed(m, 3655, 2); feed(m, 2500); feed(m, 3655, 2);    // low low BAD low low
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
  feed(m, 3655);                                        // three in a row since the bad one
  TEST_ASSERT_EQUAL(Level::Low, m.level());
}

void test_plausibility_an_implausible_reading_breaks_an_up_run(void) {
  Monitor m = settledAt(3660);                          // Low
  feed(m, 3900, 2); feed(m, OK_MV, 1, 300); feed(m, 3900);   // 64 64 BAD(spread) 64
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  feed(m, 3900, 2);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_plausibility_unknown_never_warns(void) {
  Monitor m;
  feed(m, 2500, 10);                                    // no cell, whatever happens
  feed(m, 3440, 2, 400);
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  TEST_ASSERT_EQUAL(-1, m.percent());
}

// --- Start ----------------------------------------------------------------------------

void test_start_is_unknown_until_three_readings(void) {
  Monitor m;
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  feed(m, OK_MV, 2);
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  TEST_ASSERT_EQUAL(-1, m.percent());
  feed(m, OK_MV);
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_start_three_empty_readings_land_straight_in_empty(void) {
  Monitor m;
  feed(m, 3440, 2);
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  feed(m, 3440);
  TEST_ASSERT_EQUAL(Level::Empty, m.level());
  TEST_ASSERT_EQUAL(0, m.percent());
}

void test_start_lands_in_the_level_the_latest_reading_gives(void) {
  Monitor low; feed(low, 3655, 3);
  TEST_ASSERT_EQUAL(Level::Low, low.level());           // no walk down from Ok
  Monitor vlow; feed(vlow, 3620, 3);
  TEST_ASSERT_EQUAL(Level::VeryLow, vlow.level());
  Monitor mixed; feed(mixed, OK_MV, 2); feed(mixed, 3655);   // 64 64 18: the latest decides
  TEST_ASSERT_EQUAL(Level::Low, mixed.level());
}

void test_start_after_unknown_forgets_the_old_level(void) {
  Monitor m = settledAt(3440);
  TEST_ASSERT_EQUAL(Level::Empty, m.level());
  feed(m, 2500, 3);                                     // cell gone
  TEST_ASSERT_EQUAL(Level::Unknown, m.level());
  feed(m, OK_MV, 3);                                    // a new cell
  TEST_ASSERT_EQUAL(Level::Ok, m.level());
}

void test_mv_and_percent_follow_the_latest_reading(void) {
  Monitor m = settledAt(3655);                          // Low, held by hysteresis
  feed(m, 3670);                                        // 21%: level stays Low, number moves
  TEST_ASSERT_EQUAL(Level::Low, m.level());
  TEST_ASSERT_EQUAL(3670, m.mv());
  TEST_ASSERT_EQUAL(21, m.percent());
}

// --- The picker icon (design D4) -----------------------------------------------------------

void test_icon_steps_follow_the_four_bands(void) {
  TEST_ASSERT_EQUAL(4, battery::iconSteps(100));
  TEST_ASSERT_EQUAL(4, battery::iconSteps(75));
  TEST_ASSERT_EQUAL(3, battery::iconSteps(74));
  TEST_ASSERT_EQUAL(3, battery::iconSteps(64));   // 3900 mV: the device check's three steps
  TEST_ASSERT_EQUAL(3, battery::iconSteps(50));
  TEST_ASSERT_EQUAL(2, battery::iconSteps(49));
  TEST_ASSERT_EQUAL(2, battery::iconSteps(25));
  TEST_ASSERT_EQUAL(1, battery::iconSteps(24));
  TEST_ASSERT_EQUAL(1, battery::iconSteps(18));   // 3655 mV: the device check's one step
  TEST_ASSERT_EQUAL(1, battery::iconSteps(1));
  TEST_ASSERT_EQUAL(0, battery::iconSteps(0));
  TEST_ASSERT_EQUAL(0, battery::iconSteps(-1));   // Unknown
}

void test_icon_tone_green_above_40_orange_from_there_down(void) {
  using battery::Tone;
  TEST_ASSERT_EQUAL(Tone::Green,  battery::iconTone(Level::Ok, 64));
  TEST_ASSERT_EQUAL(Tone::Green,  battery::iconTone(Level::Ok, 41));
  TEST_ASSERT_EQUAL(Tone::Orange, battery::iconTone(Level::Ok, 40));
  TEST_ASSERT_EQUAL(Tone::Orange, battery::iconTone(Level::Ok, 20));
  TEST_ASSERT_EQUAL(Tone::Orange, battery::iconTone(Level::Ok, 18));   // still Ok: the level has not debounced yet
}

void test_icon_tone_is_red_from_low_down_and_none_when_unknown(void) {
  using battery::Tone;
  TEST_ASSERT_EQUAL(Tone::Red,  battery::iconTone(Level::Low, 18));
  TEST_ASSERT_EQUAL(Tone::Red,  battery::iconTone(Level::Low, 24));      // rising, still Low: red until the margin clears
  TEST_ASSERT_EQUAL(Tone::Red,  battery::iconTone(Level::VeryLow, 13));
  TEST_ASSERT_EQUAL(Tone::Red,  battery::iconTone(Level::Empty, 0));
  TEST_ASSERT_EQUAL(Tone::None, battery::iconTone(Level::Unknown, -1));
  TEST_ASSERT_EQUAL_STRING("orange", battery::toneName(Tone::Orange));
}

void test_icon_follows_a_settled_monitor(void) {
  const Monitor ok = settledAt(3900);   // 64% Ok
  TEST_ASSERT_EQUAL(3, battery::iconSteps(ok.percent()));
  TEST_ASSERT_EQUAL(battery::Tone::Green, battery::iconTone(ok.level(), ok.percent()));
  const Monitor low = settledAt(3655);  // 18% Low
  TEST_ASSERT_EQUAL(1, battery::iconSteps(low.percent()));
  TEST_ASSERT_EQUAL(battery::Tone::Red, battery::iconTone(low.level(), low.percent()));
  const Monitor none;                   // Unknown
  TEST_ASSERT_EQUAL(battery::Tone::None, battery::iconTone(none.level(), none.percent()));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_table_end_points_and_midpoint);
  RUN_TEST(test_table_hits_every_point_and_is_monotonic);
  RUN_TEST(test_level_names);
  RUN_TEST(test_debounce_two_low_then_normal_stays_ok);
  RUN_TEST(test_debounce_three_in_a_row_make_low);
  RUN_TEST(test_debounce_a_normal_reading_restarts_the_run);
  RUN_TEST(test_a_busy_moment_dip_is_ignored);
  RUN_TEST(test_two_runs_of_two_make_no_level);
  RUN_TEST(test_exit_margin_low_stays_until_25_percent);
  RUN_TEST(test_exit_margin_25_percent_exactly_leaves);
  RUN_TEST(test_exit_margin_every_reading_of_the_run_must_clear_it);
  RUN_TEST(test_no_flapping_around_the_low_threshold);
  RUN_TEST(test_very_low_exit_margin);
  RUN_TEST(test_order_empty_from_ok_by_three_readings);
  RUN_TEST(test_order_empty_is_checked_at_3450_mV_inclusive);
  RUN_TEST(test_order_empty_from_low_and_very_low);
  RUN_TEST(test_order_mixed_low_readings_step_to_low_not_empty);
  RUN_TEST(test_order_one_step_down_per_run);
  RUN_TEST(test_order_empty_is_left_only_at_3600_mV_times_three);
  RUN_TEST(test_rise_from_empty_lands_where_the_run_supports);
  RUN_TEST(test_rise_the_weakest_reading_of_the_run_governs);
  RUN_TEST(test_rise_from_very_low_to_ok_in_one_run);
  RUN_TEST(test_rise_next_step_needs_a_fresh_run);
  RUN_TEST(test_rise_then_a_dip_does_not_flap_back_down);
  RUN_TEST(test_unknown_percent_is_minus_one);
  RUN_TEST(test_plausibility_out_of_range_three_times_is_unknown);
  RUN_TEST(test_plausibility_wild_spread_three_times_is_unknown);
  RUN_TEST(test_plausibility_three_plausible_readings_leave_unknown);
  RUN_TEST(test_plausibility_bounds_are_inclusive);
  RUN_TEST(test_plausibility_a_good_reading_breaks_the_implausible_run);
  RUN_TEST(test_plausibility_an_implausible_reading_breaks_a_down_run);
  RUN_TEST(test_plausibility_an_implausible_reading_breaks_an_up_run);
  RUN_TEST(test_plausibility_unknown_never_warns);
  RUN_TEST(test_start_is_unknown_until_three_readings);
  RUN_TEST(test_start_three_empty_readings_land_straight_in_empty);
  RUN_TEST(test_start_lands_in_the_level_the_latest_reading_gives);
  RUN_TEST(test_start_after_unknown_forgets_the_old_level);
  RUN_TEST(test_mv_and_percent_follow_the_latest_reading);
  RUN_TEST(test_icon_steps_follow_the_four_bands);
  RUN_TEST(test_icon_tone_green_above_40_orange_from_there_down);
  RUN_TEST(test_icon_tone_is_red_from_low_down_and_none_when_unknown);
  RUN_TEST(test_icon_follows_a_settled_monitor);
  return UNITY_END();
}
