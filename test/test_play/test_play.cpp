#include <unity.h>
#include <string.h>
#include <stdlib.h>
#include "core/play.h"
#include "play/tricks.h"
#include "play/tuning.h"

using namespace play;

void setUp(void) {}
void tearDown(void) {}

void test_trick_tables(void) {
  const Trick all[7] = {Trick::Flip, Trick::Dance, Trick::Wink, Trick::Bow, Trick::Peekaboo, Trick::Wiggle, Trick::Jump};
  const int wholePetBudget[7] = {2, 2, 0, 0, 0, 0, 2};   // whole-pet steps redraw the pet's whole box: keep them few
  static_assert(sizeof(all) / sizeof(all[0]) == TRICK_COUNT, "every trick is in the table test");
  int minDy[7] = {};
  uint16_t seen[7] = {};   // every pose flag a trick uses
  bool starAndO = false;   // peekaboo pops up with star eyes AND the "O" mouth in one pose
  for (Trick t : all) {
    TrickPose p, prev;
    TEST_ASSERT_TRUE(trickPose(t, 0, prev));
    int wholeSteps = 0, poses = 1, upside = 0;
    bool moved = false;
    for (uint32_t ms = 0; ms < trickDurationMs(t); ms += 10) {
      TEST_ASSERT_TRUE(trickPose(t, ms, p));
      TEST_ASSERT_TRUE(p.headDx >= -6 && p.headDx <= 6 && p.headDy >= -6 && p.headDy <= 6);
      moved |= p.dx || p.dy || p.headDx || p.headDy;
      if (p.dy < minDy[(int)t]) minDy[(int)t] = p.dy;
      seen[(int)t] |= p.flags;
      if (t == Trick::Peekaboo && (p.flags & (POSE_STAR | POSE_O)) == (POSE_STAR | POSE_O)) starAndO = true;
      if (p.key != prev.key) {
        poses++;
        if (p.dx != prev.dx || p.dy != prev.dy) wholeSteps++;
        if (p.flags & POSE_UPSIDE) upside++;
      }
      prev = p;
    }
    TEST_ASSERT_TRUE(moved);
    TEST_ASSERT_TRUE(poses >= 5);                                  // held poses, not a tween per frame
    TEST_ASSERT_TRUE(wholeSteps <= wholePetBudget[(int)t]);
    TEST_ASSERT_TRUE(upside <= (t == Trick::Flip && FLIP_UPSIDE_DOWN ? 1 : 0));   // the one transformed pose
    TEST_ASSERT_EQUAL(0, prev.dx + prev.dy);                       // lands where it started
    TEST_ASSERT_FALSE(trickPose(t, trickDurationMs(t), p));       // over: identity
    TEST_ASSERT_EQUAL(0, p.dx + p.dy + p.headDx + p.headDy + p.look + p.flags);
  }
  // Each new trick shows its own face cue; the big jump leaps higher than the dance's jump.
  TEST_ASSERT_TRUE(seen[(int)Trick::Wink] & POSE_WINK);
  TEST_ASSERT_TRUE(starAndO);
  TEST_ASSERT_TRUE(seen[(int)Trick::Wiggle] & POSE_TONGUE);
  TEST_ASSERT_TRUE(minDy[(int)Trick::Jump] < minDy[(int)Trick::Dance]);
}

