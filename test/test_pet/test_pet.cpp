#include <unity.h>
#include "pet.h"

// Per-need decay intervals (need-pacing D1), grown-up rate.
static const uint32_t HUNGER_MS = Pet::DECAY_MS[int(StatId::Hunger)];
static const uint32_t THIRST_MS = Pet::DECAY_MS[int(StatId::Thirst)];
static const uint32_t FUN_MS    = Pet::DECAY_MS[int(StatId::Fun)];   // the slowest timer: every timed need steps at least once

// hatch-and-grow D13: the stage rate shortens the decay/poop intervals (x1.5 baby, x1.25 kid)
static void test_stage_rate_speeds_decay() {
  Pet a, b, c;
  b.setStageRateQ8(384);   // baby
  c.setStageRateQ8(320);   // kid
  const uint32_t span = 12 * HUNGER_MS;   // 12 grown-up Hunger steps (divides evenly by x1.5 and x1.25)
  a.update(span); b.update(span); c.update(span);
  TEST_ASSERT_EQUAL_UINT8(100 - 12, a.hunger());
  TEST_ASSERT_EQUAL_UINT8(100 - 18, b.hunger());   // x1.5
  TEST_ASSERT_EQUAL_UINT8(100 - 15, c.hunger());   // x1.25
  // the catch-up uses the same intervals
  Pet d; d.setStageRateQ8(384);
  d.catchUp(span);
  TEST_ASSERT_EQUAL_UINT8(100 - 18, d.hunger());
}

// The rate touches the needs only: the sick onset still counts plain world time.
static void test_stage_rate_leaves_sick_timer() {
  Pet p; p.setStageRateQ8(384);
  p.load(0, 100, 100, 100, 0);
  p.update(Pet::SICK_MS - 1000);
  TEST_ASSERT_FALSE(p.sick());
  p.update(1000);
  TEST_ASSERT_TRUE(p.sick());
}

// A stage nap pauses the world like night sleep, shows Sleepy, and a care action ends it.
static void test_stage_nap_pauses_and_wakes() {
  Pet p(60);                                         // below FULL_AT, so the meal is taken
  p.update(Pet::EXCITED_MS);                         // settle past the Excited window
  p.setStageNap(true);
  TEST_ASSERT_TRUE(p.nightSleeping());
  TEST_ASSERT_FALSE(p.napping());                    // not the clock-unknown nap
  TEST_ASSERT_EQUAL(Emotion::Sleepy, p.emotion());
  p.update(FUN_MS * 5);
  TEST_ASSERT_EQUAL_UINT8(60, p.hunger());           // meters hold
  TEST_ASSERT_TRUE(p.meal());
  TEST_ASSERT_FALSE(p.stageNapping());
  TEST_ASSERT_FALSE(p.nightSleeping());
}

// power-saving D7: a dark gap is replayed in <= 60 s steps instead of 1 s steps. With hunger
// hitting 0 mid-gap, everything matches EXACTLY except one known quantisation: the sick-onset
// timer adds the whole step in which Hunger reached 0 (update() decays first, then counts the
// step as "empty"), so a 60 s step starts the onset up to 60 s EARLY (never late). The test
// pins that bound.
static int absDiff(int a, int b) { return a > b ? a - b : b - a; }

static void test_stepped_gap_matches_one_second_steps() {
  const uint32_t gap = 6u * 3600 * 1000;
  Pet fine, coarse;
  fine.load(20, 100, 100, 100, 0);       // hunger empties after ~80 min; sick 2 h later (~3 h 20 min)
  coarse.load(20, 100, 100, 100, 0);
  fine.update(Pet::EXCITED_MS);          // settle past the Excited window, as main's pet has
  coarse.update(Pet::EXCITED_MS);
  uint32_t sickFine = 0, sickCoarse = 0;
  for (uint32_t t = 0; t < gap; t += 1000)  { fine.update(1000);   if (!sickFine && fine.sick())     sickFine = t + 1000; }
  for (uint32_t t = 0; t < gap; t += 60000) { coarse.update(60000); if (!sickCoarse && coarse.sick()) sickCoarse = t + 60000; }
  TEST_ASSERT_TRUE(sickFine && sickCoarse);
  TEST_ASSERT_TRUE(sickCoarse <= sickFine);                  // never late
  TEST_ASSERT_TRUE(sickFine - sickCoarse < 60000);           // early by less than one step

  const CareState x = fine.state(), y = coarse.state();
  TEST_ASSERT_EQUAL_UINT8(x.hunger, y.hunger);   TEST_ASSERT_EQUAL_UINT8(0, y.hunger);
  TEST_ASSERT_EQUAL_UINT8(x.thirst, y.thirst);   TEST_ASSERT_EQUAL_UINT8(x.fun, y.fun);
  TEST_ASSERT_EQUAL_UINT8(x.hygiene, y.hygiene);
  TEST_ASSERT_EQUAL_UINT8(x.poop, y.poop);       TEST_ASSERT_EQUAL_UINT8(x.weight, y.weight);
  TEST_ASSERT_EQUAL(x.sick, y.sick);             TEST_ASSERT_TRUE(y.sick);
  TEST_ASSERT_EQUAL(x.away, y.away);
  TEST_ASSERT_EQUAL(int(fine.emotion()), int(coarse.emotion()));
  TEST_ASSERT_TRUE(absDiff(x.sickMin, y.sickMin) <= 1);      // saved minutes: the same early-onset step
}

void setUp(void) {}
void tearDown(void) {}

#define ASSERT_EMOTION(expected, pet) \
  TEST_ASSERT_EQUAL(int(expected), int((pet).emotion()))

// ---- hunger mechanics (unchanged) ----

void test_decay_tick(void) {
  Pet p(80);
  p.update(HUNGER_MS);
  TEST_ASSERT_EQUAL_UINT8(79, p.hunger());
}

void test_meal(void) {
  Pet p(40);
  p.meal();
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());
}

void test_meal_clamp(void) {
  Pet p(100);
  p.meal();                                       // (refused at 100; Hunger can't pass 100 either way)
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());
}

void test_meal_partial_clamp(void) {
  Pet p(Pet::FULL_AT - 1);                        // 79: the last Hunger a meal is taken at
  p.meal();
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());
}

void test_decay_clamp_zero(void) {
  Pet p(0);
  p.update(HUNGER_MS);
  TEST_ASSERT_EQUAL_UINT8(0, p.hunger());
}

// ---- the other three stats decay + replenish the same way ----

void test_thirst_decay_tick(void) {
  Pet p(100, 80);
  p.update(THIRST_MS);
  TEST_ASSERT_EQUAL_UINT8(79, p.thirst());
}

void test_fun_decay_tick(void) {
  Pet p(100, 100, 80);
  p.update(FUN_MS);
  TEST_ASSERT_EQUAL_UINT8(79, p.fun());
}

void test_hygiene_not_timed(void) {
  Pet p(100, 100, 100, 80);
  p.update(FUN_MS);   // hygiene is not on the decay timer, only poop
  TEST_ASSERT_EQUAL_UINT8(80, p.hygiene());
}

