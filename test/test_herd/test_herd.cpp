#include <unity.h>
#include <initializer_list>
#include "core/herd.h"

using herd::Herd;
using herd::Badge;

void setUp(void) {}
void tearDown(void) {}

static const uint32_t MIN_MS    = 60000;                              // main's care step (<= 60 s)
static const uint32_t HOUR_MS   = 60 * MIN_MS;
static const uint32_t HUNGER_MS = Pet::DECAY_MS[int(StatId::Hunger)];

static CareState needs(uint8_t hu, uint8_t th = 100, uint8_t fn = 100, uint8_t hy = 100) {
  return Pet(hu, th, fn, hy).state();
}
static CareState awayWith(uint8_t hu) { CareState s = needs(hu); s.away = true; return s; }

// Tick the herd and a lone pet in the same 60 s steps.
static void stepBoth(Herd& h, Pet& lone, uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += MIN_MS) { h.update(MIN_MS); lone.update(MIN_MS); }
}
static void stepHerd(Herd& h, uint32_t ms) { for (uint32_t t = 0; t < ms; t += MIN_MS) h.update(MIN_MS); }

// Field by field (CareState has padding).
static void assertSameState(const CareState& a, const CareState& b) {
  TEST_ASSERT_EQUAL_UINT8(a.hunger, b.hunger);   TEST_ASSERT_EQUAL_UINT8(a.thirst, b.thirst);
  TEST_ASSERT_EQUAL_UINT8(a.fun, b.fun);         TEST_ASSERT_EQUAL_UINT8(a.hygiene, b.hygiene);
  TEST_ASSERT_EQUAL_UINT8(a.poop, b.poop);       TEST_ASSERT_EQUAL_UINT8(a.weight, b.weight);
  TEST_ASSERT_EQUAL(a.sick, b.sick);             TEST_ASSERT_EQUAL(a.away, b.away);
  TEST_ASSERT_EQUAL(a.tucked, b.tucked);         TEST_ASSERT_EQUAL(a.missedBedtime, b.missedBedtime);
  TEST_ASSERT_EQUAL_UINT8(a.sickCares, b.sickCares);
  TEST_ASSERT_EQUAL_UINT16(a.zeroMin, b.zeroMin); TEST_ASSERT_EQUAL_UINT16(a.sickMin, b.sickMin);
}
static void assertSamePet(const Pet& a, const Pet& b) {
  assertSameState(a.state(), b.state());
  TEST_ASSERT_EQUAL(a.grumpy(), b.grumpy());     // both unshown, so the mood compares too
  TEST_ASSERT_EQUAL(int(a.emotion()), int(b.emotion()));
}

// ---- same rules ----

// An off-screen herd pet and a lone (unshown) Pet, given the same steps, flags and rate, end alike:
// a 2 h day, a night with a missed bedtime and its wake, then a school morning.
void test_same_rules_as_a_lone_pet(void) {
  const CareState start = needs(80, 70, 60, 90);
  Herd h; h.setActive(0);
  h.load(1, start, true);
  Pet lone; lone.restore(start); lone.setShown(false);
  h.setRate(1, 320); lone.setStageRateQ8(320);           // a kid: every interval x1.25 shorter
  h.setNight(false); lone.setNight(false);               // boot by day (level only)

  stepBoth(h, lone, 2 * HOUR_MS);                        // a 2 h day
  assertSamePet(h.at(1), lone);
  TEST_ASSERT_TRUE(h.at(1).hunger() < 80);               // it really lived

  h.setNight(true); lone.setNight(true);                 // bedtime, nobody tucks in
  stepBoth(h, lone, 9 * HOUR_MS);
  assertSamePet(h.at(1), lone);
  h.setNight(false); lone.setNight(false);               // wake
  if (lone.takeWake()) lone.morningAppetite();           // what main does for `pet`
  assertSamePet(h.at(1), lone);
  TEST_ASSERT_TRUE(h.at(1).grumpy());
  TEST_ASSERT_TRUE(h.at(1).hunger() <= Pet::MORNING_HUNGER);

  h.setSchool(1, true); lone.setSchool(true);            // a school morning, 1/4 speed
  stepBoth(h, lone, 3 * HOUR_MS + 30000 * 7);            // odd length: the school remainder carries
  assertSamePet(h.at(1), lone);
  h.setSchool(1, false); lone.setSchool(false);
  stepBoth(h, lone, HOUR_MS);
  assertSamePet(h.at(1), lone);
}