// Grove visits (grove-and-rooms D11): about 3 s, two whole-pixel hops each way (few whole-pet steps), one
// arrival cue, the head within the trick range, never past the reach, and back exactly on the spot.
void test_visit_tables(void) {
  const int reaches[] = {-48, -13, -1, 0, 1, 37, 48};
  for (int v = 0; v < VISIT_COUNT; v++) {
    const Visit vi = (Visit)v;
    TEST_ASSERT_TRUE(visitDurationMs(vi) >= 2500 && visitDurationMs(vi) <= 3500);
    TEST_ASSERT_TRUE(strlen(visitName(vi)) > 0);
    for (int reach : reaches) {
      TrickPose p, prev;
      TEST_ASSERT_TRUE(visitPose(vi, reach, 0, prev));
      int wholeSteps = 0, poses = 1, arrivals = 0, farthest = 0;
      for (uint32_t ms = 0; ms < visitDurationMs(vi); ms += 10) {
        TEST_ASSERT_TRUE(visitPose(vi, reach, ms, p));
        TEST_ASSERT_TRUE(p.headDx >= -6 && p.headDx <= 6 && p.headDy >= -6 && p.headDy <= 6);
        TEST_ASSERT_TRUE(p.dy <= 0 && p.dy >= -8);                     // hops only go up, no higher than the dance's jump
        TEST_ASSERT_TRUE(reach >= 0 ? (p.dx >= 0 && p.dx <= reach) : (p.dx <= 0 && p.dx >= reach));
        TEST_ASSERT_FALSE(p.flags & POSE_UPSIDE);
        if (abs(p.dx) > farthest) farthest = abs(p.dx);
        if (p.key != prev.key || ms == 0) {
          if (ms) { poses++; if (p.dx != prev.dx || p.dy != prev.dy) wholeSteps++; }
          if (p.flags & POSE_ARRIVE) { arrivals++; TEST_ASSERT_EQUAL(reach, p.dx); TEST_ASSERT_EQUAL(0, p.dy); }
        }
        prev = p;
      }
      TEST_ASSERT_EQUAL(abs(reach), farthest);                         // it gets there
      TEST_ASSERT_EQUAL(1, arrivals);
      TEST_ASSERT_TRUE(poses >= 12);                                    // held poses, not a tween per frame
      TEST_ASSERT_TRUE(wholeSteps <= (vi == Visit::Bird ? 14 : 8));     // 2 hops (air, land) each way; the bird adds 3 more (6 steps)
      TEST_ASSERT_EQUAL(0, prev.dx);                                    // home again, exactly on its spot
      TEST_ASSERT_EQUAL(0, prev.dy);
      TEST_ASSERT_FALSE(visitPose(vi, reach, visitDurationMs(vi), p));  // over: identity
      TEST_ASSERT_EQUAL(0, p.dx + p.dy + p.headDx + p.headDy + p.look + p.flags);
    }
  }
  TrickPose none;
  TEST_ASSERT_FALSE(visitPose(Visit::Count, 10, 0, none));
}

