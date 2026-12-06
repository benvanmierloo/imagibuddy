#include <unity.h>
#include "core/grove.h"

using namespace grove;

void setUp(void) {}
void tearDown(void) {}

static const int WAKE = 7 * 60;                 // the care rules' default wake time, 07:00
static const int START = 3 * 60;                // the grove day changes at 03:00 (dayStart(WAKE))
static const int64_t DEC5 = 20792;              // 2026-12-05, days since 1970-01-01
static const uint32_t MIN_MS = 60UL * 1000;

// Minutes since the epoch, local time: `days` after 2026-12-05 at hh:mm.
static int64_t at(int days, int h, int m) { return (DEC5 + days) * 1440 + h * 60 + m; }

static GroveState fresh() { GroveState g = {}; return g; }

static void stars(GroveState& g, uint16_t day, int n) { for (int i = 0; i < n; i++) earn(g, day); }
static void sixStars(GroveState& g, uint16_t day) { stars(g, day, GOOD_DAY_STARS); }

// A legacy record: old star bits in the low nibble of `stars` on `day`.
static GroveState legacy(uint8_t bits, uint16_t day) { GroveState g = fresh(); g.starsDay = day; g.stars = bits; return g; }

void test_six_stars_credit_once_across_repeated_scores(void) {
  GroveState g = fresh();
  sixStars(g, 100);
  TEST_ASSERT_EQUAL_UINT8(6, countToday(g, 100));
  TEST_ASSERT_FALSE(score(g, 100));                    // the day is not over yet
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_TRUE(score(g, 101));                     // next day begins: credited
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(100, g.lastCredited);
  TEST_ASSERT_EQUAL_UINT8(1, g.pendingReveal);
  for (int i = 0; i < 5; i++) TEST_ASSERT_FALSE(score(g, 101 + i));   // reboots, activations, wake edges
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
}

void test_five_stars_credit_nothing(void) {
  GroveState g = fresh();
  stars(g, 100, 5);
  TEST_ASSERT_FALSE(score(g, 101));
  TEST_ASSERT_FALSE(score(g, 500));
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(0, g.lastCredited);
  TEST_ASSERT_EQUAL_UINT8(0, g.pendingReveal);
  TEST_ASSERT_EQUAL_UINT8(0, level(g.goodDays));
}

void test_the_count_saturates_at_15(void) {
  GroveState g = fresh();
  for (int i = 0; i < 15; i++) TEST_ASSERT_TRUE(earn(g, 100));
  TEST_ASSERT_EQUAL_UINT8(15, countToday(g, 100));
  TEST_ASSERT_FALSE(earn(g, 100));                      // full: no pop, nothing wraps
  TEST_ASSERT_FALSE(earn(g, 100));
  TEST_ASSERT_EQUAL_UINT8(15, countToday(g, 100));
  TEST_ASSERT_EQUAL_UINT8(0, g.stars & 0x0F);
  TEST_ASSERT_TRUE(score(g, 101));                      // still one good day
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
}

void test_late_tuck_in_and_early_meal_belong_to_the_evening_day(void) {
  TEST_ASSERT_EQUAL_INT(START, dayStart(WAKE));
  const uint16_t evening = groveDay(at(0, 19, 0), START);   // the Dec 5 evening
  TEST_ASSERT_EQUAL_UINT16(DEC5, evening);
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(1, 0, 20), START));   // tuck-in at 00:20
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(1, 2, 59), START));   // still the evening's day at 02:59
  TEST_ASSERT_EQUAL_UINT16(evening + 1, groveDay(at(1, 3, 0), START)); // the next day starts at 03:00 ...
  TEST_ASSERT_EQUAL_UINT16(evening + 1, groveDay(at(1, 6, 45), START)); // ... so breakfast at 06:45 is the new day
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(0, 3, 0), START));
  TEST_ASSERT_EQUAL_UINT16(evening - 1, groveDay(at(0, 2, 59), START));
  // six stars of one evening, the last two after midnight, are one credited day
  GroveState g = fresh();
  stars(g, groveDay(at(0, 17, 0), START), 4);
  TEST_ASSERT_TRUE(earn(g, groveDay(at(1, 0, 20), START)));
  TEST_ASSERT_TRUE(earn(g, groveDay(at(1, 2, 50), START)));
  TEST_ASSERT_EQUAL_UINT8(6, countToday(g, evening));
  TEST_ASSERT_FALSE(score(g, groveDay(at(1, 2, 59), START)));        // still the same day
  TEST_ASSERT_TRUE(score(g, groveDay(at(1, 3, 0), START)));          // the 03:00 change credits it once
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  // breakfast at 06:45 starts the new day at 1, and yesterday's stars are no longer shown
  TEST_ASSERT_TRUE(earn(g, groveDay(at(1, 6, 45), START)));
  TEST_ASSERT_EQUAL_UINT8(1, countToday(g, evening + 1));
  TEST_ASSERT_EQUAL_UINT16(1, groveDay(-1, START));                  // before the epoch: clamped, never the "never" day 0
  TEST_ASSERT_EQUAL_UINT16(evening, groveDay(at(0, 7, 3), 0));       // a 00:00 start is plain calendar days
}

