#include <unity.h>
#include "core/care.h"

void setUp(void) {}
void tearDown(void) {}

static const int64_t FRI_2100_UTC = 1796418000;   // 2026-12-04 21:00 UTC (a Friday)
static const int64_t SAT_0730_UTC = 1796455800;   // 2026-12-05 07:30 UTC

void test_school_window_edges(void) {
  const care::Schedule s = care::defaultSchedule();
  TEST_ASSERT_TRUE(care::inSchool(s, 20261204, 5, 15 * 60 + 29));    // Fri 15:29 in
  TEST_ASSERT_FALSE(care::inSchool(s, 20261204, 5, 15 * 60 + 30));   // Fri 15:30 out (end exclusive)
  TEST_ASSERT_FALSE(care::inSchool(s, 20261205, 6, 10 * 60));        // Sat 10:00 out
  TEST_ASSERT_TRUE(care::inNight(s, 23 * 60));             // night wraps midnight
  TEST_ASSERT_FALSE(care::inNight(s, 12 * 60));
}

void test_overnight_gap_counts_only_morning(void) {
  const care::Schedule s = care::defaultSchedule();
  // 21:00 -> 07:00 is night (0), 07:00 -> 07:30 counts fully.
  TEST_ASSERT_EQUAL_UINT32(30u * 60 * 1000, care::catchUpWorldMs(s, FRI_2100_UTC, SAT_0730_UTC, 0));
}

void test_long_gap_caps_and_bad_last_seen_is_zero(void) {
  const care::Schedule s = care::defaultSchedule();
  TEST_ASSERT_EQUAL_UINT32(care::CATCHUP_CAP_MS,
                           care::catchUpWorldMs(s, FRI_2100_UTC - 2 * 86400, FRI_2100_UTC, 0));
  TEST_ASSERT_EQUAL_UINT32(0, care::catchUpWorldMs(s, SAT_0730_UTC, FRI_2100_UTC, 0));   // future
  TEST_ASSERT_EQUAL_UINT32(0, care::catchUpWorldMs(s, 0, FRI_2100_UTC, 0));              // unknown
}

// ---- nextEdgeUtc (power-saving D7) ----

// Local wall time -> UTC seconds (Hinnant's days_from_civil).
static int64_t utcOf(int y, int m, int d, int hh, int mm, int tzMin) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const int64_t days = era * 146097 + (int64_t)doe - 719468;
  return days * 86400 + hh * 3600 + mm * 60 - (int64_t)tzMin * 60;
}

void test_next_edge_weekday_morning(void) {
  const care::Schedule s = care::defaultSchedule();      // school 08:30-15:30 Mon-Fri, night 20:00-07:00
  // Fri 2026-12-04 07:30 -> school start 08:30; then school end; then bedtime.
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 4, 8, 30, 0), care::nextEdgeUtc(s, utcOf(2026, 12, 4, 7, 30, 0), 0));
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 4, 15, 30, 0), care::nextEdgeUtc(s, utcOf(2026, 12, 4, 8, 30, 0), 0));  // strictly after
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 4, 20, 0, 0), care::nextEdgeUtc(s, utcOf(2026, 12, 4, 15, 30, 0), 0));
  // the same moments in CET (+60): the edge is in local time
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 4, 8, 30, 60), care::nextEdgeUtc(s, utcOf(2026, 12, 4, 7, 30, 60), 60));
}

void test_next_edge_friday_evening_to_monday(void) {
  const care::Schedule s = care::defaultSchedule();
  const int64_t expect[] = {
    utcOf(2026, 12, 4, 20, 0, 60),  utcOf(2026, 12, 5, 7, 0, 60),   // Fri bedtime, Sat wake (no school)
    utcOf(2026, 12, 5, 20, 0, 60),  utcOf(2026, 12, 6, 7, 0, 60),   // Sat bedtime, Sun wake
    utcOf(2026, 12, 6, 20, 0, 60),  utcOf(2026, 12, 7, 7, 0, 60),   // Sun bedtime, Mon wake
    utcOf(2026, 12, 7, 8, 30, 60),  utcOf(2026, 12, 7, 15, 30, 60), // Mon school start and end
  };
  int64_t t = utcOf(2026, 12, 4, 15, 30, 60);                       // Fri school just ended
  for (int64_t want : expect) {
    t = care::nextEdgeUtc(s, t, 60);
    TEST_ASSERT_EQUAL_INT64(want, t);
  }
}