// care-rules "Swap back later": a grown-up panda with Hunger 80 off screen for 2 h comes back at 50.
void test_swap_back_later(void) {
  Herd h; h.setActive(1);                                // the panda is on screen
  Pet panda(80);
  h.store(1, panda, true);                               // swap away from the panda
  h.setActive(0);                                        // (the duck is on screen)
  h.setNight(false);
  stepHerd(h, 2 * HOUR_MS);
  Pet back;
  TEST_ASSERT_TRUE(h.take(1, back));
  TEST_ASSERT_EQUAL_UINT8(50, back.hunger());
}

// care-rules "Off screen and forgotten": Hunger 0 for 2 h -> sick, 24 h sick -> grandma's.
void test_off_screen_forgotten_gets_sick_then_grandma(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(0), true);
  h.setNight(false);
  stepHerd(h, 2 * HOUR_MS);
  TEST_ASSERT_TRUE(h.at(1).sick());
  TEST_ASSERT_FALSE(h.at(1).state().away);
  stepHerd(h, 24 * HOUR_MS);
  TEST_ASSERT_EQUAL(int(Presence::Grandma), int(h.at(1).presence()));
}

// ---- inactive slots ----

void test_active_and_non_live_slots_never_touched(void) {
  const CareState s = needs(50, 50, 50, 50);
  Herd h; h.setActive(0);
  h.load(0, s, true);                                    // refused: the active slot is `pet`'s
  TEST_ASSERT_FALSE(h.live(0));
  h.load(1, s, true);                                    // live
  h.load(2, s, false);                                   // an egg's block: frozen
  Pet egg; egg.restore(s);
  h.store(3, egg, false);                                // swapped away from an egg: frozen
  h.store(4, Pet(40), true);
  Pet shown;
  TEST_ASSERT_TRUE(h.take(4, shown));                    // slot 4 is now on screen: its copy must not move
  const CareState was4 = h.at(4).state();

  h.setNight(false);
  h.setRate(2, 1024); h.setSchool(2, true); h.setSchool(3, true);
  stepHerd(h, 3 * HOUR_MS);
  h.setNight(true); h.setNight(false);
  h.catchUp(4 * HOUR_MS);
  h.morningAppetite();
  h.callHomeFromSchool();
  TEST_ASSERT_EQUAL(1, h.sendAllAway());

  assertSameState(Pet().state(), h.at(0).state());      // the refused load left it as built
  for (int i : {2, 3}) assertSameState(s, h.at(i).state());
  assertSameState(was4, h.at(4).state());
  TEST_ASSERT_FALSE(h.at(2).schoolWindow());
  TEST_ASSERT_EQUAL_UINT16(256, h.at(2).stageRateQ8());
  TEST_ASSERT_TRUE(h.at(1).state().away);
  TEST_ASSERT_TRUE(h.at(1).hunger() < 50);
}

// Storing the active slot vacates it: from then on the herd runs it.
void test_store_vacates_the_active_slot(void) {
  Herd h; h.setActive(5);
  h.store(5, Pet(60), true);
  TEST_ASSERT_EQUAL(-1, h.active());
  TEST_ASSERT_TRUE(h.offScreen(5));
  h.setActive(5);                                        // setActive drops a live copy: never both
  TEST_ASSERT_FALSE(h.live(5));
}

// ---- wakes ----