void test_day_start_is_03_00_or_an_earlier_wake_time(void) {
  TEST_ASSERT_EQUAL_INT(180, dayStart(7 * 60));
  TEST_ASSERT_EQUAL_INT(180, dayStart(180));
  TEST_ASSERT_EQUAL_INT(120, dayStart(120));                         // wake 02:00: the day changes at 02:00
  TEST_ASSERT_EQUAL_INT(0, dayStart(0));
  const int s = dayStart(2 * 60);
  TEST_ASSERT_EQUAL_UINT16(DEC5, groveDay(at(1, 1, 59), s));
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 1, groveDay(at(1, 2, 0), s));
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 1, groveDay(at(1, 2, 30), s));
}

void test_a_star_on_a_new_day_first_credits_a_good_old_day(void) {
  GroveState g = fresh();
  sixStars(g, 100);
  g.pendingReveal = 0;
  TEST_ASSERT_TRUE(earn(g, 102));                                   // a day is skipped, nobody called score()
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);                          // day 100 credited before the reset
  TEST_ASSERT_EQUAL_UINT16(100, g.lastCredited);
  TEST_ASSERT_EQUAL_UINT8(1, g.pendingReveal);
  TEST_ASSERT_EQUAL_UINT16(102, g.starsDay);
  TEST_ASSERT_EQUAL_UINT8(1, countToday(g, 102));                   // the new day starts at 1
  TEST_ASSERT_EQUAL_UINT8(0, countToday(g, 103));                   // and a stale count is hidden once it is over
}

void test_a_step_back_joins_the_open_day(void) {
  GroveState g = fresh();
  stars(g, 101, 2);
  // the clock steps back a day: the star joins the open day, nothing is cleared or credited
  TEST_ASSERT_TRUE(earn(g, 100));
  TEST_ASSERT_EQUAL_UINT16(101, g.starsDay);
  TEST_ASSERT_EQUAL_UINT8(3, countToday(g, 101));
  TEST_ASSERT_EQUAL_UINT8(3, countToday(g, 100));                   // a `today` before starsDay counts as starsDay
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
}

void test_upgrade_legacy_converts_old_star_bits(void) {
  // 0x7 (tummy, fun, clean) and 0xB (tummy, fun, bed) were good days: six, credited once
  const uint8_t good[] = {0x7, 0xB, 0xF};
  for (unsigned i = 0; i < sizeof(good); i++) {
    GroveState g = legacy(good[i], 100);
    TEST_ASSERT_TRUE(upgradeLegacy(g));
    TEST_ASSERT_EQUAL_UINT8(6, countToday(g, 100));
    TEST_ASSERT_EQUAL_UINT8(0, g.stars & 0x0F);
    TEST_ASSERT_TRUE(score(g, 101));
    TEST_ASSERT_FALSE(score(g, 101));
    TEST_ASSERT_FALSE(score(g, 102));
    TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  }
  // fewer old stars are kept as that many
  GroveState two = legacy(0x6, 100);
  TEST_ASSERT_TRUE(upgradeLegacy(two));
  TEST_ASSERT_EQUAL_UINT8(0x20, two.stars);
  GroveState one = legacy(0x8, 100);
  TEST_ASSERT_TRUE(upgradeLegacy(one));
  TEST_ASSERT_EQUAL_UINT8(0x10, one.stars);
  TEST_ASSERT_FALSE(score(one, 101));
  // nothing to convert: unchanged
  GroveState none = legacy(0x0, 100);
  none.goodDays = 3; none.lastCredited = 90;
  const GroveState none0 = none;
  TEST_ASSERT_FALSE(upgradeLegacy(none));
  TEST_ASSERT_EQUAL_MEMORY(&none0, &none, sizeof(none));
  GroveState conv = fresh();
  stars(conv, 100, 4);
  const GroveState conv0 = conv;
  TEST_ASSERT_FALSE(upgradeLegacy(conv));                           // already a count
  TEST_ASSERT_EQUAL_MEMORY(&conv0, &conv, sizeof(conv));
  // idempotent: a second call changes nothing
  GroveState twice = legacy(0x7, 100);
  upgradeLegacy(twice);
  const GroveState twice0 = twice;
  TEST_ASSERT_FALSE(upgradeLegacy(twice));
  TEST_ASSERT_EQUAL_MEMORY(&twice0, &twice, sizeof(twice));
  // both nibbles set (old firmware after a rollback keeps the count): the count never drops
  GroveState both = legacy(0x80 | 0x1, 100);
  TEST_ASSERT_TRUE(upgradeLegacy(both));
  TEST_ASSERT_EQUAL_UINT8(0x80, both.stars);
  GroveState both2 = legacy(0x20 | 0x7, 100);
  TEST_ASSERT_TRUE(upgradeLegacy(both2));
  TEST_ASSERT_EQUAL_UINT8(0x60, both2.stars);
}

