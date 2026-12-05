#include <unity.h>
#include "core/grove.h"

using namespace grove;

void setUp(void) {}
void tearDown(void) {}

static const int WAKE = 7 * 60;                 // the care rules' default wake time, 07:00
static const int64_t DEC5 = 20792;              // 2026-12-05, days since 1970-01-01

// Minutes since the epoch, local time: `days` after 2026-12-05 at hh:mm.
static int64_t at(int days, int h, int m) { return (DEC5 + days) * 1440 + h * 60 + m; }

static GroveState fresh() { GroveState g = {}; return g; }

static void threeStars(GroveState& g, uint16_t day) {
  earn(g, STAR_TUMMY, day);
  earn(g, STAR_FUN, day);
  earn(g, STAR_BED, day);
}

void test_three_stars_credit_once_across_repeated_scores(void) {
  GroveState g = fresh();
  threeStars(g, 100);
  TEST_ASSERT_FALSE(score(g, 100));                    // the day is not over yet
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_TRUE(score(g, 101));                     // next day begins: credited
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(100, g.lastCredited);
  TEST_ASSERT_EQUAL_UINT8(1, g.pendingReveal);
  for (int i = 0; i < 5; i++) TEST_ASSERT_FALSE(score(g, 101 + i));   // reboots, activations, wake edges
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
}

void test_two_stars_credit_nothing(void) {
  GroveState g = fresh();
  earn(g, STAR_TUMMY, 100);
  earn(g, STAR_CLEAN, 100);
  TEST_ASSERT_FALSE(score(g, 101));
  TEST_ASSERT_FALSE(score(g, 500));
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(0, g.lastCredited);
  TEST_ASSERT_EQUAL_UINT8(0, g.pendingReveal);
  TEST_ASSERT_EQUAL_UINT8(0, level(g.goodDays));
}

void test_late_tuck_in_and_early_meal_belong_to_the_evening_day(void) {
  const uint16_t evening = groveDay(at(0, 19, 0), WAKE);   // the Dec 5 evening
  TEST_ASSERT_EQUAL_UINT16(DEC5, evening);
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(1, 0, 20), WAKE));   // tuck-in at 00:20
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(1, 6, 50), WAKE));   // meal at 06:50
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(0, 7, 0), WAKE));    // the day starts at wake time ...
  TEST_ASSERT_EQUAL_UINT16(evening + 1, groveDay(at(1, 7, 0), WAKE));  // ... and the next one at the next wake time
  TEST_ASSERT_EQUAL_UINT16(evening - 1, groveDay(at(0, 6, 59), WAKE));
  // the three stars of one evening, the last two after midnight, are one credited day
  GroveState g = fresh();
  TEST_ASSERT_TRUE(earn(g, STAR_TUMMY, groveDay(at(0, 18, 0), WAKE)));
  TEST_ASSERT_TRUE(earn(g, STAR_BED, groveDay(at(1, 0, 20), WAKE)));
  TEST_ASSERT_TRUE(earn(g, STAR_FUN, groveDay(at(1, 6, 50), WAKE)));
  TEST_ASSERT_FALSE(score(g, groveDay(at(1, 6, 59), WAKE)));        // still the same day
  TEST_ASSERT_TRUE(score(g, groveDay(at(1, 7, 0), WAKE)));          // wake transition credits it once
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(1, groveDay(-1, WAKE));                  // before the epoch: clamped, never the "never" day 0
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(0, 7, 3), 0));      // wake 00:00 is plain calendar days
}

void test_a_star_on_a_new_day_first_credits_a_good_old_day(void) {
  GroveState g = fresh();
  threeStars(g, 100);
  g.pendingReveal = 0;
  TEST_ASSERT_TRUE(earn(g, STAR_CLEAN, 102));                       // a day is skipped, nobody called score()
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);                          // day 100 credited before the reset
  TEST_ASSERT_EQUAL_UINT16(100, g.lastCredited);
  TEST_ASSERT_EQUAL_UINT8(1, g.pendingReveal);
  TEST_ASSERT_EQUAL_UINT16(102, g.starsDay);
  TEST_ASSERT_EQUAL_UINT8(STAR_CLEAN, g.stars);                     // fresh stars for the new day
  TEST_ASSERT_EQUAL_UINT8(0, starsToday(g, 103));                    // and stale stars are hidden once it is over
  TEST_ASSERT_EQUAL_UINT8(STAR_CLEAN, starsToday(g, 102));
}

