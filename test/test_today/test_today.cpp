#include <unity.h>
#include <string.h>
#include "core/today.h"

using namespace today;

void setUp(void) {}
void tearDown(void) {}

static const uint8_t FOUR_VISITORS = 0x0F;          // butterfly, ladybug, snail, bird: a world without hedgehog or frog
static const uint8_t ICON_IDEAS =                    // the ideas whose picture exists today (book, Catch, Memory)
    (uint8_t)(1u << ((uint8_t)Idea::Book - 1)) | (uint8_t)(1u << ((uint8_t)Idea::Catch - 1)) |
    (uint8_t)(1u << ((uint8_t)Idea::Memory - 1));

static TodayRec fresh() { TodayRec r; memset(&r, 0, sizeof(r)); return r; }

// A small deterministic step generator for the simulated calendar (1..5 days between seen days).
static uint32_t s_lcg = 12345;
static int nextGap() { s_lcg = s_lcg * 1103515245UL + 12345UL; return 1 + (int)((s_lcg >> 16) % 5); }

// 1000 seen days through look() for one slot and one visitor mask, in or out of the snow season. The test keeps
// its own history of seen scenes (not the record's recent[]) and checks the rules against it.
static void simulate(uint8_t slot, uint8_t visitors, bool snowSeason) {
  const uint16_t cand = sceneMask(visitors);
  TodayRec r = fresh();
  uint8_t hist[1000];
  uint16_t seen = 0;                                  // which scenes came up at least once
  int snowDays = 0, rainDays = 0;
  uint16_t day = 20792;                               // a calendar grove day (2026-12-05)
  Idea prevIdea = Idea::None;
  for (int n = 0; n < 1000; n++) {
    day = (uint16_t)(day + nextGap());                // unseen days in between don't count as history
    TEST_ASSERT_TRUE(look(r, day, slot, cand, ICON_IDEAS));
    TEST_ASSERT_FALSE(look(r, day, slot, cand, ICON_IDEAS));   // a second look the same day changes nothing
    const uint8_t s = r.scene;
    TEST_ASSERT_TRUE(s >= 1 && s <= SCENE_MAX);
    TEST_ASSERT_TRUE(cand & (1u << s));               // only a candidate (no hedgehog for a world without)
    if (n >= 1) TEST_ASSERT_NOT_EQUAL(hist[n - 1], s);   // never the last seen day's scene
    if (isVisitor((Scene)s))                          // no visitor back within the last three seen days
      for (int k = 1; k <= 3 && n - k >= 0; k++) TEST_ASSERT_NOT_EQUAL(hist[n - k], s);
    if (n >= 1) {                                     // the record's history matches the test's own
      TEST_ASSERT_EQUAL_UINT8(hist[n - 1], r.recent[0]);
      if (n >= 2) TEST_ASSERT_EQUAL_UINT8(hist[n - 2], r.recent[1]);
      if (n >= 3) TEST_ASSERT_EQUAL_UINT8(hist[n - 3], r.recent[2]);
    }
    TEST_ASSERT_NOT_EQUAL((uint8_t)Idea::None, r.idea);
    TEST_ASSERT_TRUE(ICON_IDEAS & ideaBit((Idea)r.idea));
    TEST_ASSERT_NOT_EQUAL((uint8_t)prevIdea, r.idea);  // never the previous idea
    prevIdea = (Idea)r.idea;
    if (s == (uint8_t)Scene::Wet) (wetLooksLikeSnow(snowSeason, true) ? snowDays : rainDays)++;
    hist[n] = s;
    seen |= (uint16_t)(1u << s);
  }
  TEST_ASSERT_EQUAL_HEX16(cand, seen);                // every candidate comes up (the hash spreads)
  TEST_ASSERT_TRUE(snowSeason ? (snowDays > 0 && rainDays == 0) : (rainDays > 0 && snowDays == 0));
}

void test_1000_seen_days_for_8_slots_all_visitors(void) {
  for (uint8_t slot = 0; slot < 8; slot++) {
    simulate(slot, ALL_VISITORS, false);
    simulate(slot, ALL_VISITORS, true);
  }
}

void test_1000_seen_days_for_8_slots_four_visitors(void) {
  for (uint8_t slot = 0; slot < 8; slot++) {
    simulate(slot, FOUR_VISITORS, false);
    simulate(slot, FOUR_VISITORS, true);
  }
}