// --- What counts (D2) and the hourly pacing (D3) ---

void test_a_care_counts_only_on_a_meter_that_is_not_green(void) {
  TEST_ASSERT_TRUE(counts(CARE_MEAL, 59, false));
  TEST_ASSERT_FALSE(counts(CARE_MEAL, 60, false));
  TEST_ASSERT_FALSE(counts(CARE_MEAL, 63, false));                  // eaten, but it wasn't really hungry
  TEST_ASSERT_TRUE(counts(CARE_PLAY, 20, false));
  TEST_ASSERT_TRUE(counts(CARE_BATH, 40, false));
  TEST_ASSERT_FALSE(counts(CARE_BATH, 100, true));                  // the tuck flag means nothing for a bath
  TEST_ASSERT_FALSE(counts(CARE_KINDS, 0, true));
  // a drink at 30 counts and lands on 80; another one three minutes later (79) does not
  Pacing p = {};
  const uint32_t t0 = 5 * MIN_MS;
  TEST_ASSERT_TRUE(counts(CARE_DRINK, 30, false));
  TEST_ASSERT_FALSE(paced(p, CARE_DRINK, t0));
  mark(p, CARE_DRINK, t0);
  TEST_ASSERT_FALSE(counts(CARE_DRINK, 79, false));
}

void test_a_tuck_in_counts_only_as_the_first_of_the_night(void) {
  TEST_ASSERT_TRUE(counts(CARE_TUCK, 0, true));
  TEST_ASSERT_TRUE(counts(CARE_TUCK, 100, true));                   // the need is bedtime itself
  TEST_ASSERT_FALSE(counts(CARE_TUCK, 0, false));                   // a re-tuck after a night wake
}

void test_a_second_play_within_the_hour_is_paced(void) {
  Pacing p = {};
  const uint32_t t0 = 17 * 60 * MIN_MS;
  TEST_ASSERT_TRUE(counts(CARE_PLAY, 20, false));
  TEST_ASSERT_FALSE(paced(p, CARE_PLAY, t0));
  mark(p, CARE_PLAY, t0);
  TEST_ASSERT_TRUE(counts(CARE_PLAY, 45, false));                   // Fun 45: still not green ...
  TEST_ASSERT_TRUE(paced(p, CARE_PLAY, t0 + MIN_MS));               // ... but a play earned a star a minute ago
  TEST_ASSERT_TRUE(paced(p, CARE_PLAY, t0 + PACE_MS - 1));
  TEST_ASSERT_FALSE(paced(p, CARE_PLAY, t0 + PACE_MS));             // exactly an hour later: free again
  TEST_ASSERT_FALSE(paced(p, CARE_BATH, t0 + MIN_MS));              // other kinds have their own hour
}