void test_wake_gives_morning_appetite_but_not_at_grandma(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(100), true);
  h.load(2, awayWith(100), true);
  h.load(3, needs(90, 90), true);
  h.setNight(false);
  h.setNight(true);
  stepHerd(h, HOUR_MS);
  h.setNight(false);                                     // wake edge
  for (int i : {1, 3}) {
    TEST_ASSERT_TRUE(h.at(i).hunger() <= Pet::MORNING_HUNGER);
    TEST_ASSERT_TRUE(h.at(i).thirst() <= Pet::MORNING_THIRST);
  }
  TEST_ASSERT_EQUAL_UINT8(100, h.at(2).hunger());
  TEST_ASSERT_EQUAL_UINT8(100, h.at(2).thirst());
}

// A pet loaded at boot sits off screen too: its missed bedtime waits until it is shown.
void test_loaded_pet_grumpy_waits_until_taken(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(100), true);
  TEST_ASSERT_FALSE(h.at(1).shown());
  h.setNight(false);
  h.setNight(true);
  stepHerd(h, Pet::TUCK_GRACE_MS);                       // nobody tucks it in
  h.setNight(false);
  TEST_ASSERT_TRUE(h.at(1).grumpy());
  stepHerd(h, 2 * HOUR_MS);                              // 2 h of day, off screen
  TEST_ASSERT_TRUE(h.at(1).grumpy());
  TEST_ASSERT_EQUAL_UINT32(Pet::GRUMPY_MS, h.at(1).grumpyLeftMs());
  Pet shown;
  TEST_ASSERT_TRUE(h.take(1, shown));
  TEST_ASSERT_TRUE(shown.shown());
  shown.update(Pet::GRUMPY_MS);                          // shown: the 30 min count
  TEST_ASSERT_FALSE(shown.grumpy());
}

// ---- catch-up ----

void test_catch_up_skips_grandma_and_keeps_the_floor(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(90), true);
  h.load(2, awayWith(90), true);
  h.load(3, needs(30), true);
  h.catchUp(3 * HOUR_MS);                                // care-rules "Every animal catches up"
  TEST_ASSERT_EQUAL_UINT8(45, h.at(1).hunger());
  TEST_ASSERT_EQUAL_UINT8(90, h.at(2).hunger());         // grandma's: skipped
  TEST_ASSERT_EQUAL_UINT8(Pet::CATCHUP_FLOOR, h.at(3).hunger());
  TEST_ASSERT_TRUE(h.at(1).thirst() >= Pet::CATCHUP_FLOOR);
}

// ---- call-home and holiday ----

void test_call_home_from_school_brings_only_school_pets(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(60), true);
  h.load(2, awayWith(10), true);
  h.load(3, needs(60), true);
  h.setSchool(1, true); h.setSchool(2, true);            // slot 3: no school today
  TEST_ASSERT_EQUAL(int(Presence::School), int(h.at(1).presence()));
  h.callHomeFromSchool();
  TEST_ASSERT_EQUAL(int(Presence::Home), int(h.at(1).presence()));
  TEST_ASSERT_EQUAL(int(Presence::Grandma), int(h.at(2).presence()));
  TEST_ASSERT_EQUAL_UINT8(10, h.at(2).hunger());         // not brought home from grandma's
  TEST_ASSERT_EQUAL(int(Presence::Home), int(h.at(3).presence()));
  TEST_ASSERT_EQUAL_UINT8(60, h.at(3).hunger());
}

void test_send_all_away_sends_every_live_pet(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(70), true);
  h.load(2, needs(70), true);
  h.load(3, needs(70), false);                           // an egg
  TEST_ASSERT_EQUAL(2, h.sendAllAway());
  TEST_ASSERT_EQUAL(int(Presence::Grandma), int(h.at(1).presence()));
  TEST_ASSERT_EQUAL(int(Presence::Grandma), int(h.at(2).presence()));
  TEST_ASSERT_EQUAL(int(Presence::Home), int(h.at(3).presence()));
  TEST_ASSERT_TRUE(h.update(MIN_MS));                    // the away flag is a change since load
  TEST_ASSERT_FALSE(h.update(MIN_MS));
}