// The day's visitor (visitors-stay-and-play D2): six more tables on the shared go / back hops. Each runs in
// time order (one key at a time, none skipped), has its arrive key at 750 ms, plays inside 750..2250 ms with
// head and face keys only (the pet stays on its spot: the bird alone hops, three small in-place hops), and
// ends at VISIT_MS with identity. Then each kind's own beats, as the visitor's half (core/critter::meet) has them.
void test_visitor_visit_tables(void) {
  using play_tune::VISIT_MS;
  const uint32_t AR_MS = 750, BACK_MS = 2250;                       // the arrive key; where the back hops start
  const Visit kinds[] = {Visit::Butterfly, Visit::Ladybug, Visit::Snail, Visit::Bird, Visit::Hedgehog, Visit::Frog};
  const char* names[] = {"butterfly", "ladybug", "snail", "bird", "hedgehog", "frog"};
  static_assert(sizeof(kinds) / sizeof(kinds[0]) == 6 && (int)Visit::Frog + 1 == VISIT_COUNT, "all six new kinds, last in the enum");
  const int reaches[] = {-48, -13, 0, 37, 48};
  for (int i = 0; i < 6; i++) {
    const Visit v = kinds[i];
    TEST_ASSERT_EQUAL_STRING(names[i], visitName(v));
    TEST_ASSERT_EQUAL((int)Visit::Butterfly + i, (int)v);          // today::Visitor's order, Butterfly..Frog
    TEST_ASSERT_EQUAL_UINT32(VISIT_MS, visitDurationMs(v));
    for (int reach : reaches) {
      const int dir = reach < 0 ? -1 : 1;
      TrickPose p, prev, swing;
      TEST_ASSERT_TRUE(visitPose(v, reach, 0, prev));
      int arrivalMs = -1, hopRuns = 0, grinsAtEnd = 0, maxHdy = -99, minHdy = 99;
      bool inAir = false;
      for (uint32_t ms = 0; ms < VISIT_MS; ms++) {                  // every millisecond: no key is hidden between samples
        TEST_ASSERT_TRUE(visitPose(v, reach, ms, p));
        TEST_ASSERT_TRUE(p.key == prev.key || p.key == prev.key + 1);   // time order: one key at a time, none skipped
        if ((p.flags & POSE_ARRIVE) && arrivalMs < 0) arrivalMs = (int)ms;
        TEST_ASSERT_FALSE(p.flags & (POSE_UPSIDE | POSE_SPARK));
        if (ms < AR_MS || ms >= BACK_MS) {                          // the shared go and back hops: the swing's, key for key
          TEST_ASSERT_TRUE(visitPose(Visit::Swing, reach, ms, swing));
          TEST_ASSERT_EQUAL(swing.dx, p.dx); TEST_ASSERT_EQUAL(swing.dy, p.dy);
          TEST_ASSERT_EQUAL(swing.headDx, p.headDx); TEST_ASSERT_EQUAL(swing.headDy, p.headDy);
          TEST_ASSERT_EQUAL(swing.look, p.look); TEST_ASSERT_EQUAL(swing.flags & ~POSE_ARRIVE, p.flags);
        } else {                                                    // the play window: the pet is at the visitor
          TEST_ASSERT_EQUAL(reach, p.dx);
          if (v == Visit::Bird) TEST_ASSERT_TRUE(p.dy == 0 || (p.dy <= -6 && p.dy >= -7));   // small hops, under the go hops' 8
          else TEST_ASSERT_EQUAL(0, p.dy);                          // head and face keys only
          if (p.headDy > maxHdy) maxHdy = p.headDy;
          if (p.headDy < minHdy) minHdy = p.headDy;
          if (v == Visit::Bird) {
            if (p.dy < 0 && !inAir) hopRuns++;
            inAir = p.dy < 0;
          }
          if (ms == BACK_MS - 1 && (p.flags & POSE_GRIN)) grinsAtEnd++;
        }
        prev = p;
      }
      TEST_ASSERT_EQUAL((int)AR_MS, arrivalMs);                     // the arrive key is at 750 ms, and only there
      TEST_ASSERT_TRUE(visitPose(v, reach, AR_MS - 1, prev) && visitPose(v, reach, AR_MS, p));
      TEST_ASSERT_TRUE((p.flags & POSE_ARRIVE) && !(prev.flags & POSE_ARRIVE) && p.key == prev.key + 1);
      TEST_ASSERT_TRUE(visitPose(v, reach, BACK_MS, p));            // the back hops start on a key of their own
      TEST_ASSERT_EQUAL(-dir, p.look);
      TEST_ASSERT_FALSE(visitPose(v, reach, VISIT_MS, p));          // ends at VISIT_MS with identity
      TEST_ASSERT_EQUAL(0, p.dx + p.dy + p.headDx + p.headDy + p.look + p.flags);
      TEST_ASSERT_FALSE(visitPose(v, reach, VISIT_MS + 5000, p));
      // each kind's own beats
      switch (v) {
        case Visit::Butterfly: {                                    // the head tilts up, turns, then a grin with ear flicks
          TEST_ASSERT_TRUE(minHdy <= -3);
          TrickPose a, b;
          TEST_ASSERT_TRUE(visitPose(v, reach, AR_MS, a) && a.headDy < 0 && !(a.flags & POSE_GRIN));
          TEST_ASSERT_TRUE(visitPose(v, reach, 1000, b) && b.headDx > 0 && b.headDy < 0);   // turned toward it (the air lane is on the right)
          int ears = 0; bool wasEars = false, grinFirst = false;
          for (uint32_t ms = 1500; ms < BACK_MS; ms++) {
            visitPose(v, reach, ms, p);
            TEST_ASSERT_TRUE(p.flags & POSE_GRIN);
            if (ms == 1500) grinFirst = true;
            const bool e = p.flags & POSE_EARS;
            if (e && !wasEars) ears++;
            wasEars = e;
          }
          TEST_ASSERT_TRUE(grinFirst && ears >= 2);
          break;
        }
        case Visit::Ladybug: {                                      // a giggle: quick rocks, a grin, the eyes shut, ear and tail flicks
          int rocks = 0, shut = 0, ears = 0, tails = 0, lastSign = 0;
          for (uint32_t ms = AR_MS; ms < BACK_MS; ms += 10) {
            visitPose(v, reach, ms, p);
            const int sg = p.headDx < 0 ? -1 : p.headDx > 0 ? 1 : 0;
            if (sg && sg != lastSign) { rocks++; lastSign = sg; }
            if (p.flags & POSE_SHUT) { shut++; TEST_ASSERT_TRUE(p.flags & POSE_GRIN); }
            ears += (p.flags & POSE_EARS) ? 1 : 0;
            tails += (p.flags & POSE_TAIL) ? 1 : 0;
          }
          TEST_ASSERT_TRUE(rocks >= 6 && shut > 0 && ears > 0 && tails > 0);
          TEST_ASSERT_FALSE(visitPose(v, reach, BACK_MS - 1, p) && (p.flags & POSE_SHUT));   // eyes open again before the hops back
          break;
        }
        case Visit::Snail: {                                        // slow head bobs (300 ms a pose), then a grin
          int bobs = 0, prevHdy = 0; bool grin = false;
          for (uint32_t ms = AR_MS; ms < BACK_MS; ms++) {
            visitPose(v, reach, ms, p);
            if (p.headDy != prevHdy) { if (p.headDy > prevHdy && p.headDy >= 3) bobs++; prevHdy = p.headDy; }
            grin |= (p.flags & POSE_GRIN) != 0;
            TEST_ASSERT_TRUE(p.headDx == 0);
          }
          TEST_ASSERT_TRUE(bobs >= 2 && grin);
          TEST_ASSERT_FALSE(visitPose(v, reach, 1000, p) && (p.flags & POSE_GRIN));          // no grin during the race
          break;
        }
        case Visit::Bird: {                                         // three hops: ground at 750 / 1250 / 1750, top at 1000 / 1500 / 2000
          TEST_ASSERT_EQUAL(3, hopRuns);
          const uint32_t ground[] = {750, 1250, 1750}, top[] = {1000, 1500, 2000};
          for (int h = 0; h < 3; h++) {
            visitPose(v, reach, ground[h], p); TEST_ASSERT_EQUAL(0, p.dy);
            visitPose(v, reach, top[h], p); TEST_ASSERT_TRUE(p.dy <= -6 && p.dy >= -7);
          }
          visitPose(v, reach, BACK_MS - 1, p); TEST_ASSERT_TRUE(p.dy < 0);   // still up when the back crouch lands it at 2250
          visitPose(v, reach, BACK_MS, p); TEST_ASSERT_EQUAL(0, p.dy);
          break;
        }
        case Visit::Hedgehog: {                                     // leans down ("O"), pops out at ~1500: ears up, then the grin
          TEST_ASSERT_TRUE(visitPose(v, reach, AR_MS, p) && p.headDy > 0 && (p.flags & POSE_O));
          TEST_ASSERT_TRUE(visitPose(v, reach, 1400, p) && p.headDy > 0 && (p.flags & POSE_O) && !(p.flags & POSE_EARS));
          TEST_ASSERT_TRUE(visitPose(v, reach, 1500, p) && p.headDy < 0 && (p.flags & POSE_EARS));
          bool grin = false;
          for (uint32_t ms = 1500; ms < BACK_MS; ms++) { visitPose(v, reach, ms, p); grin |= (p.flags & POSE_GRIN) != 0; }
          TEST_ASSERT_TRUE(grin);
          TEST_ASSERT_TRUE(visitPose(v, reach, BACK_MS - 1, p) && (p.flags & POSE_GRIN) && !(p.flags & POSE_O));
          break;
        }
        case Visit::Frog: {                                         // a crouch under each leap, deepest at ~1125 and ~1875, then a grin
          TrickPose a, b, c;
          TEST_ASSERT_TRUE(visitPose(v, reach, 1125, a) && visitPose(v, reach, 1875, b));
          TEST_ASSERT_EQUAL(maxHdy, a.headDy); TEST_ASSERT_EQUAL(maxHdy, b.headDy);
          TEST_ASSERT_TRUE(maxHdy >= 5 && maxHdy <= 6);
          TEST_ASSERT_TRUE(visitPose(v, reach, 1500, c) && c.headDy == 0);                    // up between the two leaps
          TEST_ASSERT_TRUE(visitPose(v, reach, AR_MS, c) && c.headDy == 0);
          TEST_ASSERT_TRUE(visitPose(v, reach, 1000, c) && c.headDy > 0 && c.headDy < maxHdy); // going down
          TEST_ASSERT_TRUE(visitPose(v, reach, 1400, c) && c.headDy > 0 && c.headDy < maxHdy); // coming up
          TEST_ASSERT_TRUE(visitPose(v, reach, 1750, c) && c.headDy > 0 && c.headDy < maxHdy);
          TEST_ASSERT_TRUE(visitPose(v, reach, 2100, c) && c.headDy < maxHdy && (c.flags & POSE_GRIN));
          TEST_ASSERT_EQUAL(1, grinsAtEnd);
          break;
        }
        default: TEST_FAIL_MESSAGE("a kind without its beats");
      }
    }
  }
}