void test_the_same_inputs_give_the_same_scene_and_idea(void) {
  const uint8_t recent[3] = {(uint8_t)Scene::Wind, (uint8_t)Scene::Snail, (uint8_t)Scene::Wet};
  for (uint16_t day = 1; day < 400; day++)
    for (uint8_t slot = 0; slot < 8; slot++) {
      TEST_ASSERT_EQUAL_UINT8((uint8_t)pickScene(day, slot, sceneMask(ALL_VISITORS), recent),
                              (uint8_t)pickScene(day, slot, sceneMask(ALL_VISITORS), recent));
      TEST_ASSERT_EQUAL_UINT8((uint8_t)pickIdea(day, slot, 0xFF, Idea::Bath),
                              (uint8_t)pickIdea(day, slot, 0xFF, Idea::Bath));
    }
  TodayRec a = fresh(), b = fresh();
  look(a, 300, 2, sceneMask(ALL_VISITORS), 0xFF);
  look(b, 300, 2, sceneMask(ALL_VISITORS), 0xFF);
  TEST_ASSERT_EQUAL_MEMORY(&a, &b, sizeof(a));
  // Different slots don't all share one scene (each animal its own).
  bool differ = false;
  const uint8_t none[3] = {0, 0, 0};
  for (uint16_t day = 1; day < 50 && !differ; day++)
    differ = pickScene(day, 0, sceneMask(ALL_VISITORS), none) != pickScene(day, 1, sceneMask(ALL_VISITORS), none);
  TEST_ASSERT_TRUE(differ);
}

void test_an_emptied_candidate_set_still_returns_a_scene(void) {
  const uint8_t none[3] = {0, 0, 0};
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Scene::Wet, (uint8_t)pickScene(10, 0, 0, none));        // nothing at all
  // Only wind (no visitor art, no drop): yesterday was wind, still wind (the last-scene rule dropped last).
  const uint8_t wind[3] = {(uint8_t)Scene::Wind, 0, 0};
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Scene::Wind, (uint8_t)pickScene(11, 0, sceneBit(Scene::Wind), wind));
  // The visitor gap is dropped before the last-scene rule: butterfly + wind, wind yesterday, butterfly
  // the day before: the butterfly comes back rather than a second wind day.
  const uint8_t r[3] = {(uint8_t)Scene::Wind, (uint8_t)Scene::Butterfly, 0};
  const uint16_t m = sceneBit(Scene::Butterfly) | sceneBit(Scene::Wind);
  for (uint16_t day = 1; day < 100; day++)
    TEST_ASSERT_EQUAL_UINT8((uint8_t)Scene::Butterfly, (uint8_t)pickScene(day, 3, m, r));
  // No visitor art at all (today's firmware): wet and wind alternate.
  TodayRec rec = fresh();
  uint8_t last = 0;
  for (uint16_t day = 100; day < 140; day++) {
    look(rec, day, 0, sceneMask(0), ICON_IDEAS);
    TEST_ASSERT_TRUE(rec.scene == (uint8_t)Scene::Wet || rec.scene == (uint8_t)Scene::Wind);
    TEST_ASSERT_NOT_EQUAL(last, rec.scene);
    last = rec.scene;
  }
  // Candidate bits outside the scenes are ignored.
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Scene::Wet, (uint8_t)pickScene(10, 0, 0xFE01, none));
}

void test_wet_looks_like_snow_only_in_the_snow_season_with_a_known_date(void) {
  TEST_ASSERT_TRUE(wetLooksLikeSnow(true, true));
  TEST_ASSERT_FALSE(wetLooksLikeSnow(true, false));    // no clock: the season is unknown
  TEST_ASSERT_FALSE(wetLooksLikeSnow(false, true));
  TEST_ASSERT_FALSE(wetLooksLikeSnow(false, false));
}