// The count (and the boot log's "N animals went to grandma's") is only the pets that changed: one
// already at grandma's is left alone, and a second call finds nobody to send.
void test_send_all_away_counts_only_the_pets_that_moved(void) {
  Herd h; h.setActive(0);
  h.load(1, awayWith(70), true);                         // already at grandma's
  h.load(2, needs(70), true);
  const CareState was1 = h.at(1).state();
  TEST_ASSERT_EQUAL(1, h.sendAllAway());
  TEST_ASSERT_EQUAL(0, h.sendAllAway());
  assertSameState(was1, h.at(1).state());
  TEST_ASSERT_EQUAL(int(Presence::Grandma), int(h.at(2).presence()));
}

// ---- swap round trip and eggs ----

// One step short of a point stays one step short: the accumulator survives store/take.
void test_swap_round_trip_keeps_the_accumulator(void) {
  Pet p;
  p.update(HUNGER_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());
  Herd h; h.setActive(2);
  h.store(2, p, true);
  Pet q(10);
  TEST_ASSERT_TRUE(h.take(2, q));
  TEST_ASSERT_EQUAL(2, h.active());
  TEST_ASSERT_FALSE(h.live(2));                          // its copy here is stale now
  TEST_ASSERT_TRUE(q.shown());
  TEST_ASSERT_EQUAL_UINT8(100, q.hunger());
  q.update(1);
  TEST_ASSERT_EQUAL_UINT8(99, q.hunger());
  Pet viaSave; viaSave.restore(p.state());               // the old save round trip lost it
  viaSave.update(1);
  TEST_ASSERT_EQUAL_UINT8(100, viaSave.hunger());
}

void test_store_unnaps_and_unshows_the_copy(void) {
  Pet p(60);
  p.setStageNap(true);
  Herd h; h.setActive(0);
  h.store(1, p, true);
  TEST_ASSERT_FALSE(h.at(1).stageNapping());
  TEST_ASSERT_FALSE(h.at(1).shown());
  TEST_ASSERT_TRUE(p.shown());                           // main's own pet is never unshown by the herd
}

void test_eggs_are_not_live(void) {
  const CareState s = needs(20, 60, 60, 60);             // a low need: still no marker, no badge
  Pet egg; egg.restore(s);
  Herd h; h.setActive(0);
  h.store(4, egg, false);                                // swapping away from an egg
  TEST_ASSERT_FALSE(h.live(4));
  h.setNight(false);
  stepHerd(h, 10 * HOUR_MS);
  h.catchUp(4 * HOUR_MS);
  assertSameState(s, h.at(4).state());                   // frozen
  TEST_ASSERT_FALSE(h.othersNeedCare(false));
  Pet out(10);
  TEST_ASSERT_FALSE(h.take(4, out));                     // load it from the save instead
  TEST_ASSERT_EQUAL_UINT8(10, out.hunger());             // untouched
  TEST_ASSERT_EQUAL(4, h.active());
}

// ---- flags ----

void test_update_reports_only_flag_changes(void) {
  Herd h; h.setActive(0);
  h.load(1, needs(0), true);                             // sick after 2 h, grandma's 24 h later
  h.setNight(false);
  int changes = 0, sickAt = -1;
  for (int m = 1; m <= 26 * 60; m++) {
    if (h.update(MIN_MS)) { changes++; if (sickAt < 0) sickAt = m; }
  }
  TEST_ASSERT_EQUAL(2, changes);                         // sick, then away; meters alone never count
  TEST_ASSERT_EQUAL(120, sickAt);

  Herd n; n.setActive(0);
  n.load(1, needs(100), true);
  n.setNight(false);
  n.setNight(true);
  TEST_ASSERT_FALSE(n.update(Pet::TUCK_GRACE_MS - MIN_MS));
  TEST_ASSERT_TRUE(n.update(MIN_MS));                    // the missed bedtime
  TEST_ASSERT_FALSE(n.update(MIN_MS));
  n.setNight(false);                                     // the wake clears it: reported at the next update
  TEST_ASSERT_TRUE(n.update(MIN_MS));
}

// ---- badges ----