void test_visit_reach(void) {
  using play_tune::VISIT_REACH_MAX;
  using play_tune::VISIT_EDGE_PX;
  TEST_ASSERT_EQUAL(VISIT_REACH_MAX, visitReach(85, 150, 300, 320, VISIT_REACH_MAX));     // the pond: capped
  TEST_ASSERT_EQUAL(-VISIT_REACH_MAX, visitReach(85, 150, 10, 320, VISIT_REACH_MAX));     // far left: capped
  TEST_ASSERT_EQUAL(20, visitReach(85, 150, 200, 320, VISIT_REACH_MAX));                  // half the way (centre 160)
  TEST_ASSERT_EQUAL(-20, visitReach(85, 150, 120, 320, VISIT_REACH_MAX));
  TEST_ASSERT_EQUAL(0, visitReach(85, 150, 160, 320, VISIT_REACH_MAX));
  // a wide pet near the edge stays on screen
  TEST_ASSERT_EQUAL(320 - VISIT_EDGE_PX - 290, visitReach(60, 230, 319, 320, VISIT_REACH_MAX));
  TEST_ASSERT_EQUAL(VISIT_EDGE_PX - 30, visitReach(30, 230, 0, 320, VISIT_REACH_MAX));
  TEST_ASSERT_EQUAL(0, visitReach(0, 320, 300, 320, VISIT_REACH_MAX));                    // wider than the screen: stays put
  TEST_ASSERT_EQUAL(play_tune::VISIT_REACH_SWING, visitReach(85, 150, 260, 320, play_tune::VISIT_REACH_SWING));   // a smaller cap
  TEST_ASSERT_EQUAL(-10, visitReach(85, 150, 140, 320, play_tune::VISIT_REACH_SWING));                            // under the cap
  for (int ax = 0; ax < 320; ax += 7) {                                   // never off screen, never past the anchor side
    const int r = visitReach(85, 150, ax, 320, VISIT_REACH_MAX);
    TEST_ASSERT_TRUE(85 + r >= VISIT_EDGE_PX && 85 + 150 + r <= 320 - VISIT_EDGE_PX);
    TEST_ASSERT_TRUE(abs(r) <= VISIT_REACH_MAX);
    TEST_ASSERT_TRUE((ax >= 160) ? r >= 0 : r <= 0);
  }
}