void test_weather_of_a_scene(void) {
  TEST_ASSERT_EQUAL((int)Weather::Snow, (int)weatherOf(Scene::Wet, true, true));    // 19 December: a snow day
  TEST_ASSERT_EQUAL((int)Weather::Rain, (int)weatherOf(Scene::Wet, true, false));   // no clock: never snow
  TEST_ASSERT_EQUAL((int)Weather::Rain, (int)weatherOf(Scene::Wet, false, true));
  TEST_ASSERT_EQUAL((int)Weather::Wind, (int)weatherOf(Scene::Wind, true, true));
  TEST_ASSERT_EQUAL((int)Weather::Wind, (int)weatherOf(Scene::Wind, false, false));
  for (int v = 0; v <= VISITOR_COUNT; v++)                                          // a visitor day (or none): no weather
    TEST_ASSERT_EQUAL((int)Weather::None, (int)weatherOf((Scene)v, true, true));
  TEST_ASSERT_EQUAL_STRING("snow", weatherName(Weather::Snow));
}

void test_a_biome_without_hedgehogs_never_gets_one(void) {
  const uint8_t noHedgehog = ALL_VISITORS & (uint8_t)~visitorBit(Scene::Hedgehog);
  TodayRec r = fresh();
  for (uint16_t day = 1; day <= 2000; day++) {
    look(r, day, 5, sceneMask(noHedgehog), ICON_IDEAS);
    TEST_ASSERT_NOT_EQUAL((uint8_t)Scene::Hedgehog, r.scene);
  }
  TEST_ASSERT_EQUAL_HEX16(0, sceneMask(noHedgehog) & sceneBit(Scene::Hedgehog));
}

void test_no_pond_idea_without_a_pond_and_never_the_previous_idea(void) {
  const uint8_t noPond = ideaMask(false, true, true);
  TEST_ASSERT_EQUAL_HEX8(0, noPond & ideaBit(Idea::Pond));
  TEST_ASSERT_EQUAL_HEX8(0x1F << 3 | 0x06, noPond);     // swing, treehouse + the five always-ideas
  TEST_ASSERT_EQUAL_HEX8(0xF8, ideaMask(false, false, false));
  TodayRec r = fresh();
  uint8_t prev = 0;
  bool swing = false;
  for (uint16_t day = 1; day <= 2000; day++) {
    look(r, day, 1, sceneMask(ALL_VISITORS), noPond);
    TEST_ASSERT_NOT_EQUAL((uint8_t)Idea::Pond, r.idea);
    TEST_ASSERT_NOT_EQUAL(prev, r.idea);
    TEST_ASSERT_NOT_EQUAL((uint8_t)Idea::None, r.idea);
    swing |= r.idea == (uint8_t)Idea::Swing;
    prev = r.idea;
  }
  TEST_ASSERT_TRUE(swing);
  // With a pond it can come.
  bool pond = false;
  for (uint16_t day = 1; day <= 200 && !pond; day++) pond = pickIdea(day, 1, ideaMask(true, false, false), Idea::Book) == Idea::Pond;
  TEST_ASSERT_TRUE(pond);
  // A mask of only the previous idea, or none: no idea that day (never the previous one).
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Idea::None, (uint8_t)pickIdea(7, 0, ideaBit(Idea::Book), Idea::Book));
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Idea::None, (uint8_t)pickIdea(7, 0, 0, Idea::None));
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Idea::Book, (uint8_t)pickIdea(7, 0, ideaBit(Idea::Book), Idea::Catch));
}

void test_idea_matches_only_its_own_care(void) {
  const CareEvent ev[8] = {CareEvent::VisitPond, CareEvent::VisitSwing, CareEvent::VisitTreehouse, CareEvent::BookCounted,
                           CareEvent::CatchGame, CareEvent::MemoryGame, CareEvent::BathFinished, CareEvent::Cuddle};
  for (uint8_t i = 0; i <= IDEA_MAX; i++)
    for (int e = 0; e < 8; e++) TEST_ASSERT_EQUAL(i == e + 1, ideaMatches((Idea)i, ev[e]));
}