void test_pacing_edges_ms_zero_and_wraparound(void) {
  Pacing p = {};
  for (int k = 0; k < CARE_KINDS; k++) TEST_ASSERT_FALSE(paced(p, (Care)k, 0));   // all-zero paces nothing
  mark(p, CARE_MEAL, 0);                                            // a star at ms 0 is a real time
  TEST_ASSERT_TRUE(paced(p, CARE_MEAL, 0));
  TEST_ASSERT_TRUE(paced(p, CARE_MEAL, 10 * MIN_MS));
  TEST_ASSERT_FALSE(paced(p, CARE_DRINK, 10 * MIN_MS));             // unmarked, though its lastMs is 0
  const uint32_t nearWrap = 0xFFFFFFFFUL - 5 * MIN_MS;
  mark(p, CARE_BATH, nearWrap);                                     // millis() wraps 5 minutes later
  TEST_ASSERT_TRUE(paced(p, CARE_BATH, nearWrap + 30 * MIN_MS));    // wrapped: still within the hour
  TEST_ASSERT_FALSE(paced(p, CARE_BATH, nearWrap + PACE_MS));
  TEST_ASSERT_FALSE(paced(p, CARE_KINDS, 0));
}

void test_two_slots_pacing_is_independent(void) {
  Pacing slot[2] = {};
  mark(slot[0], CARE_PLAY, 1000);
  TEST_ASSERT_TRUE(paced(slot[0], CARE_PLAY, 2000));
  TEST_ASSERT_FALSE(paced(slot[1], CARE_PLAY, 2000));               // the duck's play is not the panda's
  mark(slot[1], CARE_BATH, 3000);
  TEST_ASSERT_FALSE(paced(slot[0], CARE_BATH, 4000));
  TEST_ASSERT_TRUE(paced(slot[1], CARE_BATH, 4000));
}

// D4's order: counts, then paced, then earn, then mark. True when a star was earned.
static bool careStar(GroveState& g, Pacing& p, Care k, uint8_t needBefore, bool firstTuck, uint32_t nowMs, uint16_t day) {
  if (!counts(k, needBefore, firstTuck)) return false;
  if (paced(p, k, nowMs)) return false;
  if (!earn(g, day)) return false;
  mark(p, k, nowMs);
  return true;
}

// Every kind as often as possible: needs reset to 0 before each try (always counts), a tuck-in always
// the "first" of the night. Only the pacing limits it. Returns the stars earned in [t0, t0 + 60 min).
static int driveAnHour(bool withTuck, uint32_t t0) {
  GroveState g = fresh();
  Pacing p = {};
  int n = 0;
  for (uint32_t s = 0; s < 60 * 60; s += 10) {                      // every 10 s for 60 minutes (not the 60th)
    for (int k = 0; k < CARE_KINDS; k++) {
      if (k == CARE_TUCK && !withTuck) continue;
      if (careStar(g, p, (Care)k, 0, true, t0 + s * 1000, 100)) n++;
    }
  }
  TEST_ASSERT_EQUAL_UINT8(n, countToday(g, 100));
  return n;
}

void test_at_most_five_stars_in_any_hour(void) {
  TEST_ASSERT_EQUAL_INT(5, driveAnHour(true, 0));
  TEST_ASSERT_EQUAL_INT(4, driveAnHour(false, 0));
  TEST_ASSERT_EQUAL_INT(5, driveAnHour(true, 0xFFFFFFFFUL - 30 * MIN_MS));   // across a millis() wrap
  // a sliding check over three hours: no 60-minute window holds more than five stars
  GroveState g = fresh();
  Pacing p = {};
  uint32_t when[64]; int n = 0;
  for (uint32_t s = 0; s < 3 * 60 * 60 && n < 60; s += 7)
    for (int k = 0; k < CARE_KINDS; k++)
      if (careStar(g, p, (Care)k, 0, true, s * 1000, 100)) when[n++] = s * 1000;
  for (int i = 0; i < n; i++) {
    int inWindow = 0;
    for (int j = 0; j < n; j++) if (when[j] >= when[i] && when[j] - when[i] < PACE_MS) inWindow++;
    TEST_ASSERT_TRUE(inWindow <= 5);
  }
  TEST_ASSERT_TRUE(n > 5);
}