void test_pick_trick(void) {
  Trick t;
  TEST_ASSERT_FALSE(pickTrick(0, 1234, t));
  TEST_ASSERT_TRUE(pickTrick(TRICK_FLIP, 99999, t));
  TEST_ASSERT_TRUE(t == Trick::Flip);
  bool flip = false, dance = false;
  for (uint32_t r = 0; r < 4096; r += 256) { pickTrick(TRICK_FLIP | TRICK_DANCE, r, t); (t == Trick::Flip ? flip : dance) = true; }
  TEST_ASSERT_TRUE(flip && dance);
  // all seven bits: every trick comes up across r, and nothing else
  bool seen[TRICK_COUNT] = {};
  for (uint32_t r = 0; r < 4096; r += 256) {
    TEST_ASSERT_TRUE(pickTrick(ALL_TRICKS, r, t));
    seen[(int)t] = true;
  }
  for (int i = 0; i < TRICK_COUNT; i++) TEST_ASSERT_TRUE(seen[i]);
  TEST_ASSERT_EQUAL(127, ALL_TRICKS);
}

void test_resting_finger_gives_no_beat(void) {
  TravelMeter m; m.begin(100, 100, 0);
  for (int i = 1; i <= 500; i++) m.sample(100 + (i & 1), 100 + ((i >> 1) & 1), i * 10);   // 1 px jitter, 5 s
  TEST_ASSERT_EQUAL(0, m.beats());
  TEST_ASSERT_EQUAL(0, m.travel());
}