void test_earn_reports_a_star_as_new_once_per_day(void) {
  GroveState g = fresh();
  TEST_ASSERT_TRUE(earn(g, STAR_TUMMY, 100));
  TEST_ASSERT_FALSE(earn(g, STAR_TUMMY, 100));                      // a second meal
  TEST_ASSERT_TRUE(earn(g, STAR_FUN, 100));
  TEST_ASSERT_FALSE(earn(g, STAR_FUN, 100));
  TEST_ASSERT_EQUAL_UINT8(STAR_TUMMY | STAR_FUN, g.stars);
  TEST_ASSERT_TRUE(earn(g, STAR_TUMMY, 101));                       // the next day it is new again
  TEST_ASSERT_FALSE(earn(g, STAR_TUMMY, 101));
  TEST_ASSERT_EQUAL_UINT8(STAR_TUMMY, g.stars);
  // the clock steps back a day: the star joins the open day, nothing is cleared or credited
  TEST_ASSERT_TRUE(earn(g, STAR_BED, 100));
  TEST_ASSERT_EQUAL_UINT16(101, g.starsDay);
  TEST_ASSERT_EQUAL_UINT8(STAR_TUMMY | STAR_BED, g.stars);
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
}

void test_levels_arrive_at_1_3_5_and_8(void) {
  const uint16_t at_[]  = {0, 1, 2, 3, 4, 5, 7, 8, 9, 200, 65535};
  const uint8_t  lvl[]  = {0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 4};
  const uint8_t  flw[]  = {0, 1, 2, 3, 4, 5, 7, 8, 8, 8, 8};
  for (unsigned i = 0; i < sizeof(at_) / sizeof(at_[0]); i++) {
    TEST_ASSERT_EQUAL_UINT8(lvl[i], level(at_[i]));
    TEST_ASSERT_EQUAL_UINT8(flw[i], flowers(at_[i]));
  }
}

// D9/D13: what shows at each count, and the unlock a reveal names.
void test_unlocks_show_by_level_and_the_reveal_names_the_newest(void) {
  const uint16_t at_[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 30};
  const Unlock   nw[]  = {UNLOCK_FLOWERS, UNLOCK_FLOWERS, UNLOCK_FLOWERS, UNLOCK_POND, UNLOCK_FLOWERS, UNLOCK_SWING,
                          UNLOCK_FLOWERS, UNLOCK_FLOWERS, UNLOCK_TREEHOUSE, UNLOCK_FLOWERS, UNLOCK_FLOWERS};
  for (unsigned i = 0; i < sizeof(at_) / sizeof(at_[0]); i++) {
    const uint16_t d = at_[i];
    TEST_ASSERT_EQUAL_INT(nw[i], newest(d));
    TEST_ASSERT_EQUAL(d >= 1, shows(UNLOCK_FLOWERS, d));
    TEST_ASSERT_EQUAL(d >= 3, shows(UNLOCK_POND, d));
    TEST_ASSERT_EQUAL(d >= 5, shows(UNLOCK_SWING, d));
    TEST_ASSERT_EQUAL(d >= 8, shows(UNLOCK_TREEHOUSE, d));
    TEST_ASSERT_FALSE(shows(UNLOCK_COUNT, d));
  }
}

void test_good_days_never_decrease(void) {
  GroveState g = fresh();
  uint16_t prev = 0;
  // good days, quiet days, a skipped weekend, a clock that jumps backwards, repeated scoring
  const uint16_t days[] = {10, 11, 12, 15, 16, 14, 13, 40, 41, 41, 9, 42, 43, 20};
  for (unsigned i = 0; i < sizeof(days) / sizeof(days[0]); i++) {
    earn(g, STAR_TUMMY, days[i]);
    if (i % 2 == 0) { earn(g, STAR_FUN, days[i]); earn(g, STAR_BED, days[i]); }
    score(g, days[i]);
    score(g, days[i] + 1);
    TEST_ASSERT_TRUE(g.goodDays >= prev);
    TEST_ASSERT_TRUE(level(g.goodDays) <= MAX_LEVEL);
    prev = g.goodDays;
  }
  TEST_ASSERT_TRUE(g.goodDays > 0);
  // goodDays saturates instead of wrapping
  GroveState full = fresh();
  full.goodDays = 65535;
  threeStars(full, 100);
  TEST_ASSERT_TRUE(score(full, 101));
  TEST_ASSERT_EQUAL_UINT16(65535, full.goodDays);
  TEST_ASSERT_EQUAL_UINT16(100, full.lastCredited);
}