void test_next_edge_skips_holiday_range(void) {
  care::Schedule s = care::defaultSchedule();
  s.breaks[0] = {20261207, 20261209};                               // Mon-Wed off
  // Sun 20:30 -> Mon wake 07:00, then NO school start: straight to bedtime Mon 20:00 ...
  int64_t t = care::nextEdgeUtc(s, utcOf(2026, 12, 6, 20, 30, 60), 60);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 7, 7, 0, 60), t);
  t = care::nextEdgeUtc(s, t, 60);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 7, 20, 0, 60), t);
  // Wed (still break) -> Wed wake, Wed bedtime, Thu wake, then Thu school start
  t = care::nextEdgeUtc(s, utcOf(2026, 12, 9, 20, 0, 60), 60);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 10, 7, 0, 60), t);
  t = care::nextEdgeUtc(s, t, 60);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 10, 8, 30, 60), t);
}

void test_next_edge_night_wraps_midnight(void) {
  const care::Schedule s = care::defaultSchedule();
  // Sat 23:00 (night) -> Sun 07:00; Sun 00:30 -> Sun 07:00 the same day.
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 6, 7, 0, 0), care::nextEdgeUtc(s, utcOf(2026, 12, 5, 23, 0, 0), 0));
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 6, 7, 0, 0), care::nextEdgeUtc(s, utcOf(2026, 12, 6, 0, 30, 0), 0));
  // UTC is still Fri 23:30 but it is Sat 00:30 in CET: the wake edge is Sat 07:00 local
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 5, 7, 0, 60), care::nextEdgeUtc(s, utcOf(2026, 12, 4, 23, 30, 0), 60));
  // no night and no school configured: no edge
  care::Schedule none = s; none.schoolDays = 0; none.wakeMin = none.bedtimeMin;
  TEST_ASSERT_EQUAL_INT64(0, care::nextEdgeUtc(none, utcOf(2026, 12, 4, 12, 0, 0), 0));
}

// ---- per-weekday school windows (per-day-school-times D1, D2) ----
// 2026-12-09 is a Wednesday (wday 3), 12-10 a Thursday (wday 4). Default night 20:00-07:00.

static care::Schedule shortWednesday() {
  care::Schedule s = care::defaultSchedule();            // Mon-Fri 08:30-15:30 on every day
  s.schoolEndMin[3] = 12 * 60;                           // Wednesday is a half day: 08:30-12:00
  return s;
}

void test_school_short_wednesday(void) {
  const care::Schedule s = shortWednesday();
  TEST_ASSERT_TRUE(care::inSchool(s, 20261209, 3, 11 * 60 + 59));    // Wed 11:59 in
  TEST_ASSERT_FALSE(care::inSchool(s, 20261209, 3, 12 * 60));        // Wed 12:00 out (end exclusive)
  TEST_ASSERT_FALSE(care::inSchool(s, 20261209, 3, 13 * 60));        // Wed 13:00 home
  TEST_ASSERT_TRUE(care::inSchool(s, 20261210, 4, 13 * 60));         // Thu 13:00 still at school
  TEST_ASSERT_TRUE(care::inSchool(s, 20261208, 2, 13 * 60));         // Tue 13:00 still at school
  TEST_ASSERT_FALSE(care::inSchool(s, 20261209, 3, 8 * 60 + 29));    // Wed 08:29 not yet (the start is its own)
  TEST_ASSERT_TRUE(care::inSchool(s, 20261209, 3, 8 * 60 + 30));
}