void test_bed_star_not_between_the_day_change_and_the_wake_time(void) {
  const int s = dayStart(WAKE);
  TEST_ASSERT_FALSE(bedStarCounts(3 * 60, s, WAKE));
  TEST_ASSERT_FALSE(bedStarCounts(6 * 60 + 30, s, WAKE));
  TEST_ASSERT_FALSE(bedStarCounts(6 * 60 + 59, s, WAKE));
  TEST_ASSERT_TRUE(bedStarCounts(7 * 60, s, WAKE));
  TEST_ASSERT_TRUE(bedStarCounts(20 * 60 + 30, s, WAKE));
  TEST_ASSERT_TRUE(bedStarCounts(20, s, WAKE));                     // 00:20
  TEST_ASSERT_TRUE(bedStarCounts(2 * 60 + 59, s, WAKE));
  // wake 02:00: the day changes at the wake time, so there is no early-morning gap
  for (int m = 0; m < 1440; m += 15) TEST_ASSERT_TRUE(bedStarCounts(m, dayStart(120), 120));
  // a start after the wake time wraps over midnight
  TEST_ASSERT_FALSE(bedStarCounts(23 * 60 + 30, 23 * 60, 60));
  TEST_ASSERT_FALSE(bedStarCounts(30, 23 * 60, 60));
  TEST_ASSERT_TRUE(bedStarCounts(22 * 60, 23 * 60, 60));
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
    stars(g, days[i], i % 2 == 0 ? GOOD_DAY_STARS : 2);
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
  sixStars(full, 100);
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
  // even six stars on the "never" day 0 (not a day groveDay/noClockDay ever return) cannot credit
  GroveState z = fresh();
  sixStars(z, 0);
  TEST_ASSERT_FALSE(score(z, 5));
  TEST_ASSERT_EQUAL_UINT16(0, z.goodDays);
  // no clock: the first 24 powered-on hours are day 1, not the sentinel 0, and they credit
  TEST_ASSERT_EQUAL_UINT16(1, noClockDay(0));
  TEST_ASSERT_EQUAL_UINT16(1, noClockDay(1439));
  TEST_ASSERT_EQUAL_UINT16(2, noClockDay(1440));
  GroveState n = fresh();
  sixStars(n, noClockDay(300));
  TEST_ASSERT_FALSE(score(n, noClockDay(1439)));
  TEST_ASSERT_TRUE(score(n, noClockDay(1440)));
  TEST_ASSERT_EQUAL_UINT16(1, n.goodDays);
  // the calendar taking over from the no-clock counter scores the old day
  GroveState c = fresh();
  sixStars(c, noClockDay(10));
  TEST_ASSERT_TRUE(earn(c, groveDay(at(0, 12, 0), START)));
  TEST_ASSERT_EQUAL_UINT16(1, c.goodDays);
  // bits in the low (legacy) nibble are never counted: only the count in the upper one
  GroveState h = fresh();
  h.starsDay = 5; h.stars = 0x10 | 0x0F;
  TEST_ASSERT_FALSE(score(h, 6));
  TEST_ASSERT_EQUAL_UINT8(1, countToday(h, 5));
}

void test_calendar_then_no_clock_keeps_the_open_day_and_credits_once(void) {
  // Documents the guard's cost: after a calendar day, small no-clock days never start a new day
  // (the caller must not feed them), but nothing is lost, doubled or decremented.
  GroveState g = fresh();
  const uint16_t cal = groveDay(at(0, 18, 0), START);
  stars(g, cal, 3);
  TEST_ASSERT_TRUE(earn(g, noClockDay(30)));                        // joins the open calendar day
  TEST_ASSERT_TRUE(earn(g, noClockDay(2000)));
  TEST_ASSERT_TRUE(earn(g, noClockDay(3000)));
  TEST_ASSERT_EQUAL_UINT16(cal, g.starsDay);
  TEST_ASSERT_EQUAL_UINT8(6, countToday(g, cal));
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
  const uint16_t cal = dayNow(c, p0, true, at(0, 15, 0), START);      // 15:00 on Dec 5: 12 h into the grove day
  TEST_ASSERT_EQUAL_UINT16(DEC5, cal);
  // a reboot without network time: the same day, not a small no-clock day
  TEST_ASSERT_EQUAL_UINT16(cal, dayNow(c, p0 + 1, false, 0, START));
  TEST_ASSERT_EQUAL_UINT16(cal, dayNow(c, p0 + 12 * 60 - 1, false, 0, START));   // 02:59 the next morning
  TEST_ASSERT_EQUAL_UINT16(cal + 1, dayNow(c, p0 + 12 * 60, false, 0, START));   // 03:00: the next day
  TEST_ASSERT_EQUAL_UINT16(cal + 1, dayNow(c, p0 + 24 * 60, false, 0, START));   // 24 h powered on: a day later
  TEST_ASSERT_EQUAL_UINT16(cal + 2, dayNow(c, p0 + 36 * 60, false, 0, START));
  // the record survives a power cut as one struct (counter and anchor saved together)
  DayClock saved = c;
  TEST_ASSERT_EQUAL_UINT16(cal + 2, dayNow(saved, p0 + 36 * 60 + 5, false, 0, START));
}