void test_badge_order_and_rules(void) {
  Pet ok;
  TEST_ASSERT_EQUAL(int(Badge::None), int(herd::badge(ok, true, false)));        // nothing needed
  Pet hungry(20);
  TEST_ASSERT_EQUAL(int(Badge::Food), int(herd::badge(hungry, true, false)));
  TEST_ASSERT_EQUAL(int(Badge::None), int(herd::badge(hungry, false, false)));   // an egg
  TEST_ASSERT_EQUAL(int(Badge::Drink), int(herd::badge(Pet(100, 25), true, false)));
  TEST_ASSERT_EQUAL(int(Badge::Play), int(herd::badge(Pet(100, 100, 25), true, false)));
  TEST_ASSERT_EQUAL(int(Badge::Clean), int(herd::badge(Pet(100, 100, 100, 25), true, false)));

  // house > moon > wish
  Pet away; away.restore(awayWith(20));
  TEST_ASSERT_EQUAL(int(Badge::House), int(herd::badge(away, true, false)));
  TEST_ASSERT_EQUAL(int(Badge::House), int(herd::badge(away, true, true)));
  TEST_ASSERT_EQUAL(int(Badge::Moon), int(herd::badge(hungry, true, true)));      // night: only the moon
  away.setSchool(true);                                  // grandma's wins over the school window
  TEST_ASSERT_EQUAL(int(Badge::House), int(herd::badge(away, true, false)));

  Pet tucked(20);                                        // tucked in with a low need: no badge
  tucked.setNight(false); tucked.setNight(true); tucked.tuckIn();
  TEST_ASSERT_TRUE(tucked.tucked());
  TEST_ASSERT_EQUAL(int(Badge::None), int(herd::badge(tucked, true, true)));

  Pet school(20);
  school.setSchool(true);
  TEST_ASSERT_EQUAL(int(Badge::None), int(herd::badge(school, true, false)));

  Pet sick; CareState s = sick.state(); s.sick = true; sick.restore(s);
  TEST_ASSERT_EQUAL(int(Badge::Medicine), int(herd::badge(sick, true, false)));
}

void test_others_need_care_ignores_active_grandma_and_school(void) {
  Herd h; h.setActive(0);
  h.load(1, awayWith(10), true);                         // grandma's: house only
  h.load(2, needs(10), true);
  h.setSchool(2, true);                                  // at school
  TEST_ASSERT_FALSE(h.othersNeedCare(false));
  h.load(3, needs(100, 25), true);                       // thirsty, home
  TEST_ASSERT_TRUE(h.othersNeedCare(false));
  Pet shown;
  TEST_ASSERT_TRUE(h.take(3, shown));                    // now on screen: it no longer counts
  TEST_ASSERT_FALSE(h.othersNeedCare(false));
  h.load(4, needs(100), true);                           // home, not tucked in, in the night window
  TEST_ASSERT_FALSE(h.othersNeedCare(false));
  TEST_ASSERT_TRUE(h.othersNeedCare(true));              // the moon counts
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_same_rules_as_a_lone_pet);
  RUN_TEST(test_swap_back_later);
  RUN_TEST(test_off_screen_forgotten_gets_sick_then_grandma);
  RUN_TEST(test_active_and_non_live_slots_never_touched);
  RUN_TEST(test_store_vacates_the_active_slot);
  RUN_TEST(test_wake_gives_morning_appetite_but_not_at_grandma);
  RUN_TEST(test_loaded_pet_grumpy_waits_until_taken);
  RUN_TEST(test_catch_up_skips_grandma_and_keeps_the_floor);
  RUN_TEST(test_call_home_from_school_brings_only_school_pets);
  RUN_TEST(test_send_all_away_sends_every_live_pet);
  RUN_TEST(test_send_all_away_counts_only_the_pets_that_moved);
  RUN_TEST(test_swap_round_trip_keeps_the_accumulator);
  RUN_TEST(test_store_unnaps_and_unshows_the_copy);
  RUN_TEST(test_eggs_are_not_live);
  RUN_TEST(test_update_reports_only_flag_changes);
  RUN_TEST(test_badge_order_and_rules);
  RUN_TEST(test_others_need_care_ignores_active_grandma_and_school);
  return UNITY_END();
}