void test_unticked_day_ignores_its_times(void) {
  care::Schedule s = shortWednesday();
  s.schoolDays &= (uint8_t)~(1u << 3);                   // Wednesday is no school day: its times do not matter
  TEST_ASSERT_FALSE(care::inSchool(s, 20261209, 3, 10 * 60));
  // after Tue school: Tue bedtime, Wed wake, then Wed bedtime with no Wed school edge between them
  int64_t t = care::nextEdgeUtc(s, utcOf(2026, 12, 8, 15, 30, 0), 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 8, 20, 0, 0), t);
  t = care::nextEdgeUtc(s, t, 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 7, 0, 0), t);
  t = care::nextEdgeUtc(s, t, 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 20, 0, 0), t);
}

void test_next_edge_per_day_end(void) {
  const care::Schedule s = shortWednesday();
  // Wed 10:00 -> Wed 12:00 (its own end), then bedtime, not 15:30
  int64_t t = care::nextEdgeUtc(s, utcOf(2026, 12, 9, 10, 0, 0), 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 12, 0, 0), t);
  t = care::nextEdgeUtc(s, t, 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 20, 0, 0), t);
  // Thu 10:00 -> Thu 15:30
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 10, 15, 30, 0), care::nextEdgeUtc(s, utcOf(2026, 12, 10, 10, 0, 0), 0));
  // Wed 08:00 -> Wed 08:30 start; in CET too (edges are local time)
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 8, 30, 60), care::nextEdgeUtc(s, utcOf(2026, 12, 9, 8, 0, 60), 60));
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 12, 0, 60), care::nextEdgeUtc(s, utcOf(2026, 12, 9, 10, 0, 60), 60));
}

void test_catch_up_across_short_wednesday(void) {
  const care::Schedule s = shortWednesday();              // no night overlap: 09:00-14:00 is all day time
  const int64_t off = utcOf(2026, 12, 9, 9, 0, 60), back = utcOf(2026, 12, 9, 14, 0, 60);
  // 09:00-12:00 at school (3 h x 1/4 = 45 min) + 12:00-14:00 home (2 h) = 2 h 45 min of world time
  TEST_ASSERT_EQUAL_UINT32((45u + 120u) * 60 * 1000, care::catchUpWorldMs(s, off, back, 60));
  // the same gap on a Thursday is all school (5 h x 1/4 = 1 h 15 min)
  TEST_ASSERT_EQUAL_UINT32(75u * 60 * 1000,
                           care::catchUpWorldMs(s, utcOf(2026, 12, 10, 9, 0, 60), utcOf(2026, 12, 10, 14, 0, 60), 60));
}

void test_empty_school_window_has_no_edge(void) {
  care::Schedule s = care::defaultSchedule();
  s.schoolDays = 1u << 3;                                 // Wednesday is the only school day
  s.schoolStartMin[3] = s.schoolEndMin[3] = 12 * 60;      // ... and its window is empty (start == end)
  s.wakeMin = s.bedtimeMin;                               // no night either: nothing else can produce an edge
  for (int m = 0; m < 1440; m++) TEST_ASSERT_FALSE(care::inSchool(s, 20261209, 3, m));
  TEST_ASSERT_EQUAL_INT64(0, care::nextEdgeUtc(s, utcOf(2026, 12, 9, 6, 0, 0), 0));
  TEST_ASSERT_EQUAL_INT64(0, care::nextEdgeUtc(s, utcOf(2026, 12, 5, 6, 0, 0), 0));    // nor from the days before it
  // end before start is empty as well
  s.schoolStartMin[3] = 15 * 60; s.schoolEndMin[3] = 8 * 60;
  for (int m = 0; m < 1440; m++) TEST_ASSERT_FALSE(care::inSchool(s, 20261209, 3, m));
  TEST_ASSERT_EQUAL_INT64(0, care::nextEdgeUtc(s, utcOf(2026, 12, 9, 6, 0, 0), 0));
  // a gap across the empty day is plain world time: 3 h counts as 3 h, not as school
  TEST_ASSERT_EQUAL_UINT32(3u * 3600 * 1000,
                           care::catchUpWorldMs(s, utcOf(2026, 12, 9, 9, 0, 0), utcOf(2026, 12, 9, 12, 0, 0), 0));
  // with a night, an empty school day still has its bedtime and wake edges, and nothing between
  s.wakeMin = 7 * 60; s.bedtimeMin = 20 * 60;
  s.schoolStartMin[3] = s.schoolEndMin[3] = 12 * 60;
  int64_t t = care::nextEdgeUtc(s, utcOf(2026, 12, 9, 0, 30, 0), 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 7, 0, 0), t);                             // wake, not a school edge
  t = care::nextEdgeUtc(s, t, 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 9, 20, 0, 0), t);                            // straight to bedtime
  // a mixed week, no night: the empty Wednesday is skipped and Thursday's own start is the next edge
  s.schoolDays = (1u << 3) | (1u << 4);
  s.wakeMin = s.bedtimeMin;
  t = care::nextEdgeUtc(s, utcOf(2026, 12, 9, 6, 0, 0), 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 10, 8, 30, 0), t);
  t = care::nextEdgeUtc(s, t, 0);
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 10, 15, 30, 0), t);
}