void test_day_now_never_steps_back(void) {
  DayClock c = freshClock();
  const uint16_t cal = dayNow(c, 100, true, at(0, 9, 0), START);
  uint16_t prev = cal;
  // clock lost, found, the day start moved later (the calendar day steps back), the clock stepping back,
  // the counter lost (a fresh counter below the anchor)
  struct Step { uint32_t pmin; bool known; int64_t local; int start; };
  const Step steps[] = {
    {200, false, 0, START}, {300, true, at(0, 10, 0), START}, {400, true, at(0, 10, 0), 11 * 60},
    {500, true, at(-3, 12, 0), START}, {10, false, 0, START}, {3000, false, 0, START}, {3100, true, at(0, 12, 0), START},
  };
  for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
    const uint16_t d = dayNow(c, steps[i].pmin, steps[i].known, steps[i].local, steps[i].start);
    TEST_ASSERT_TRUE(d >= prev);
    TEST_ASSERT_TRUE(d >= 1);
    prev = d;
  }
  // never-known clock: the counter's own days, from 1 (never the "never" 0)
  DayClock n = freshClock();
  TEST_ASSERT_EQUAL_UINT16(1, dayNow(n, 0, false, 0, START));
  TEST_ASSERT_EQUAL_UINT16(1, dayNow(n, 1439, false, 0, START));
  TEST_ASSERT_EQUAL_UINT16(2, dayNow(n, 1440, false, 0, START));
  TEST_ASSERT_EQUAL_UINT16(2, dayNow(n, 5, false, 0, START));         // a counter that went back: still day 2
  // saturates, never wraps
  DayClock s = freshClock();
  s.anchorDay = 65530; s.anchorMin = 0;
  TEST_ASSERT_EQUAL_UINT16(DAY_MAX, dayNow(s, 1440 * 30, false, 0, START));
}

// The update: a DayClock saved by the old firmware (07:00 day start) meets the 03:00 one.
void test_switching_the_day_start_from_07_00_to_03_00_never_steps_back(void) {
  // the 03:00 day is never behind the 07:00 day, minute by minute over two days
  for (int64_t m = at(0, 0, 0); m < at(2, 0, 0); m++)
    TEST_ASSERT_TRUE(groveDay(m, START) >= groveDay(m, WAKE));
  // first boot between 03:00 and 07:00 with the clock: the day moves ahead once, then holds
  const uint32_t p0 = 9000;
  DayClock c = freshClock();
  const uint16_t old = dayNow(c, p0, true, at(0, 20, 0), WAKE);        // last saved on the Dec 5 evening
  TEST_ASSERT_EQUAL_UINT16(DEC5, old);
  DayClock saved = c;
  TEST_ASSERT_EQUAL_UINT16(DEC5, dayNow(saved, p0 + 6 * 60, true, at(1, 2, 0), START));   // 02:00: still that evening
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 1, dayNow(saved, p0 + 9 * 60 + 30, true, at(1, 5, 30), START));   // 05:30: the new day
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 1, dayNow(saved, p0 + 11 * 60, true, at(1, 7, 0), START));
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 1, dayNow(saved, p0 + 18 * 60, true, at(1, 14, 0), START));
  // first boot without the clock on the old anchor (20:00 = 13 h into a 07:00 day): never behind the last day
  DayClock dark = c;
  uint16_t prev = dark.lastDay;
  for (uint32_t m = 0; m <= 30 * 60; m += 30) {
    const uint16_t d = dayNow(dark, p0 + m, false, 0, START);
    TEST_ASSERT_TRUE(d >= prev);
    prev = d;
  }
  // and when the clock returns at 06:00 the next day, the 03:00 day is not behind what was fed
  TEST_ASSERT_TRUE(dayNow(dark, p0 + 34 * 60, true, at(2, 6, 0), START) >= prev);
}