// care-rules "One step each": 4.8 min is one step for each of the three timers.
void test_one_step_each_in_4_8_min(void) {
  Pet p(80, 80, 80, 80);
  p.update(288000);
  TEST_ASSERT_EQUAL_UINT8(79, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(79, p.thirst());
  TEST_ASSERT_EQUAL_UINT8(79, p.fun());
  TEST_ASSERT_EQUAL_UINT8(80, p.hygiene());  // hygiene exempt from timed decay
}

// care-rules "Need decay rates": each need empties on its own pace, and not one interval sooner.
static uint8_t needOf(const Pet& p, StatId id) {
  switch (id) {
    case StatId::Hunger:  return p.hunger();
    case StatId::Thirst:  return p.thirst();
    case StatId::Fun:     return p.fun();
    case StatId::Hygiene: return p.hygiene();
  }
  return 0;
}

static void assertEmptiesIn(StatId id, uint32_t ms, uint16_t rateQ8 = 256) {
  Pet p; p.setStageRateQ8(rateQ8);
  const uint32_t iv = (uint32_t)((uint64_t)Pet::DECAY_MS[int(id)] * 256 / rateQ8);
  p.update(ms - iv);
  TEST_ASSERT_EQUAL_UINT8(1, needOf(p, id));   // one interval short: one point left
  p.update(iv);
  TEST_ASSERT_EQUAL_UINT8(0, needOf(p, id));
}

void test_hunger_empties_in_6h40(void) { assertEmptiesIn(StatId::Hunger, (6 * 60 + 40) * 60000UL); }
void test_thirst_empties_in_4h30(void) { assertEmptiesIn(StatId::Thirst, (4 * 60 + 30) * 60000UL); }
void test_fun_empties_in_8h(void)      { assertEmptiesIn(StatId::Fun,    8 * 3600000UL); }

// A baby (x1.5) empties Hunger in 6 h 40 / 1.5 = 4 h 26 min 40 s.
void test_baby_hunger_empties_1_5x_faster(void) {
  assertEmptiesIn(StatId::Hunger, (6 * 60 + 40) * 60000UL * 2 / 3, 384);
  Pet grown; grown.update((6 * 60 + 40) * 60000UL * 2 / 3);
  TEST_ASSERT_EQUAL_UINT8(34, grown.hunger());   // a grown-up has a third left at that point
}

void test_drink(void) {
  Pet a(100, 30); a.drink(); TEST_ASSERT_EQUAL_UINT8(80, a.thirst());    // +50
  Pet b(100, 70); b.drink(); TEST_ASSERT_EQUAL_UINT8(100, b.thirst());   // clamps
}

void test_play(void) {
  Pet p(100, 100, 40);
  p.play();
  TEST_ASSERT_EQUAL_UINT8(65, p.fun());
}

void test_drink_play_clamp(void) {
  Pet a(100, Pet::FULL_AT - 1); a.drink(); TEST_ASSERT_EQUAL_UINT8(100, a.thirst());   // 79: the last Thirst a drink is taken at
  Pet b(100, 100, 90); b.play(); TEST_ASSERT_EQUAL_UINT8(100, b.fun());
}

void test_clean_restores_hygiene(void) {
  Pet p(100, 100, 100, 40);
  p.clean();
  TEST_ASSERT_EQUAL_UINT8(80, p.hygiene());  // 40 + CLEAN_AMOUNT
}

// A cuddle (play-and-games D8b): clamped +Fun, no weight burn, not a care action.
void test_add_fun_clamps_and_is_not_a_play(void) {
  Pet p(100, 100, 50, 100);
  const uint8_t w = p.weight();
  p.addFun(3);
  TEST_ASSERT_EQUAL_UINT8(53, p.fun());
  TEST_ASSERT_EQUAL_UINT8(w, p.weight());
  p.addFun(200);
  TEST_ASSERT_EQUAL_UINT8(100, p.fun());
}

// ---- meal / snack / weight ----

void test_snack_and_play_weight(void) {
  Pet p(50, 100, 40, 100);
  p.snack();
  TEST_ASSERT_EQUAL_UINT8(55, p.fun());
  TEST_ASSERT_EQUAL_UINT8(60, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START + 2, p.weight());
  p.play();
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START + 1, p.weight());
  p.meal();                                       // a meal leaves weight alone
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START + 1, p.weight());
  CareState s = p.state(); s.weight = Pet::WEIGHT_MAX; p.restore(s);
  p.snack();
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_MAX, p.weight());     // clamped high
  s.weight = Pet::WEIGHT_MIN; p.restore(s);
  p.play();
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_MIN, p.weight());     // clamped low
}

// ---- refusal: a full tummy / a quenched pet (need-pacing D2) ----