void test_fresh_state_and_no_clock_days_credit_correctly(void) {
  GroveState g = fresh();
  TEST_ASSERT_FALSE(score(g, 0));
  TEST_ASSERT_FALSE(score(g, 1));
  TEST_ASSERT_FALSE(score(g, 65535));
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  // even three stars on the "never" day 0 (not a day groveDay/noClockDay ever return) cannot credit
  GroveState z = fresh();
  threeStars(z, 0);
  TEST_ASSERT_FALSE(score(z, 5));
  TEST_ASSERT_EQUAL_UINT16(0, z.goodDays);
  // no clock: the first 24 powered-on hours are day 1, not the sentinel 0, and they credit
  TEST_ASSERT_EQUAL_UINT16(1, noClockDay(0));
  TEST_ASSERT_EQUAL_UINT16(1, noClockDay(1439));
  TEST_ASSERT_EQUAL_UINT16(2, noClockDay(1440));
  GroveState n = fresh();
  threeStars(n, noClockDay(300));
  TEST_ASSERT_FALSE(score(n, noClockDay(1439)));
  TEST_ASSERT_TRUE(score(n, noClockDay(1440)));
  TEST_ASSERT_EQUAL_UINT16(1, n.goodDays);
  // the calendar taking over from the no-clock counter scores the old day
  GroveState c = fresh();
  threeStars(c, noClockDay(10));
  TEST_ASSERT_TRUE(earn(c, STAR_TUMMY, groveDay(at(0, 12, 0), WAKE)));
  TEST_ASSERT_EQUAL_UINT16(1, c.goodDays);
  // garbage above the four star bits is never counted
  GroveState h = fresh();
  h.starsDay = 5; h.stars = 0xF0 | STAR_TUMMY;
  TEST_ASSERT_FALSE(score(h, 6));
  TEST_ASSERT_EQUAL_UINT8(STAR_TUMMY, starsToday(h, 5));
}

void test_calendar_then_no_clock_keeps_the_open_day_and_credits_once(void) {
  // Documents the guard's cost: after a calendar day, small no-clock days never start a new day
  // (the caller must not feed them), but nothing is lost, doubled or decremented.
  GroveState g = fresh();
  const uint16_t cal = groveDay(at(0, 18, 0), WAKE);
  earn(g, STAR_TUMMY, cal);
  TEST_ASSERT_FALSE(earn(g, STAR_TUMMY, noClockDay(30)));           // joins the open calendar day
  TEST_ASSERT_TRUE(earn(g, STAR_FUN, noClockDay(2000)));
  TEST_ASSERT_TRUE(earn(g, STAR_BED, noClockDay(3000)));
  TEST_ASSERT_EQUAL_UINT16(cal, g.starsDay);
  TEST_ASSERT_FALSE(score(g, noClockDay(5000)));                    // not over yet
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_TRUE(score(g, cal + 1));                              // the clock returns: credited once
  TEST_ASSERT_FALSE(score(g, cal + 1));
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
}

// --- dayNow: the one day number fed to the rules (calendar or powered-on counter, never back) ---

static DayClock freshClock() { DayClock c = {}; return c; }

void test_day_now_without_a_clock_after_calendar_days_advances_after_24h_powered_on(void) {
  DayClock c = freshClock();
  const uint32_t p0 = 5000;                                           // the global counter at the last clock reading
  const uint16_t cal = dayNow(c, p0, true, at(0, 15, 0), WAKE);       // 15:00 on Dec 5: 8 h into the grove day
  TEST_ASSERT_EQUAL_UINT16(DEC5, cal);
  // a reboot without network time: the same day, not a small no-clock day
  TEST_ASSERT_EQUAL_UINT16(cal, dayNow(c, p0 + 1, false, 0, WAKE));
  TEST_ASSERT_EQUAL_UINT16(cal, dayNow(c, p0 + 16 * 60 - 1, false, 0, WAKE));   // 06:59 the next morning
  TEST_ASSERT_EQUAL_UINT16(cal + 1, dayNow(c, p0 + 16 * 60, false, 0, WAKE));   // 07:00: the next day
  TEST_ASSERT_EQUAL_UINT16(cal + 1, dayNow(c, p0 + 24 * 60, false, 0, WAKE));   // 24 h powered on: a day later
  TEST_ASSERT_EQUAL_UINT16(cal + 2, dayNow(c, p0 + 40 * 60, false, 0, WAKE));
  // the record survives a power cut as one struct (counter and anchor saved together)
  DayClock saved = c;
  TEST_ASSERT_EQUAL_UINT16(cal + 2, dayNow(saved, p0 + 40 * 60 + 5, false, 0, WAKE));
}