void test_glitch_is_capped(void) {
  TravelMeter m; m.begin(0, 100, 0);
  m.sample(150, 100, 10);
  TEST_ASSERT_EQUAL(24, m.travel());
}

void test_rub_beats_are_paced(void) {
  TravelMeter m; m.begin(0, 100, 0);
  int beats = 0;
  for (int i = 1; i <= 40; i++) beats += m.sample((i & 1) ? 20 : 0, 100, i * 10) ? 1 : 0;   // 20 px per 10 ms, 400 ms
  TEST_ASSERT_TRUE(beats >= 1 && beats <= 2);          // 800 px of travel, but 300 ms pacing
}

void test_tap_classified(void) {
  TravelMeter m; m.begin(50, 50, 1000);
  m.sample(52, 51, 1100);
  TEST_ASSERT_TRUE(m.end(1300));
  TEST_ASSERT_FALSE(m.end(1500));                       // too long
  TravelMeter r; r.begin(50, 50, 1000);
  r.sample(70, 50, 1050);
  TEST_ASSERT_FALSE(r.end(1100));                       // moved
}

void test_bridge_and_progress(void) {
  TEST_ASSERT_TRUE(bridges(1000, 50, 50, 1100, 60, 50));
  TEST_ASSERT_FALSE(bridges(1000, 50, 50, 1200, 55, 50));
  TEST_ASSERT_FALSE(bridges(1000, 50, 50, 1100, 100, 50));
  TravelMeter m; m.begin(0, 0, 0);
  for (int i = 1; i <= 10; i++) m.sample(i * 20, 0, i * 10);   // 200 px
  TEST_ASSERT_EQUAL(40, m.progress(500));
}

void test_tricks_by_points(void) {
  TEST_ASSERT_EQUAL(0, tricksForPoints(2));
  TEST_ASSERT_EQUAL(TRICK_FLIP, tricksForPoints(3));
  TEST_ASSERT_EQUAL(TRICK_FLIP | TRICK_DANCE, tricksForPoints(7));
  TEST_ASSERT_EQUAL(TRICK_FLIP, newTricks(2, 3));
  TEST_ASSERT_EQUAL(0, newTricks(3, 4));
  TEST_ASSERT_EQUAL(TRICK_DANCE, newTricks(6, 7));
}

void test_tricks_by_books(void) {
  TEST_ASSERT_EQUAL(0, tricksForBooks(1));
  TEST_ASSERT_EQUAL(TRICK_WINK, tricksForBooks(2));
  TEST_ASSERT_EQUAL(TRICK_WINK | TRICK_BOW | TRICK_PEEKABOO | TRICK_WIGGLE | TRICK_JUMP, tricksForBooks(14));
  TEST_ASSERT_EQUAL(0, tricksForBooks(14) & (TRICK_FLIP | TRICK_DANCE));   // books never teach the points' tricks
  TEST_ASSERT_EQUAL(TRICK_WINK, newBookTricks(1, 2));
  TEST_ASSERT_EQUAL(0, newBookTricks(2, 3));
  TEST_ASSERT_EQUAL(TRICK_PEEKABOO, newBookTricks(6, 7));
  TEST_ASSERT_EQUAL(TRICK_JUMP, newBookTricks(13, 14));
  TEST_ASSERT_EQUAL(0, newBookTricks(14, 15));
}