void test_day_now_clock_returning_resumes_the_calendar(void) {
  DayClock c = freshClock();
  // no clock for three powered-on days from the very first boot
  TEST_ASSERT_EQUAL_UINT16(3, dayNow(c, 3 * 1440 - 1, false, 0, START));
  // the clock arrives: calendar days (far larger) take over
  TEST_ASSERT_EQUAL_UINT16(DEC5, dayNow(c, 3 * 1440, true, at(0, 12, 0), START));
  // a later clock-known boot after the device was off for two days: the calendar, not the counter
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 2, dayNow(c, 3 * 1440 + 10, true, at(2, 12, 0), START));
  // lost again, then found: the calendar resumes where it really is
  dayNow(c, 3 * 1440 + 20, false, 0, START);
  TEST_ASSERT_EQUAL_UINT16(DEC5 + 5, dayNow(c, 3 * 1440 + 30, true, at(5, 8, 0), START));
}

void test_six_stars_then_a_no_clock_boot_credit_once_after_24h(void) {
  // End to end: six stars on a calendar day, then a boot without network time; at the day change of
  // powered-on time the old day is credited exactly once, whatever the number of scores (boots, wakes).
  DayClock c = freshClock();
  GroveState g = fresh();
  const uint32_t p0 = 20000;
  const uint16_t cal = dayNow(c, p0, true, at(0, 18, 0), START);     // 15 h into the grove day
  sixStars(g, cal);
  for (uint32_t m = 1; m < 9 * 60; m += 60)                          // the evening and night up to 03:00, rebooting offline
    TEST_ASSERT_FALSE(score(g, dayNow(c, p0 + m, false, 0, START)));
  TEST_ASSERT_EQUAL_UINT16(0, g.goodDays);
  TEST_ASSERT_TRUE(score(g, dayNow(c, p0 + 9 * 60, false, 0, START)));
  for (int i = 0; i < 4; i++) TEST_ASSERT_FALSE(score(g, dayNow(c, p0 + 24 * 60 + i, false, 0, START)));
  TEST_ASSERT_EQUAL_UINT16(1, g.goodDays);
  TEST_ASSERT_EQUAL_UINT16(cal, g.lastCredited);
  // a new star on the new (no-clock) day starts it fresh
  TEST_ASSERT_TRUE(earn(g, dayNow(c, p0 + 25 * 60, false, 0, START)));
  TEST_ASSERT_EQUAL_UINT8(1, countToday(g, cal + 1));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_six_stars_credit_once_across_repeated_scores);
  RUN_TEST(test_five_stars_credit_nothing);
  RUN_TEST(test_the_count_saturates_at_15);
  RUN_TEST(test_late_tuck_in_and_early_meal_belong_to_the_evening_day);
  RUN_TEST(test_day_start_is_03_00_or_an_earlier_wake_time);
  RUN_TEST(test_a_star_on_a_new_day_first_credits_a_good_old_day);
  RUN_TEST(test_a_step_back_joins_the_open_day);
  RUN_TEST(test_upgrade_legacy_converts_old_star_bits);
  RUN_TEST(test_a_care_counts_only_on_a_meter_that_is_not_green);
  RUN_TEST(test_a_tuck_in_counts_only_as_the_first_of_the_night);
  RUN_TEST(test_a_second_play_within_the_hour_is_paced);
  RUN_TEST(test_pacing_edges_ms_zero_and_wraparound);
  RUN_TEST(test_two_slots_pacing_is_independent);
  RUN_TEST(test_at_most_five_stars_in_any_hour);
  RUN_TEST(test_bed_star_not_between_the_day_change_and_the_wake_time);
  RUN_TEST(test_levels_arrive_at_1_3_5_and_8);
  RUN_TEST(test_unlocks_show_by_level_and_the_reveal_names_the_newest);
  RUN_TEST(test_good_days_never_decrease);
  RUN_TEST(test_fresh_state_and_no_clock_days_credit_correctly);
  RUN_TEST(test_calendar_then_no_clock_keeps_the_open_day_and_credits_once);
  RUN_TEST(test_day_now_without_a_clock_after_calendar_days_advances_after_24h_powered_on);
  RUN_TEST(test_day_now_never_steps_back);
  RUN_TEST(test_switching_the_day_start_from_07_00_to_03_00_never_steps_back);
  RUN_TEST(test_day_now_clock_returning_resumes_the_calendar);
  RUN_TEST(test_six_stars_then_a_no_clock_boot_credit_once_after_24h);
  return UNITY_END();
}