void test_meal_refused_when_full(void) {
  Pet p(85, 100, 40);
  const uint8_t w = p.weight();
  TEST_ASSERT_TRUE(p.refusesFood());
  TEST_ASSERT_FALSE(p.meal());
  TEST_ASSERT_EQUAL_UINT8(85, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(40, p.fun());
  TEST_ASSERT_EQUAL_UINT8(w, p.weight());
  ASSERT_EMOTION(Emotion::Happy, p);              // no careHook: no Excited window either
}

void test_meal_line_is_80(void) {
  Pet a(Pet::FULL_AT - 1);                        // 79: eaten
  TEST_ASSERT_FALSE(a.refusesFood());
  TEST_ASSERT_TRUE(a.meal());
  TEST_ASSERT_EQUAL_UINT8(100, a.hunger());
  Pet b(Pet::FULL_AT);                            // 80: refused
  TEST_ASSERT_TRUE(b.refusesFood());
  TEST_ASSERT_FALSE(b.meal());
  TEST_ASSERT_EQUAL_UINT8(80, b.hunger());
}

// A treat fits until the tummy is completely full: taken at 90 (clamped to 100), refused only at 100.
void test_snack_refused_when_full(void) {
  Pet p(100, 100, 40);
  const uint8_t w = p.weight();
  TEST_ASSERT_FALSE(p.snack());
  TEST_ASSERT_EQUAL_UINT8(40, p.fun());
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(w, p.weight());
  Pet q(90, 100, 40);                             // above the meal's line: a snack is still taken
  const uint8_t qw = q.weight();
  TEST_ASSERT_TRUE(q.snack());
  TEST_ASSERT_EQUAL_UINT8(55, q.fun());
  TEST_ASSERT_EQUAL_UINT8(100, q.hunger());
  TEST_ASSERT_EQUAL_UINT8(qw + Pet::SNACK_WEIGHT, q.weight());
  TEST_ASSERT_FALSE(q.meal());                    // ... while a meal at 90 is refused
}

void test_drink_refused_when_not_thirsty(void) {
  Pet p(100, Pet::FULL_AT);
  TEST_ASSERT_TRUE(p.refusesDrink());
  TEST_ASSERT_FALSE(p.drink());
  TEST_ASSERT_EQUAL_UINT8(80, p.thirst());
  ASSERT_EMOTION(Emotion::Happy, p);
  Pet q(100, Pet::FULL_AT - 1);
  TEST_ASSERT_FALSE(q.refusesDrink());
  TEST_ASSERT_TRUE(q.drink());
  TEST_ASSERT_EQUAL_UINT8(100, q.thirst());
}

// A refusal is no care action: it does not count toward recovery, so a sick pet stays sick.
void test_refused_meals_do_not_cure(void) {
  Pet p;
  CareState s = p.state();
  s.hunger = 90; s.sick = true; s.sickCares = 0;
  p.restore(s);
  TEST_ASSERT_TRUE(p.sick());
  TEST_ASSERT_FALSE(p.meal());
  TEST_ASSERT_TRUE(p.sick());
  TEST_ASSERT_FALSE(p.meal());                    // two refusals: still not cured
  TEST_ASSERT_TRUE(p.sick());
  TEST_ASSERT_EQUAL_UINT8(0, p.state().sickCares);
  TEST_ASSERT_EQUAL_UINT8(90, p.hunger());
  TEST_ASSERT_FALSE(p.drink());                   // Thirst is 100 too: refused as well
  TEST_ASSERT_TRUE(p.sick());
  p.update(Pet::EXCITED_MS);
  ASSERT_EMOTION(Emotion::Sick, p);               // never Excited
}

// A refusal does not wake a night-sleeping pet (no careHook, so no wake window).
void test_refused_meal_keeps_night_sleep(void) {
  Pet p(90);
  p.setNight(true);
  p.sleepNow();
  TEST_ASSERT_TRUE(p.nightSleeping());
  TEST_ASSERT_FALSE(p.meal());
  TEST_ASSERT_TRUE(p.nightSleeping());
  TEST_ASSERT_FALSE(p.drink());                   // Thirst 100: refused
  TEST_ASSERT_TRUE(p.nightSleeping());
  ASSERT_EMOTION(Emotion::Sleepy, p);
  Pet q(60);                                      // a taken meal at night still wakes it
  q.setNight(true);
  q.sleepNow();
  TEST_ASSERT_TRUE(q.meal());
  TEST_ASSERT_FALSE(q.nightSleeping());
}

// ---- morning appetite (need-pacing D3) ----

// A real night -> day edge latches a wake; morning appetite then lowers Hunger and Thirst to 25.
void test_morning_appetite_on_wake_edge(void) {
  Pet p(77, 60, 70, 55);
  p.setNight(false);                            // boot by day (level only)
  p.setNight(true);                             // bedtime
  TEST_ASSERT_FALSE(p.takeWake());
  p.setNight(false);                            // the night ends
  TEST_ASSERT_TRUE(p.takeWake());
  p.morningAppetite();
  TEST_ASSERT_EQUAL_UINT8(Pet::MORNING_HUNGER, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(30, p.thirst());
  TEST_ASSERT_EQUAL_UINT8(70, p.fun());         // Fun and Hygiene unchanged
  TEST_ASSERT_EQUAL_UINT8(55, p.hygiene());
  TEST_ASSERT_FALSE(p.takeWake());              // taken: the latch is clear
}

void test_morning_appetite_keeps_a_lower_need(void) {
  Pet p(20, 50);
  p.morningAppetite();
  TEST_ASSERT_EQUAL_UINT8(20, p.hunger());      // already hungrier: stays
  TEST_ASSERT_EQUAL_UINT8(30, p.thirst());
  p.morningAppetite();                          // idempotent
  TEST_ASSERT_EQUAL_UINT8(20, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(30, p.thirst());
  Pet q(60, 28);
  q.morningAppetite();
  TEST_ASSERT_EQUAL_UINT8(28, q.thirst());      // already thirstier than 30: stays
}

// The first setNight() after boot only sets the level: no wake, whether it is day or night.
void test_boot_level_is_not_a_wake(void) {
  Pet p;
  p.setNight(false);
  TEST_ASSERT_FALSE(p.takeWake());
  p.setNight(false);                            // no change: not an edge either
  TEST_ASSERT_FALSE(p.takeWake());
  Pet q;
  q.setNight(true);                             // boot at night...
  q.setNight(false);                            // ...then the real wake is an edge
  TEST_ASSERT_TRUE(q.takeWake());
}

// A wake not taken before the next bedtime is dropped (a stale latch never fires later).
void test_untaken_wake_cleared_at_bedtime(void) {
  Pet p;
  p.setNight(true);
  p.setNight(false);
  p.setNight(true);                             // forced night again before main read it
  TEST_ASSERT_FALSE(p.takeWake());
}

// At grandma's the world is paused: nothing changes. At school it still applies (the pet woke).
void test_morning_appetite_away_and_school(void) {
  Pet p(77, 60);
  CareState s = p.state(); s.away = true; p.restore(s);
  p.morningAppetite();
  TEST_ASSERT_EQUAL_UINT8(77, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(60, p.thirst());
  Pet q(77, 60);
  q.setSchool(true);
  TEST_ASSERT_TRUE(q.presence() == Presence::School);
  q.morningAppetite();
  TEST_ASSERT_EQUAL_UINT8(25, q.hunger());
  TEST_ASSERT_EQUAL_UINT8(30, q.thirst());
}

// Not a care action: no Excited window.
void test_morning_appetite_is_not_care(void) {
  Pet p(77, 60);
  p.morningAppetite();
  ASSERT_EMOTION(Emotion::Hungry, p);           // Hunger 25 < 30: hungry, never Excited
}

// It stays hungry with a food wish for a while (Thirst drains faster but starts 5 higher), and
// after breakfast a few minutes later it is thirsty.
void test_morning_appetite_hungry_first_then_thirsty(void) {
  Pet p(77, 60);
  p.morningAppetite();
  TEST_ASSERT_TRUE(p.wish() == Wish::Food);
  p.update(20UL * 60 * 1000);                   // 20 min, no care (a teen): H 20, T 23
  ASSERT_EMOTION(Emotion::Hungry, p);
  TEST_ASSERT_TRUE(p.wish() == Wish::Food);
  TEST_ASSERT_TRUE(p.meal());
  ASSERT_EMOTION(Emotion::Excited, p);          // the meal's happy window first ...
  p.update(Pet::EXCITED_MS);
  ASSERT_EMOTION(Emotion::Thirsty, p);          // ... then thirsty
  TEST_ASSERT_TRUE(p.wish() == Wish::Drink);
}

// ---- poop mechanic ----

void test_poop_spawns_on_timer(void) {
  Pet p;
  p.update(Pet::POOP_INTERVAL_MS);
  TEST_ASSERT_EQUAL_UINT8(1, p.poopCount());
}

void test_poop_count_caps(void) {
  Pet p;
  p.update(Pet::POOP_INTERVAL_MS * (Pet::MAX_POOP + 3));
  TEST_ASSERT_EQUAL_UINT8(Pet::MAX_POOP, p.poopCount());
}

void test_poop_spawn_drops_hygiene(void) {
  Pet p;                                  // start hygiene 100
  p.update(Pet::POOP_INTERVAL_MS);        // 1 poop; hygiene drops only by the poop penalty
  TEST_ASSERT_EQUAL_UINT8(100 - Pet::POOP_SPAWN_PENALTY, p.hygiene());
}

void test_poop_ticks_count_at_cap(void) {
  Pet p(100, 100, 100, 40);
  p.load(100, 100, 100, 40, Pet::MAX_POOP);   // 4 poops showing, Hygiene 40
  p.update(Pet::POOP_INTERVAL_MS);
  TEST_ASSERT_EQUAL_UINT8(Pet::MAX_POOP, p.poopCount());   // no fifth poop
  TEST_ASSERT_EQUAL_UINT8(25, p.hygiene());                // but the tick still costs 15
}

void test_hygiene_empties_in_seven_ticks(void) {
  Pet p;                                       // Hygiene 100, never cleaned
  p.update(Pet::POOP_INTERVAL_MS * 6);
  TEST_ASSERT_EQUAL_UINT8(10, p.hygiene());
  p.update(Pet::POOP_INTERVAL_MS);             // 7th tick
  TEST_ASSERT_EQUAL_UINT8(0, p.hygiene());
  TEST_ASSERT_EQUAL_UINT8(Pet::MAX_POOP, p.poopCount());
}

void test_clean_removes_all_poop(void) {
  Pet p;
  p.update(Pet::POOP_INTERVAL_MS * 3);    // a few poops
  TEST_ASSERT_TRUE(p.poopCount() > 0);
  p.clean();
  TEST_ASSERT_EQUAL_UINT8(0, p.poopCount());
}

void test_clean_resets_poop_timer(void) {
  Pet p;
  p.update(Pet::POOP_INTERVAL_MS);
  p.clean();
  p.update(Pet::POOP_INTERVAL_MS - 1);    // not quite a full interval since clean
  TEST_ASSERT_EQUAL_UINT8(0, p.poopCount());
}

// ---- emotions: existing ----

void test_emotion_happy_default(void) {
  ASSERT_EMOTION(Emotion::Happy, Pet(100));
}

void test_emotion_hungry_boundary(void) {
  ASSERT_EMOTION(Emotion::Happy, Pet(30));
  ASSERT_EMOTION(Emotion::Hungry, Pet(29));
}

void test_emotion_sad_boundary(void) {
  ASSERT_EMOTION(Emotion::Hungry, Pet(15));
  ASSERT_EMOTION(Emotion::Sad, Pet(14));
}

void test_emotion_excited_then_expires(void) {
  Pet p(50);
  p.meal();
  ASSERT_EMOTION(Emotion::Excited, p);
  p.update(Pet::EXCITED_MS);
  ASSERT_EMOTION(Emotion::Happy, p);
}

void test_emotion_excited_on_drink_and_play(void) {
  Pet a(100, 50); a.drink(); ASSERT_EMOTION(Emotion::Excited, a);
  Pet b(100, 100, 50); b.play(); ASSERT_EMOTION(Emotion::Excited, b);
}

void test_emotion_sick_from_hunger(void) {
  Pet p(0);
  ASSERT_EMOTION(Emotion::Sad, p);
  p.update(Pet::SICK_MS);
  ASSERT_EMOTION(Emotion::Sick, p);
}

void test_idle_no_daytime_nap(void) {
  Pet p(100);
  p.update(Pet::NIGHT_WAKE_MS * 5);   // long idle by day → stays content, no nap
  ASSERT_EMOTION(Emotion::Happy, p);
}

void test_emotion_reading(void) {
  Pet p(5);
  p.read();
  ASSERT_EMOTION(Emotion::Reading, p);
  p.update(Pet::READING_MS);
  ASSERT_EMOTION(Emotion::Sad, p);
}

// ---- emotions: new needs ----

void test_emotion_thirsty(void) {
  ASSERT_EMOTION(Emotion::Happy, Pet(100, 30));
  ASSERT_EMOTION(Emotion::Thirsty, Pet(100, 29));
}

void test_emotion_bored(void) {
  ASSERT_EMOTION(Emotion::Bored, Pet(100, 100, 29));
}

void test_emotion_dirty(void) {
  ASSERT_EMOTION(Emotion::Dirty, Pet(100, 100, 100, 29));
}

void test_emotion_lowest_need_wins(void) {
  ASSERT_EMOTION(Emotion::Bored, Pet(100, 20, 10, 100));  // fun lower than thirst
}

void test_emotion_tie_breaks_by_statid(void) {
  ASSERT_EMOTION(Emotion::Thirsty, Pet(100, 20, 20, 100));  // Thirst precedes Fun
}

void test_emotion_sick_from_hygiene(void) {
  Pet p(100, 100, 100, 0);
  ASSERT_EMOTION(Emotion::Dirty, p);
  p.update(Pet::SICK_MS);
  ASSERT_EMOTION(Emotion::Sick, p);
}

void test_sick_latches_and_two_cares_cure(void) {
  Pet p(0);
  p.update(Pet::SICK_MS - 1);
  TEST_ASSERT_FALSE(p.sick());
  p.update(1);
  ASSERT_EMOTION(Emotion::Sick, p);
  p.meal();                                     // fills Hunger, but one care action is not enough
  p.update(Pet::EXCITED_MS);
  TEST_ASSERT_TRUE(p.sick());
  ASSERT_EMOTION(Emotion::Sick, p);             // the stat alone does not cure
  p.drink();                                    // second care action cures
  TEST_ASSERT_FALSE(p.sick());
  TEST_ASSERT_EQUAL_UINT16(0, p.state().zeroMin);
  TEST_ASSERT_EQUAL_UINT16(0, p.state().sickMin);
}

void test_medicine_cures_and_is_noop_when_well(void) {
  Pet p(0);
  p.medicine();                                 // not sick: nothing happens
  p.update(Pet::SICK_MS);
  TEST_ASSERT_TRUE(p.sick());
  p.medicine();
  TEST_ASSERT_FALSE(p.sick());
  p.update(Pet::SICK_MS - 1);                   // Hunger still 0: onset restarts from zero
  TEST_ASSERT_FALSE(p.sick());
}

void test_fed_in_time_resets_onset(void) {
  Pet p(0);
  p.update(Pet::SICK_MS - 600000);              // 1 h 50 min at zero
  p.meal();
  p.update(Pet::EXCITED_MS);
  TEST_ASSERT_EQUAL_UINT16(0, p.state().zeroMin);
  p.update(Pet::SICK_MS - 600000);              // would be sick if the timer had carried over
  TEST_ASSERT_FALSE(p.sick());
}

void test_day_sick_goes_to_grandma_and_call_home(void) {
  Pet p(0, 12, 70, 0);
  p.update(Pet::SICK_MS);
  TEST_ASSERT_TRUE(p.sick());
  p.update(Pet::AWAY_AFTER_SICK_MS - 1);
  TEST_ASSERT_TRUE(p.presence() == Presence::Home);
  p.update(1);
  TEST_ASSERT_TRUE(p.presence() == Presence::Grandma);
  CareState arrived = p.state(); arrived.weight = 31; p.restore(arrived);   // set on arrival: at home it would have drifted to 20 by now
  const uint8_t w = p.weight();
  const CareState gone = p.state();
  p.update(FUN_MS * 500);                       // the world is paused while away
  TEST_ASSERT_FALSE(p.meal()); TEST_ASSERT_FALSE(p.snack()); TEST_ASSERT_FALSE(p.drink());   // (hungry and thirsty: not a refusal)
  p.play(); p.clean();                          // and care is a no-op
  TEST_ASSERT_EQUAL_UINT8(gone.hunger, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(gone.poop, p.poopCount());
  TEST_ASSERT_EQUAL_UINT8(w, p.weight());
  p.load(0, 12, 70, 0, 3);                      // the spec's example needs, as they stood at grandma's
  p.callHome();
  TEST_ASSERT_TRUE(p.presence() == Presence::Home);
  TEST_ASSERT_FALSE(p.sick());
  TEST_ASSERT_EQUAL_UINT8(50, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(50, p.thirst());
  TEST_ASSERT_EQUAL_UINT8(70, p.fun());
  TEST_ASSERT_EQUAL_UINT8(50, p.hygiene());
  TEST_ASSERT_EQUAL_UINT8(0, p.poopCount());
  TEST_ASSERT_EQUAL_UINT8(w, p.weight());
}

// ---- school ----

void test_school_quarter_speed_and_home_early(void) {
  Pet home(100, 100, 100, 100), school(100, 100, 100, 100);
  school.setSchool(true);
  TEST_ASSERT_TRUE(school.presence() == Presence::School);
  for (int i = 0; i < 240; i++) school.update(60000);   // 4 h in 1-min frames (remainder carry)
  home.update(3600000);                                  // 1 h at home
  TEST_ASSERT_EQUAL_UINT8(home.hunger(), school.hunger());
  TEST_ASSERT_EQUAL_UINT8(home.hygiene(), school.hygiene());
  school.meal();                                         // care is a no-op at school
  TEST_ASSERT_EQUAL_UINT8(home.hunger(), school.hunger());
  school.callHome();                                     // home early, for the rest of the window
  TEST_ASSERT_TRUE(school.presence() == Presence::Home);
  school.setSchool(true);
  TEST_ASSERT_TRUE(school.presence() == Presence::Home);
  school.setSchool(false);                               // window ends -> next school day leaves again
  school.setSchool(true);
  TEST_ASSERT_TRUE(school.presence() == Presence::School);
}

// ---- night sleep ----

void test_night_sleep_pauses_world(void) {
  Pet p(50, 50, 50, 50);
  p.setNight(true);
  p.update(Pet::NIGHT_WAKE_MS + FUN_MS * 50);   // asleep, lots of time
  ASSERT_EMOTION(Emotion::Sleepy, p);
  TEST_ASSERT_EQUAL_UINT8(50, p.hunger());      // decay frozen while asleep
  TEST_ASSERT_EQUAL_UINT8(50, p.hygiene());
  TEST_ASSERT_EQUAL_UINT8(0, p.poopCount());    // no poop at night
}

void test_night_wake_on_action(void) {
  Pet p(50, 50, 50, 50);
  p.setNight(true);
  p.meal();                                     // care action opens the wake window
  TEST_ASSERT_FALSE(p.nightSleeping());
  p.update(HUNGER_MS);                          // within the window → normal decay
  TEST_ASSERT_EQUAL_UINT8(99, p.hunger());      // meal fills to 100, then - 1 decay
  p.update(Pet::NIGHT_WAKE_MS);                 // window elapses → back to sleep
  TEST_ASSERT_TRUE(p.nightSleeping());
}

void test_boot_at_night_sleeps_at_once(void) {
  Pet p(50, 50, 50, 50);
  p.setNight(true);                             // a boot inside the night (first input: the level)
  TEST_ASSERT_FALSE(p.nightSleeping());         // the fresh wake window...
  p.sleepNow();                                 // ...is skipped by the boot (power-saving 6.2)
  TEST_ASSERT_TRUE(p.nightSleeping());
  p.update(FUN_MS * 3);                         // no need changes while it sleeps
  TEST_ASSERT_EQUAL_UINT8(50, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(50, p.fun());
  TEST_ASSERT_FALSE(p.tucked());                // not a tuck-in, not care
}

void test_night_off_is_normal(void) {
  Pet p(50, 50, 50, 50);                        // nightMode defaults false
  p.update(HUNGER_MS);
  TEST_ASSERT_FALSE(p.nightSleeping());
  TEST_ASSERT_EQUAL_UINT8(49, p.hunger());      // decays as usual
}

void test_missed_bedtime_grumpy_morning(void) {
  Pet p(100, 100, 100, 100);
  p.setNight(false);                            // boot by day (level only)
  p.setNight(true);                             // bedtime
  p.update(Pet::TUCK_GRACE_MS);                 // nobody tucks it in for an hour
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());     // night still pauses the world
  p.setNight(false);                            // wake
  ASSERT_EMOTION(Emotion::Grumpy, p);
  const uint8_t fun = p.fun();
  p.update(60000);
  p.play();                                     // any care action ends it
  p.update(Pet::EXCITED_MS);
  ASSERT_EMOTION(Emotion::Happy, p);
  TEST_ASSERT_EQUAL_UINT8(fun > 75 ? 100 : fun + Pet::PLAY_AMOUNT, p.fun());   // exactly what play gives

  p.setNight(true);                             // next night: tucked in within the hour
  p.tuckIn();
  TEST_ASSERT_TRUE(p.nightSleeping());          // sleeps at once
  p.update(Pet::TUCK_GRACE_MS * 3);
  p.setNight(false);
  ASSERT_EMOTION(Emotion::Happy, p);
}

// every-animal-alive D5: an off-screen animal keeps its grumpy morning until it is shown.
static void missBedtimeAndWake(Pet& p) {
  p.setNight(false);                            // boot by day (level only)
  p.setNight(true);                             // bedtime
  p.update(Pet::TUCK_GRACE_MS);                 // nobody tucks it in for an hour
  p.setNight(false);                            // wake: grumpy
}

void test_unshown_grumpy_waits_until_shown(void) {
  Pet p(100, 100, 100, 100);
  p.setShown(false);
  missBedtimeAndWake(p);
  TEST_ASSERT_TRUE(p.grumpy());
  for (int i = 0; i < 120; i++) p.update(60000);   // 2 h of day off screen
  TEST_ASSERT_TRUE(p.grumpy());                    // the mood waited
  TEST_ASSERT_EQUAL_UINT32(Pet::GRUMPY_MS, p.grumpyLeftMs());
  p.setShown(true);                                // shown: the 30 min now count
  p.update(Pet::GRUMPY_MS - 1000);
  TEST_ASSERT_TRUE(p.grumpy());
  p.update(1000);
  TEST_ASSERT_FALSE(p.grumpy());
}

void test_unshown_grumpy_ends_at_bedtime(void) {
  Pet p(100, 100, 100, 100);
  p.setShown(false);
  missBedtimeAndWake(p);
  p.update(12UL * 3600000);                        // a whole day, never shown
  TEST_ASSERT_TRUE(p.grumpy());
  p.setNight(true);                                // the next bedtime ends it
  TEST_ASSERT_FALSE(p.grumpy());
  p.tuckIn();                                      // tucked in this time
  p.update(Pet::TUCK_GRACE_MS * 2);
  p.setNight(false);                               // tucked in that night: not grumpy the morning after
  TEST_ASSERT_FALSE(p.grumpy());
}

// ---- boot catch-up ----

void test_catch_up_floor_and_not_sick(void) {
  Pet p(30, 10, 100, 100);
  p.catchUp(4UL * 3600000);                     // 4 h of world time
  TEST_ASSERT_EQUAL_UINT8(25, p.hunger());      // stops at one heart
  TEST_ASSERT_EQUAL_UINT8(10, p.thirst());      // already below the floor: untouched
  TEST_ASSERT_EQUAL_UINT8(50, p.fun());         // 100 - 50 steps
  TEST_ASSERT_EQUAL_UINT8(3, p.poopCount());    // 3 poop ticks in 4 h
  TEST_ASSERT_EQUAL_UINT8(55, p.hygiene());
  TEST_ASSERT_FALSE(p.sick());
  TEST_ASSERT_EQUAL_UINT16(0, p.state().zeroMin);
}

// Each need walks its own interval in the catch-up, and the floor still holds.
void test_catch_up_per_need_steps_floor(void) {
  Pet p(100, 100, 100, 100);
  p.catchUp(4UL * 3600000);                     // 4 h: Hunger 60 steps, Thirst 88, Fun 50
  TEST_ASSERT_EQUAL_UINT8(40, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(25, p.thirst());      // 100 - 88 = 12 -> floored at 25
  TEST_ASSERT_EQUAL_UINT8(50, p.fun());
  TEST_ASSERT_FALSE(p.sick());
}

// ---- weight drift (visible-weight D1) ----

static const uint32_t DRIFT_MS = Pet::WEIGHT_DRIFT_MS;
static const uint32_t HOUR_MS  = 3600000;

static void setWeight(Pet& p, uint8_t w) { CareState s = p.state(); s.weight = w; p.restore(s); }   // (restore leaves the accumulators alone)
static void runHours(Pet& p, int hours) { for (int i = 0; i < hours; i++) p.update(HOUR_MS); }

// Every 2 h of world time moves weight 1 step toward 20, from either side; 20 stays 20.
void test_weight_drifts_toward_start(void) {
  Pet a, b, c;
  setWeight(a, 30); setWeight(b, 12); setWeight(c, Pet::WEIGHT_START);
  runHours(a, 8); runHours(b, 4); runHours(c, 10);
  TEST_ASSERT_EQUAL_UINT8(26, a.weight());                  // a treat day fades
  TEST_ASSERT_EQUAL_UINT8(14, b.weight());                  // a lean pet fills back out
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START, c.weight());
}

// Not one step early: 2 h - 1 ms leaves it, the last ms moves it. The remainder carries across calls.
void test_weight_drift_interval_and_carry(void) {
  Pet p;
  setWeight(p, 30);
  p.update(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.update(1);
  TEST_ASSERT_EQUAL_UINT8(29, p.weight());
  p.update(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(29, p.weight());
  p.update(1);
  TEST_ASSERT_EQUAL_UINT8(28, p.weight());
  Pet q;                                                    // the device check: four 1 h steps = two weight steps
  setWeight(q, 30);
  runHours(q, 4);
  TEST_ASSERT_EQUAL_UINT8(28, q.weight());
}

// Snack and play still add and burn on top; drift only pulls toward 20 and keeps its own clock.
void test_weight_drift_with_snack_and_play(void) {
  Pet p(60, 100, 40, 100);
  TEST_ASSERT_TRUE(p.snack());                              // 20 -> 22
  p.update(HOUR_MS);
  TEST_ASSERT_TRUE(p.snack());                              // 24 (the snack does not reset the drift clock)
  TEST_ASSERT_EQUAL_UINT8(24, p.weight());
  p.update(HOUR_MS);                                        // 2 h since boot: one step
  TEST_ASSERT_EQUAL_UINT8(23, p.weight());
  p.play();
  TEST_ASSERT_EQUAL_UINT8(22, p.weight());
  p.update(DRIFT_MS);
  TEST_ASSERT_EQUAL_UINT8(21, p.weight());
}

// Drift stops exactly at 20: no overshoot, no uint8 wrap, from either side and from the clamp ends.
void test_weight_drift_stops_at_start(void) {
  Pet a, b, c, d;
  setWeight(a, 21); setWeight(b, 19); setWeight(c, Pet::WEIGHT_MAX); setWeight(d, Pet::WEIGHT_MIN);
  a.catchUp(3 * DRIFT_MS); b.catchUp(3 * DRIFT_MS); c.catchUp(3 * DRIFT_MS); d.catchUp(3 * DRIFT_MS);   // 3 steps: 1 is enough for a and b
  TEST_ASSERT_EQUAL_UINT8(20, a.weight());
  TEST_ASSERT_EQUAL_UINT8(20, b.weight());
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_MAX - 3, c.weight());
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_MIN + 3, d.weight());
  Pet e, f, g, h;
  setWeight(e, 25); setWeight(f, 12); setWeight(g, Pet::WEIGHT_MAX); setWeight(h, Pet::WEIGHT_MIN);
  e.catchUp(100 * HOUR_MS); f.catchUp(100 * HOUR_MS); g.catchUp(100 * HOUR_MS); h.catchUp(100 * HOUR_MS);
  TEST_ASSERT_EQUAL_UINT8(20, e.weight());
  TEST_ASSERT_EQUAL_UINT8(20, f.weight());
  TEST_ASSERT_EQUAL_UINT8(20, g.weight());
  TEST_ASSERT_EQUAL_UINT8(20, h.weight());
  Pet w;                                                    // live clock: it settles at 20 and stays there
  setWeight(w, 21);
  runHours(w, 2);
  TEST_ASSERT_EQUAL_UINT8(20, w.weight());
  runHours(w, 6);
  TEST_ASSERT_EQUAL_UINT8(20, w.weight());
  setWeight(w, 19);                                         // 8 h in, the clock sits on an interval boundary
  w.update(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(19, w.weight());
  w.update(1);
  TEST_ASSERT_EQUAL_UINT8(20, w.weight());
}

// A huge catch-up on a non-empty accumulator: the 64-bit sum neither wraps nor loses the carried remainder.
void test_weight_drift_large_catch_up(void) {
  Pet p;
  p.update(DRIFT_MS - 1);                                   // the accumulator now sits 1 ms short of a step
  setWeight(p, Pet::WEIGHT_MAX);
  p.catchUp(UINT32_MAX);                                    // ~1193 h: far more steps than weight to move
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START, p.weight());
  const uint32_t rem = (uint32_t)(((uint64_t)(DRIFT_MS - 1) + UINT32_MAX) % DRIFT_MS);   // what must be carried
  setWeight(p, 30);
  p.update(DRIFT_MS - rem - 1);                             // one ms short of the next step ...
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.update(1);                                              // ... and it lands exactly on the carried boundary
  TEST_ASSERT_EQUAL_UINT8(29, p.weight());
  Pet q;
  setWeight(q, Pet::WEIGHT_MIN);
  q.catchUp(UINT32_MAX);
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START, q.weight());
}

// Night sleep pauses the drift like every world timer; the clock is not charged while it sleeps.
void test_weight_drift_pauses_at_night(void) {
  Pet p;
  setWeight(p, 30);
  p.setNight(true);
  p.update(Pet::NIGHT_WAKE_MS);                             // asleep
  TEST_ASSERT_TRUE(p.nightSleeping());
  runHours(p, 10);                                          // a 10 h night
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.setNight(false);                                        // morning: still 30, and a full 2 h is still needed
  p.update(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.update(1);
  TEST_ASSERT_EQUAL_UINT8(29, p.weight());
  Pet n;                                                    // the naps pause it the same way
  setWeight(n, 30);
  n.setStageNap(true);
  runHours(n, 4);
  n.setStageNap(false); n.setNap(true);
  runHours(n, 4);
  TEST_ASSERT_EQUAL_UINT8(30, n.weight());
  n.setNap(false);
  n.update(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(30, n.weight());
  n.update(1);
  TEST_ASSERT_EQUAL_UINT8(29, n.weight());
}

// At grandma's the world is paused: no drift, and no catch-up either. Back home it runs from where it stood.
void test_weight_drift_pauses_at_grandma(void) {
  Pet p;
  CareState s = p.state(); s.weight = 30; s.away = true; p.restore(s);
  p.update(10 * HOUR_MS);
  p.catchUp(4 * HOUR_MS);
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.callHome();
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());                  // nothing is lost coming home
  p.update(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.update(1);
  TEST_ASSERT_EQUAL_UINT8(29, p.weight());
}

// School runs the world clock at 1/4: 8 real hours there are one weight step.
void test_weight_drift_quarter_speed_at_school(void) {
  Pet p;
  setWeight(p, 30);
  p.setSchool(true);
  TEST_ASSERT_TRUE(p.presence() == Presence::School);
  for (int i = 0; i < 479; i++) p.update(60000);            // 7 h 59 real = 1 h 59 min 45 s of world
  TEST_ASSERT_EQUAL_UINT8(30, p.weight());
  p.update(60000);                                          // 8 h real = exactly 2 h of world
  TEST_ASSERT_EQUAL_UINT8(29, p.weight());
  for (int i = 0; i < 480; i++) p.update(60000);            // another 8 h
  TEST_ASSERT_EQUAL_UINT8(28, p.weight());
}

// Boot catch-up applies the drift for the caught-up world time (no floor), sharing the live carry.
void test_weight_drift_in_catch_up(void) {
  Pet p;
  setWeight(p, 25);
  p.catchUp(4 * HOUR_MS);
  TEST_ASSERT_EQUAL_UINT8(23, p.weight());
  Pet q;
  setWeight(q, 25);
  q.catchUp(DRIFT_MS - 1);
  TEST_ASSERT_EQUAL_UINT8(25, q.weight());
  q.catchUp(0);                                             // nothing to catch up
  TEST_ASSERT_EQUAL_UINT8(25, q.weight());
  q.update(1);                                              // the live clock continues from the catch-up's remainder
  TEST_ASSERT_EQUAL_UINT8(24, q.weight());
  Pet r;
  setWeight(r, 15);
  r.catchUp(4 * HOUR_MS);                                   // the lean side moves up
  TEST_ASSERT_EQUAL_UINT8(17, r.weight());
}

// ---- persistence ----

void test_load_restores_state(void) {
  Pet p;
  p.load(40, 55, 60, 25, 2);
  TEST_ASSERT_EQUAL_UINT8(40, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(55, p.thirst());
  TEST_ASSERT_EQUAL_UINT8(60, p.fun());
  TEST_ASSERT_EQUAL_UINT8(25, p.hygiene());
  TEST_ASSERT_EQUAL_UINT8(2,  p.poopCount());
}

void test_load_clamps_corrupt(void) {
  Pet p;
  p.load(200, 200, 200, 200, 99);            // out-of-range (corrupt NVS)
  TEST_ASSERT_EQUAL_UINT8(100, p.hunger());
  TEST_ASSERT_EQUAL_UINT8(Pet::MAX_POOP, p.poopCount());
}

void test_state_round_trip_and_clamp(void) {
  Pet p;
  CareState s = p.state();
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_START, s.weight);
  s.hunger = 40; s.poop = 2; s.weight = 33; s.away = true; s.sickCares = 1; s.sickMin = 90;
  p.restore(s);
  const CareState r = p.state();
  TEST_ASSERT_EQUAL_UINT8(40, r.hunger);
  TEST_ASSERT_EQUAL_UINT8(33, r.weight);
  TEST_ASSERT_TRUE(r.away);
  TEST_ASSERT_EQUAL_UINT16(90, r.sickMin);
  p.load(10, 10, 10, 10, 0);                 // load() keeps the non-need fields
  TEST_ASSERT_TRUE(p.state().away);
  s.weight = 0; s.sickCares = 9; s.sickMin = 60000;   // corrupt NVS
  p.restore(s);
  TEST_ASSERT_EQUAL_UINT8(Pet::WEIGHT_MIN, p.weight());
  TEST_ASSERT_EQUAL_UINT8(Pet::CURE_CARE_ACTIONS, p.state().sickCares);
  TEST_ASSERT_EQUAL_UINT16(Pet::SICK_MIN_MAX, p.state().sickMin);
}

// ---- wishes (books-tricks-wishes D7) ----

void test_wish_none_when_all_needs_fine(void) {
  TEST_ASSERT_EQUAL(int(Wish::None), int(Pet(100, 100, 100, 100).wish()));
  TEST_ASSERT_EQUAL(int(Wish::None), int(Pet(40, 40, 40, 40).wish()));   // exactly the threshold: no wish
  TEST_ASSERT_EQUAL(int(Pet::WISH_THRESHOLD), 40);
}

void test_wish_below_threshold_per_need(void) {
  TEST_ASSERT_EQUAL(int(Wish::Food),  int(Pet(39, 100, 100, 100).wish()));   // 39: a wish
  TEST_ASSERT_EQUAL(int(Wish::Drink), int(Pet(100, 35, 100, 100).wish()));
  TEST_ASSERT_EQUAL(int(Wish::Play),  int(Pet(100, 100, 39, 100).wish()));
  TEST_ASSERT_EQUAL(int(Wish::Clean), int(Pet(100, 100, 100, 39).wish()));
}

void test_wish_comes_before_the_sad_face(void) {
  Pet p(100, 35, 100, 100);   // 30 <= Thirst < 40: asks, but the face is still content
  TEST_ASSERT_EQUAL(int(Wish::Drink), int(p.wish()));
  ASSERT_EMOTION(Emotion::Happy, p);
}

void test_wish_lowest_need_wins_and_ties_by_statid(void) {
  TEST_ASSERT_EQUAL(int(Wish::Play), int(Pet(35, 30, 10, 20).wish()));       // fun is the lowest
  TEST_ASSERT_EQUAL(int(Wish::Food), int(Pet(20, 100, 20, 100).wish()));     // Hunger precedes Fun
  TEST_ASSERT_EQUAL(int(Wish::Drink), int(Pet(100, 20, 20, 20).wish()));     // Thirst precedes Fun and Hygiene
}

void test_wish_medicine_when_sick(void) {
  Pet p(100, 100, 100, 10);
  TEST_ASSERT_EQUAL(int(Wish::Clean), int(p.wish()));
  CareState s = p.state(); s.sick = true; p.restore(s);
  TEST_ASSERT_EQUAL(int(Wish::Medicine), int(p.wish()));   // sick: medicine, not soap
  p.load(100, 100, 100, 100, 0);                           // sick even with every need fine
  TEST_ASSERT_EQUAL(int(Wish::Medicine), int(p.wish()));
  p.medicine();                                            // medicine cures it at once
  TEST_ASSERT_FALSE(p.sick());
  TEST_ASSERT_EQUAL(int(Wish::None), int(p.wish()));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_decay_tick);
  RUN_TEST(test_add_fun_clamps_and_is_not_a_play);
  RUN_TEST(test_meal);
  RUN_TEST(test_meal_clamp);
  RUN_TEST(test_meal_partial_clamp);
  RUN_TEST(test_decay_clamp_zero);
  RUN_TEST(test_thirst_decay_tick);
  RUN_TEST(test_fun_decay_tick);
  RUN_TEST(test_hygiene_not_timed);
  RUN_TEST(test_one_step_each_in_4_8_min);
  RUN_TEST(test_hunger_empties_in_6h40);
  RUN_TEST(test_thirst_empties_in_4h30);
  RUN_TEST(test_fun_empties_in_8h);
  RUN_TEST(test_baby_hunger_empties_1_5x_faster);
  RUN_TEST(test_drink);
  RUN_TEST(test_play);
  RUN_TEST(test_drink_play_clamp);
  RUN_TEST(test_clean_restores_hygiene);
  RUN_TEST(test_snack_and_play_weight);
  RUN_TEST(test_meal_refused_when_full);
  RUN_TEST(test_meal_line_is_80);
  RUN_TEST(test_snack_refused_when_full);
  RUN_TEST(test_drink_refused_when_not_thirsty);
  RUN_TEST(test_refused_meals_do_not_cure);
  RUN_TEST(test_refused_meal_keeps_night_sleep);
  RUN_TEST(test_poop_spawns_on_timer);
  RUN_TEST(test_poop_count_caps);
  RUN_TEST(test_poop_spawn_drops_hygiene);
  RUN_TEST(test_poop_ticks_count_at_cap);
  RUN_TEST(test_hygiene_empties_in_seven_ticks);
  RUN_TEST(test_clean_removes_all_poop);
  RUN_TEST(test_clean_resets_poop_timer);
  RUN_TEST(test_emotion_happy_default);
  RUN_TEST(test_emotion_hungry_boundary);
  RUN_TEST(test_emotion_sad_boundary);
  RUN_TEST(test_emotion_excited_then_expires);
  RUN_TEST(test_emotion_excited_on_drink_and_play);
  RUN_TEST(test_emotion_sick_from_hunger);
  RUN_TEST(test_idle_no_daytime_nap);
  RUN_TEST(test_emotion_reading);
  RUN_TEST(test_emotion_thirsty);
  RUN_TEST(test_emotion_bored);
  RUN_TEST(test_emotion_dirty);
  RUN_TEST(test_emotion_lowest_need_wins);
  RUN_TEST(test_emotion_tie_breaks_by_statid);
  RUN_TEST(test_emotion_sick_from_hygiene);
  RUN_TEST(test_sick_latches_and_two_cares_cure);
  RUN_TEST(test_medicine_cures_and_is_noop_when_well);
  RUN_TEST(test_fed_in_time_resets_onset);
  RUN_TEST(test_day_sick_goes_to_grandma_and_call_home);
  RUN_TEST(test_school_quarter_speed_and_home_early);
  RUN_TEST(test_night_sleep_pauses_world);
  RUN_TEST(test_night_wake_on_action);
  RUN_TEST(test_boot_at_night_sleeps_at_once);
  RUN_TEST(test_night_off_is_normal);
  RUN_TEST(test_missed_bedtime_grumpy_morning);
  RUN_TEST(test_unshown_grumpy_waits_until_shown);
  RUN_TEST(test_unshown_grumpy_ends_at_bedtime);
  RUN_TEST(test_catch_up_floor_and_not_sick);
  RUN_TEST(test_catch_up_per_need_steps_floor);
  RUN_TEST(test_weight_drifts_toward_start);
  RUN_TEST(test_weight_drift_interval_and_carry);
  RUN_TEST(test_weight_drift_with_snack_and_play);
  RUN_TEST(test_weight_drift_stops_at_start);
  RUN_TEST(test_weight_drift_large_catch_up);
  RUN_TEST(test_weight_drift_pauses_at_night);
  RUN_TEST(test_weight_drift_pauses_at_grandma);
  RUN_TEST(test_weight_drift_quarter_speed_at_school);
  RUN_TEST(test_weight_drift_in_catch_up);
  RUN_TEST(test_load_restores_state);
  RUN_TEST(test_load_clamps_corrupt);
  RUN_TEST(test_state_round_trip_and_clamp);
  RUN_TEST(test_stage_rate_speeds_decay);
  RUN_TEST(test_stage_rate_leaves_sick_timer);
  RUN_TEST(test_stage_nap_pauses_and_wakes);
  RUN_TEST(test_stepped_gap_matches_one_second_steps);
  RUN_TEST(test_wish_none_when_all_needs_fine);
  RUN_TEST(test_wish_below_threshold_per_need);
  RUN_TEST(test_wish_comes_before_the_sad_face);
  RUN_TEST(test_wish_lowest_need_wins_and_ties_by_statid);
  RUN_TEST(test_wish_medicine_when_sick);
  RUN_TEST(test_morning_appetite_on_wake_edge);
  RUN_TEST(test_morning_appetite_keeps_a_lower_need);
  RUN_TEST(test_boot_level_is_not_a_wake);
  RUN_TEST(test_untaken_wake_cleared_at_bedtime);
  RUN_TEST(test_morning_appetite_away_and_school);
  RUN_TEST(test_morning_appetite_is_not_care);
  RUN_TEST(test_morning_appetite_hungry_first_then_thirsty);
  return UNITY_END();
}