void test_the_dream_is_the_idea_then_the_visitor_then_a_daydream(void) {
  // Through a record: the ladybug was met and the swing idea came true on day 50.
  TodayRec r = fresh();
  r.day = 50; r.scene = (uint8_t)Scene::Ladybug; r.idea = (uint8_t)Idea::Swing; r.flags = FLAG_MET | FLAG_DONE;
  TodayRec a = r;
  rollOver(a, 51);
  Dream d = dreamFor(a.prevHighlight, a.prevDay, 51);
  TEST_ASSERT_EQUAL(DreamKind::Idea, d.kind);
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Idea::Swing, d.what);
  // Only met: the visitor.
  TodayRec b = r; b.flags = FLAG_MET | FLAG_TOLD;
  rollOver(b, 51);
  d = dreamFor(b.prevHighlight, b.prevDay, 51);
  TEST_ASSERT_EQUAL(DreamKind::Visitor, d.kind);
  TEST_ASSERT_EQUAL_UINT8((uint8_t)Scene::Ladybug, d.what);
  // Weather day, idea not done: a daydream (no visitor to dream of).
  TodayRec c = r; c.scene = (uint8_t)Scene::Wet; c.flags = FLAG_MET;
  rollOver(c, 51);
  TEST_ASSERT_EQUAL(DreamKind::Daydream, dreamFor(c.prevHighlight, c.prevDay, 51).kind);
  // Nothing done: a daydream.
  TodayRec e = r; e.flags = 0;
  rollOver(e, 51);
  TEST_ASSERT_EQUAL(DreamKind::Daydream, dreamFor(e.prevHighlight, e.prevDay, 51).kind);
  // A gap (yesterday not seen): a daydream, even with the idea done the day before.
  TodayRec g = r;
  rollOver(g, 53);
  TEST_ASSERT_EQUAL_UINT16(50, g.prevDay);
  TEST_ASSERT_EQUAL(DreamKind::Daydream, dreamFor(g.prevHighlight, g.prevDay, 53).kind);
  // No day before (a fresh record): a daydream.
  TodayRec f = fresh();
  look(f, 51, 0, sceneMask(ALL_VISITORS), 0xFF);
  TEST_ASSERT_EQUAL(DreamKind::Daydream, dreamFor(f.prevHighlight, f.prevDay, 51).kind);
  // The highlight packs both: idea in the low nibble, visitor in the high one.
  TEST_ASSERT_EQUAL_HEX8(0x22, highlightOf(r));
}

void test_the_dream_is_owed_once_a_day(void) {
  TodayRec r = fresh();
  TEST_ASSERT_FALSE(dreamOwed(r, 60));                 // a day not seen yet: nothing owed
  look(r, 60, 0, sceneMask(ALL_VISITORS), 0xFF);
  TEST_ASSERT_TRUE(dreamOwed(r, 60));                  // the fixed, open day
  TEST_ASSERT_FALSE(dreamOwed(r, 61));                 // the next day before its look: not yet
  r.flags |= FLAG_DONE;
  TEST_ASSERT_TRUE(dreamOwed(r, 60));                  // the day's own flags don't tell it
  r.flags |= FLAG_TOLD;
  const TodayRec told = r;                             // (a restart reads this back)
  TEST_ASSERT_FALSE(dreamOwed(told, 60));              // told: only once that day
  look(r, 61, 0, sceneMask(ALL_VISITORS), 0xFF);
  TEST_ASSERT_TRUE(dreamOwed(r, 61));                  // the next day owes its own
  TEST_ASSERT_EQUAL(DreamKind::Idea, dreamFor(r.prevHighlight, r.prevDay, 61).kind);
}

void test_roll_over_clears_the_day_and_never_steps_back(void) {
  TodayRec r = fresh();
  TEST_ASSERT_TRUE(look(r, 40, 0, sceneMask(ALL_VISITORS), 0xFF));
  TEST_ASSERT_EQUAL_UINT16(40, r.day);
  TEST_ASSERT_EQUAL_UINT8(0, r.recent[0]);             // a fresh record has no history
  r.flags = FLAG_MET | FLAG_DONE | FLAG_TOLD;
  const TodayRec day40 = r;
  // A clock that comes back a little behind (a lazily saved day after a power cut): the open day stays.
  TEST_ASSERT_FALSE(look(r, 39, 0, sceneMask(ALL_VISITORS), 0xFF));
  TEST_ASSERT_EQUAL_MEMORY(&day40, &r, sizeof(r));
  // The next day: flags cleared, the old scene pushed, a new scene and idea fixed.
  TEST_ASSERT_TRUE(look(r, 41, 0, sceneMask(ALL_VISITORS), 0xFF));
  TEST_ASSERT_EQUAL_UINT8(0, r.flags);
  TEST_ASSERT_EQUAL_UINT8(day40.scene, r.recent[0]);
  TEST_ASSERT_EQUAL_UINT16(40, r.prevDay);
  TEST_ASSERT_NOT_EQUAL(0, r.scene);
  TEST_ASSERT_NOT_EQUAL(day40.scene, r.scene);
  TEST_ASSERT_NOT_EQUAL(day40.idea, r.idea);
  // A day rolled over but never fixed (rollOver alone) doesn't enter the history.
  TodayRec u = r;
  TEST_ASSERT_TRUE(rollOver(u, 42));
  TEST_ASSERT_EQUAL_UINT8(0, u.scene);
  TEST_ASSERT_TRUE(rollOver(u, 43));
  TEST_ASSERT_EQUAL_UINT8(r.scene, u.recent[0]);
  TEST_ASSERT_EQUAL_UINT8(day40.scene, u.recent[1]);
  TEST_ASSERT_EQUAL_UINT8(0, u.recent[2]);
}