// ---- timeCheckUtc (power-saving D8) ----

void test_time_check_due_once_a_night(void) {
  const care::Schedule s = care::defaultSchedule();      // night 20:00-07:00
  const int C = 180;                                      // 03:00
  const int64_t at0300 = utcOf(2026, 12, 5, 3, 0, 60);
  // evening (night, before the check) and daytime: the coming 03:00
  TEST_ASSERT_EQUAL_INT64(at0300, care::timeCheckUtc(s, C, utcOf(2026, 12, 4, 21, 0, 60), 60, 0));
  TEST_ASSERT_EQUAL_INT64(at0300, care::timeCheckUtc(s, C, utcOf(2026, 12, 4, 12, 0, 60), 60, 0));
  // 03:00:30 and 06:59: due (postponed while lit, still due until the wake time)
  TEST_ASSERT_EQUAL_INT64(at0300, care::timeCheckUtc(s, C, at0300 + 30, 60, 0));
  TEST_ASSERT_EQUAL_INT64(at0300, care::timeCheckUtc(s, C, utcOf(2026, 12, 5, 6, 59, 60), 60, 0));
  // 07:00: the wake time skips it to the next night
  TEST_ASSERT_EQUAL_INT64(at0300 + 86400, care::timeCheckUtc(s, C, utcOf(2026, 12, 5, 7, 0, 60), 60, 0));
  // done tonight (at 03:00:05): the next night, also when NTP stepped the clock back to 02:58
  TEST_ASSERT_EQUAL_INT64(at0300 + 86400, care::timeCheckUtc(s, C, at0300 + 20, 60, at0300 + 5));
  TEST_ASSERT_EQUAL_INT64(at0300 + 86400, care::timeCheckUtc(s, C, at0300 - 120, 60, at0300 + 5));
  // a check last night does not block tonight's
  TEST_ASSERT_EQUAL_INT64(at0300, care::timeCheckUtc(s, C, at0300 + 30, 60, at0300 - 86400 + 5));
}

void test_time_check_outside_night_or_no_night(void) {
  care::Schedule s = care::defaultSchedule();
  TEST_ASSERT_EQUAL_INT64(0, care::timeCheckUtc(s, 12 * 60, utcOf(2026, 12, 4, 21, 0, 0), 0, 0));   // noon: not in the night
  // a night that does not wrap (01:00-05:00), check at the bedtime minute itself
  s.bedtimeMin = 60; s.wakeMin = 300;
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 5, 1, 0, 0), care::timeCheckUtc(s, 60, utcOf(2026, 12, 4, 23, 0, 0), 0, 0));
  TEST_ASSERT_EQUAL_INT64(utcOf(2026, 12, 5, 1, 0, 0), care::timeCheckUtc(s, 60, utcOf(2026, 12, 5, 4, 0, 0), 0, 0));
  s.wakeMin = s.bedtimeMin;                               // no night configured
  TEST_ASSERT_EQUAL_INT64(0, care::timeCheckUtc(s, 60, utcOf(2026, 12, 5, 1, 30, 0), 0, 0));
}