void test_book_counts(void) {
  const uint32_t GAP = play_tune::BOOK_GAP_MS;
  TEST_ASSERT_TRUE(bookCounts(true, true, 0, false));            // the first book after boot counts at once
  TEST_ASSERT_FALSE(bookCounts(true, true, 3 * 60000, true));    // 3 min after the last: read, not counted
  TEST_ASSERT_FALSE(bookCounts(true, true, GAP - 1, true));
  TEST_ASSERT_TRUE(bookCounts(true, true, GAP, true));
  TEST_ASSERT_FALSE(bookCounts(false, true, GAP, true));         // asleep / already reading at the tap
  TEST_ASSERT_FALSE(bookCounts(true, false, GAP, true));         // swapped / away / picker at the end
  TEST_ASSERT_FALSE(bookCounts(false, true, 0, false));
  // main passes now - last (unsigned): the gap survives millis() wrapping
  const uint32_t last = 0xFFFFFFFFu - 60000, now = last + GAP;   // wraps past 0
  TEST_ASSERT_TRUE(bookCounts(true, true, now - last, true));
  TEST_ASSERT_FALSE(bookCounts(true, true, (last + 120000) - last, true));
}

void test_best_and_catch_zone(void) {
  uint8_t best = 0;
  TEST_ASSERT_FALSE(updateBest(best, 0));
  TEST_ASSERT_TRUE(updateBest(best, 5));
  TEST_ASSERT_FALSE(updateBest(best, 4));
  TEST_ASSERT_EQUAL(5, best);
  TEST_ASSERT_TRUE(updateBest(best, 6));
  TEST_ASSERT_TRUE(catchHit(20, 0, 256));
  TEST_ASSERT_FALSE(catchHit(23, 0, 256));
  TEST_ASSERT_FALSE(catchHit(0, 30, 256));
  TEST_ASSERT_TRUE(catchHit(30, 0, 384));               // scaled 1.5x
}

void test_catch_scoring_and_steering(void) {
  TEST_ASSERT_EQUAL(1, catchScore(false));
  TEST_ASSERT_EQUAL(2, catchScore(true));
  for (uint32_t r = 0; r < 5000; r += 7) {
    TEST_ASSERT_TRUE(catchSpawnDelay(r) >= 550 && catchSpawnDelay(r) <= 850);
    TEST_ASSERT_TRUE(catchFallSpeed(r) >= 60 && catchFallSpeed(r) <= 110);
  }
  TEST_ASSERT_EQUAL(112, steerStep(100, 300, 30, 400));   // 12 px in 30 ms
  TEST_ASSERT_EQUAL(103, steerStep(100, 103, 30, 400));   // never overshoots
  TEST_ASSERT_EQUAL(88, steerStep(100, 0, 30, 400));
  TEST_ASSERT_EQUAL(140, steerStep(100, 300, 5000, 400)); // dt capped at 100 ms
}

void test_shuffle_is_a_permutation(void) {
  uint8_t a[12] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5};
  shuffle(a, 12, 12345);
  int cnt[6] = {};
  for (int i = 0; i < 12; i++) cnt[a[i]]++;
  for (int i = 0; i < 6; i++) TEST_ASSERT_EQUAL(2, cnt[i]);
  uint8_t b[12] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5};
  shuffle(b, 12, 999);
  TEST_ASSERT_TRUE(memcmp(a, b, 12) != 0);                // different seeds, different boards
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_resting_finger_gives_no_beat);
  RUN_TEST(test_glitch_is_capped);
  RUN_TEST(test_rub_beats_are_paced);
  RUN_TEST(test_tap_classified);
  RUN_TEST(test_bridge_and_progress);
  RUN_TEST(test_tricks_by_points);
  RUN_TEST(test_tricks_by_books);
  RUN_TEST(test_book_counts);
  RUN_TEST(test_trick_tables);
  RUN_TEST(test_pick_trick);
  RUN_TEST(test_visit_tables);
  RUN_TEST(test_visitor_visit_tables);
  RUN_TEST(test_visit_reach);
  RUN_TEST(test_best_and_catch_zone);
  RUN_TEST(test_catch_scoring_and_steering);
  RUN_TEST(test_shuffle_is_a_permutation);
  return UNITY_END();
}