void test_sanitize_clears_damaged_values(void) {
  TodayRec r = fresh();
  r.scene = 9; r.idea = 200; r.recent[1] = 77; r.flags = 0xFF; r.prevHighlight = 0x7F; r.pad = 3;
  sanitize(r);
  TEST_ASSERT_EQUAL_UINT8(0, r.scene);
  TEST_ASSERT_EQUAL_UINT8(0, r.idea);
  TEST_ASSERT_EQUAL_UINT8(0, r.recent[1]);
  TEST_ASSERT_EQUAL_HEX8(FLAG_MET | FLAG_DONE | FLAG_TOLD, r.flags);
  TEST_ASSERT_EQUAL_HEX8(0, r.prevHighlight);
  TEST_ASSERT_EQUAL_UINT8(0, r.pad);
  TodayRec ok = fresh();
  ok.day = 5; ok.scene = 3; ok.idea = 8; ok.recent[0] = 7; ok.flags = 5; ok.prevHighlight = 0x64;
  const TodayRec before = ok;
  sanitize(ok);
  TEST_ASSERT_EQUAL_MEMORY(&before, &ok, sizeof(ok));
}

// While a forecast covers now (real-weather D8): visitors only, away for two days, and still not one fixed round.
void test_visitors_only_with_a_forecast(void) {
  const uint8_t four = visitorBit(Scene::Butterfly) | visitorBit(Scene::Ladybug) | visitorBit(Scene::Snail) | visitorBit(Scene::Bird);
  for (uint8_t slot = 0; slot < 8; slot++) {
    TodayRec r = {};
    uint8_t last[2] = {0, 0}, after[SCENE_MAX + 1] = {0};
    for (uint16_t day = 1; day <= 60; day++) {
      TEST_ASSERT_TRUE(look(r, day, slot, sceneMask(four, false), 0xFF, 2));
      TEST_ASSERT_TRUE(isVisitor((Scene)r.scene));
      TEST_ASSERT_NOT_EQUAL(last[0], r.scene);
      TEST_ASSERT_NOT_EQUAL(last[1], r.scene);
      after[last[0]] |= visitorBit((Scene)r.scene);        // who came the day after whom
      last[1] = last[0]; last[0] = r.scene;
    }
    int free = 0;
    for (int s = 1; s <= SCENE_MAX; s++) free += (after[s] & (after[s] - 1)) != 0;
    TEST_ASSERT_TRUE_MESSAGE(free > 0, "the visitors come in one fixed order");
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_1000_seen_days_for_8_slots_all_visitors);
  RUN_TEST(test_1000_seen_days_for_8_slots_four_visitors);
  RUN_TEST(test_visitors_only_with_a_forecast);
  RUN_TEST(test_the_same_inputs_give_the_same_scene_and_idea);
  RUN_TEST(test_an_emptied_candidate_set_still_returns_a_scene);
  RUN_TEST(test_wet_looks_like_snow_only_in_the_snow_season_with_a_known_date);
  RUN_TEST(test_weather_of_a_scene);
  RUN_TEST(test_a_biome_without_hedgehogs_never_gets_one);
  RUN_TEST(test_no_pond_idea_without_a_pond_and_never_the_previous_idea);
  RUN_TEST(test_idea_matches_only_its_own_care);
  RUN_TEST(test_the_dream_is_the_idea_then_the_visitor_then_a_daydream);
  RUN_TEST(test_the_dream_is_owed_once_a_day);
  RUN_TEST(test_roll_over_clears_the_day_and_never_steps_back);
  RUN_TEST(test_sanitize_clears_damaged_values);
  return UNITY_END();
}