// ---- wakeBetween (need-pacing D3: morning appetite at boot) ----

void test_wake_between_overnight_off(void) {
  const care::Schedule s = care::defaultSchedule();           // night 20:00 -> 07:00
  TEST_ASSERT_TRUE(care::wakeBetween(s, FRI_2100_UTC, SAT_0730_UTC, 0));   // off 21:00 -> 07:30 next day
  TEST_ASSERT_TRUE(care::wakeBetween(s, utcOf(2026, 12, 4, 21, 0, 60), utcOf(2026, 12, 5, 7, 30, 60), 60));   // in CET
  TEST_ASSERT_TRUE(care::wakeBetween(s, utcOf(2026, 12, 5, 6, 59, 0), utcOf(2026, 12, 5, 7, 0, 0), 0));   // wake == now counts
}

void test_wake_between_daytime_and_early_morning(void) {
  const care::Schedule s = care::defaultSchedule();
  TEST_ASSERT_FALSE(care::wakeBetween(s, utcOf(2026, 12, 5, 14, 0, 0), utcOf(2026, 12, 5, 14, 2, 0), 0));   // a reflash
  TEST_ASSERT_FALSE(care::wakeBetween(s, utcOf(2026, 12, 5, 5, 0, 0), utcOf(2026, 12, 5, 6, 30, 0), 0));    // still night
  TEST_ASSERT_FALSE(care::wakeBetween(s, utcOf(2026, 12, 5, 7, 0, 0), utcOf(2026, 12, 5, 19, 0, 0), 0));    // seen at wake: not again
  TEST_ASSERT_FALSE(care::wakeBetween(s, utcOf(2026, 12, 5, 5, 0, 60), utcOf(2026, 12, 5, 6, 30, 60), 60)); // CET: no sign slip
  TEST_ASSERT_TRUE(care::wakeBetween(s, utcOf(2026, 12, 5, 5, 0, 60), utcOf(2026, 12, 5, 7, 0, 60), 60));
}

void test_wake_between_long_gaps(void) {
  const care::Schedule s = care::defaultSchedule();
  TEST_ASSERT_TRUE(care::wakeBetween(s, utcOf(2026, 12, 4, 12, 0, 0), utcOf(2026, 12, 6, 12, 0, 0), 0));   // two nights
  TEST_ASSERT_TRUE(care::wakeBetween(s, utcOf(2026, 12, 4, 12, 0, 0), utcOf(2027, 3, 1, 3, 0, 0), 0));     // months
}

void test_wake_between_wake_past_midnight(void) {
  care::Schedule s = care::defaultSchedule();
  s.bedtimeMin = 22 * 60;                                     // night 22:00 -> 00:30
  s.wakeMin    = 30;
  TEST_ASSERT_TRUE(care::wakeBetween(s, utcOf(2026, 12, 4, 23, 0, 60), utcOf(2026, 12, 5, 1, 0, 60), 60));
  TEST_ASSERT_FALSE(care::wakeBetween(s, utcOf(2026, 12, 4, 23, 0, 60), utcOf(2026, 12, 5, 0, 20, 60), 60));
  TEST_ASSERT_FALSE(care::wakeBetween(s, utcOf(2026, 12, 5, 0, 30, 60), utcOf(2026, 12, 5, 21, 0, 60), 60));
}