void test_day_now_never_steps_back(void) {
  DayClock c = freshClock();
  const uint16_t cal = dayNow(c, 100, true, at(0, 9, 0), WAKE);
  uint16_t prev = cal;
  // clock lost, found, the wake time moved later (the calendar day steps back), the clock stepping back,
  // the counter lost (a fresh counter below the anchor)
  struct Step { uint32_t pmin; bool known; int64_t local; int wake; };
  const Step steps[] = {
    {200, false, 0, WAKE}, {300, true, at(0, 10, 0), WAKE}, {400, true, at(0, 10, 0), 11 * 60},
    {500, true, at(-3, 12, 0), WAKE}, {10, false, 0, WAKE}, {3000, false, 0, WAKE}, {3100, true, at(0, 12, 0), WAKE},
  };
  for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
    const uint16_t d = dayNow(c, steps[i].pmin, steps[i].known, steps[i].local, steps[i].wake);
    TEST_ASSERT_TRUE(d >= prev);
    TEST_ASSERT_TRUE(d >= 1);
    prev = d;
  }
  // never-known clock: the counter's own days, from 1 (never the "never" 0)
  DayClock n = freshClock();
  TEST_ASSERT_EQUAL_UINT16(1, dayNow(n, 0, false, 0, WAKE));
  TEST_ASSERT_EQUAL_UINT16(1, dayNow(n, 1439, false, 0, WAKE));
  TEST_ASSERT_EQUAL_UINT16(2, dayNow(n, 1440, false, 0, WAKE));
  TEST_ASSERT_EQUAL_UINT16(2, dayNow(n, 5, false, 0, WAKE));          // a counter that went back: still day 2
  // saturates, never wraps
  DayClock s = freshClock();
  s.anchorDay = 65530; s.anchorMin = 0;
  TEST_ASSERT_EQUAL_UINT16(DAY_MAX, dayNow(s, 1440 * 30, false, 0, WAKE));
}

void test_day_now_clock_returning_resumes_the_calendar(void) {
  DayClock c = freshClock();
  // no clock for three powered-on days from the very first boot
  TEST_ASSERT_EQUAL_UINT16(3, dayNow(c, 3 * 1440 - 1, false, 0, WAKE));
  // the clock arrives: calendar days (far larger) take over
  TEST_ASSERT_EQUAL_UINT16(DEC5, dayNow(c, 3 * 1440, true, at(0, 12, 0), WAKE));
  // a later clock-known boot after the device was off for two days: the calendar, not the counter
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 2, dayNow(c, 3 * 1440 + 10, true, at(2, 12, 0), WAKE));
  // lost again, then found: the calendar resumes where it really is
  dayNow(c, 3 * 1440 + 20, false, 0, WAKE);
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 5, dayNow(c, 3 * 1440 + 30, true, at(5, 8, 0), WAKE));
}

void test_three_stars_then_a_no_clock_boot_credit_once_after_24h(void) {
  // End to end: three stars on a calendar day, then a boot without network time; a day of powered-on
  // time later the old day is credited exactly once, whatever the number of scores (boots, wakes).
  DayClock c = freshClock();
  GroveState g = fresh();
  const uint32_t p0 = 20000;
  const uint16_t cal = dayNow(c, p0, true, at(0, 18, 0), WAKE);
  threeStars(g, cal);
  for (uint32_t m = 1; m < 13 * 60; m += 60)                        // the evening and night, rebooting offline
    TEST_ASSERT_FALSE(score(g, dayNow(c, p0 + m, false, 0, WAKE)));
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_TRUE(score(g, dayNow(c, p0 + 24 * 60, false, 0, WAKE)));
  for (int i = 0; i < 4; i++) TEST_ASSERT_FALSE(score(g, dayNow(c, p0 + 24 * 60 + i, false, 0, WAKE)));
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(cal, g.lastCredited);
  // a new star on the new (no-clock) day starts it fresh
  TEST_ASSERT_TRUE(earn(g, STAR_TUMMY, dayNow(c, p0 + 25 * 60, false, 0, WAKE)));
  TEST_ASSERT_EQUAL_UINT8(STAR_TUMMY, starsToday(g, cal + 1));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_three_stars_credit_once_across_repeated_scores);
  RUN_TEST(test_two_stars_credit_nothing);
  RUN_TEST(test_late_tuck_in_and_early_meal_belong_to_the_evening_day);
  RUN_TEST(test_a_star_on_a_new_day_first_credits_a_good_old_day);
  RUN_TEST(test_earn_reports_a_star_as_new_once_per_day);
  RUN_TEST(test_levels_arrive_at_1_3_5_and_8);
  RUN_TEST(test_unlocks_show_by_level_and_the_reveal_names_the_newest);
  RUN_TEST(test_good_days_never_decrease);
  RUN_TEST(test_fresh_state_and_no_clock_days_credit_correctly);
  RUN_TEST(test_calendar_then_no_clock_keeps_the_open_day_and_credits_once);
  RUN_TEST(test_day_now_without_a_clock_after_calendar_days_advances_after_24h_powered_on);
  RUN_TEST(test_day_now_never_steps_back);
  RUN_TEST(test_day_now_clock_returning_resumes_the_calendar);
  RUN_TEST(test_three_stars_then_a_no_clock_boot_credit_once_after_24h);
  return UNITY_END();
}