void test_wake_between_invalid(void) {
  const care::Schedule s = care::defaultSchedule();
  TEST_ASSERT_FALSE(care::wakeBetween(s, 0, SAT_0730_UTC, 0));                          // unknown
  TEST_ASSERT_FALSE(care::wakeBetween(s, care::CATCHUP_MIN_VALID_UTC - 1, SAT_0730_UTC, 0));   // before 2025
  TEST_ASSERT_FALSE(care::wakeBetween(s, SAT_0730_UTC, FRI_2100_UTC, 0));               // future last-seen
  TEST_ASSERT_FALSE(care::wakeBetween(s, SAT_0730_UTC, SAT_0730_UTC, 0));               // no gap
  care::Schedule none = s;
  none.bedtimeMin = none.wakeMin = 7 * 60;                    // no night: no wake
  TEST_ASSERT_FALSE(care::wakeBetween(none, FRI_2100_UTC, SAT_0730_UTC, 0));
}

void test_clock_retry_backoff(void) {
  const uint32_t H = 3600000;
  TEST_ASSERT_EQUAL_UINT32(1 * H, care::clockRetryDelayMs(0));
  TEST_ASSERT_EQUAL_UINT32(2 * H, care::clockRetryDelayMs(1));
  TEST_ASSERT_EQUAL_UINT32(4 * H, care::clockRetryDelayMs(2));
  TEST_ASSERT_EQUAL_UINT32(8 * H, care::clockRetryDelayMs(3));
  TEST_ASSERT_EQUAL_UINT32(8 * H, care::clockRetryDelayMs(4));          // capped: at most three restarts a day
  TEST_ASSERT_EQUAL_UINT32(8 * H, care::clockRetryDelayMs(0xFFFFFFFFu));
  uint32_t prev = 0;                                                    // never 0, never shorter than the one before
  for (uint32_t n = 0; n < 40; n++) {
    const uint32_t d = care::clockRetryDelayMs(n, 60000);              // a developer's 1 min first delay
    TEST_ASSERT_TRUE(d >= prev && d > 0 && d <= care::CLOCK_RETRY_MAX_MS);
    prev = d;
  }
  TEST_ASSERT_EQUAL_UINT32(1, care::clockRetryDelayMs(0, 0));
}

void test_body_width_from_weight(void) {
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.85f, care::bodyWidth(10));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.925f, care::bodyWidth(14));
  TEST_ASSERT_TRUE(care::bodyWidth(18) == 1.0f);                        // exactly as cut: the plain blit
  TEST_ASSERT_TRUE(care::bodyWidth(20) == 1.0f);
  TEST_ASSERT_TRUE(care::bodyWidth(22) == 1.0f);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.125f, care::bodyWidth(31));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.25f, care::bodyWidth(40));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.85f, care::bodyWidth(5));            // clamped outside 10..40
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.25f, care::bodyWidth(50));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_school_window_edges);
  RUN_TEST(test_overnight_gap_counts_only_morning);
  RUN_TEST(test_long_gap_caps_and_bad_last_seen_is_zero);
  RUN_TEST(test_next_edge_weekday_morning);
  RUN_TEST(test_next_edge_friday_evening_to_monday);
  RUN_TEST(test_next_edge_skips_holiday_range);
  RUN_TEST(test_next_edge_night_wraps_midnight);
  RUN_TEST(test_school_short_wednesday);
  RUN_TEST(test_unticked_day_ignores_its_times);
  RUN_TEST(test_next_edge_per_day_end);
  RUN_TEST(test_catch_up_across_short_wednesday);
  RUN_TEST(test_empty_school_window_has_no_edge);
  RUN_TEST(test_time_check_due_once_a_night);
  RUN_TEST(test_time_check_outside_night_or_no_night);
  RUN_TEST(test_clock_retry_backoff);
  RUN_TEST(test_wake_between_overnight_off);
  RUN_TEST(test_wake_between_daytime_and_early_morning);
  RUN_TEST(test_wake_between_long_gaps);
  RUN_TEST(test_wake_between_wake_past_midnight);
  RUN_TEST(test_wake_between_invalid);
  RUN_TEST(test_body_width_from_weight);
  return UNITY_END();
}
