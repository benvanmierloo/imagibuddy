#include <unity.h>
#include <string.h>
#include "core/life.h"

using namespace life;

void setUp(void) {}
void tearDown(void) {}

static const int64_t DEC30_NOON = 1798632000;   // 2026-12-30 12:00 UTC

void test_stage_from_day(void) {
  TEST_ASSERT_EQUAL((int)Stage::Baby,  (int)stageForDay(1));
  TEST_ASSERT_EQUAL((int)Stage::Baby,  (int)stageForDay(2));
  TEST_ASSERT_EQUAL((int)Stage::Kid,   (int)stageForDay(3));
  TEST_ASSERT_EQUAL((int)Stage::Teen,  (int)stageForDay(5));
  TEST_ASSERT_EQUAL((int)Stage::Grown, (int)stageForDay(7));
  TEST_ASSERT_EQUAL((int)Stage::Grown, (int)stageForDay(30));
}

void test_day_counting_across_year(void) {
  TEST_ASSERT_EQUAL_UINT32(1, dayNumber(20261230, 20261230));
  TEST_ASSERT_EQUAL_UINT32(3, dayNumber(20261230, 20270101));   // 30 Dec -> 1 Jan
  TEST_ASSERT_EQUAL_UINT32(3, dayNumber(20240228, 20240301));   // leap year: 28 Feb -> 1 Mar
  TEST_ASSERT_EQUAL_UINT32(1, dayNumber(20261230, 20261229));   // clock behind the hatch date
  TEST_ASSERT_EQUAL_UINT32(20261230, ymdFromEpoch(DEC30_NOON, 0));
  TEST_ASSERT_EQUAL_UINT32(20261231, ymdFromEpoch(DEC30_NOON + 12 * 3600, 60));   // local UTC+1 past midnight
}

void test_stage_is_monotonic_and_clock_adopts(void) {
  LifeRec r; hatch(r, DEC30_NOON);
  strcpy(r.name, "Bao");
  TEST_ASSERT_FALSE(refresh(r, DEC30_NOON, 0));                              // day 1, still baby
  TEST_ASSERT_TRUE(refresh(r, DEC30_NOON + 2 * 86400, 0));                   // day 3 -> kid
  TEST_ASSERT_EQUAL((int)Stage::Kid, (int)r.stage);
  TEST_ASSERT_TRUE(partyPending(r));                                          // celebrated stays baby
  TEST_ASSERT_FALSE(refresh(r, DEC30_NOON - 5 * 86400, 0));                  // clock far behind: never lowers
  TEST_ASSERT_EQUAL((int)Stage::Kid, (int)r.stage);
  TEST_ASSERT_FALSE(refresh(r, 0, 0));                                        // clock lost: unchanged
  TEST_ASSERT_EQUAL((int)Stage::Kid, (int)r.stage);

  // Hatched offline: awakeMin counts, then a valid clock adopts without stepping back.
  LifeRec o; hatch(o, 0);
  TEST_ASSERT_EQUAL_UINT32(0, o.hatchEpoch);
  o.awakeMin = 3 * 1440;                                                      // powered on 3 days
  TEST_ASSERT_TRUE(refresh(o, 0, 0));                                         // fallback: day 4 -> kid
  TEST_ASSERT_EQUAL((int)Stage::Kid, (int)o.stage);
  TEST_ASSERT_FALSE(refresh(o, DEC30_NOON, 0));                              // adopts hatch = now - 3 d
  TEST_ASSERT_EQUAL_UINT32(DEC30_NOON - 3 * 86400, o.hatchEpoch);
  TEST_ASSERT_EQUAL_UINT32(4, currentDay(o, DEC30_NOON, 0));
}

void test_egg_hatches_from_taps_only(void) {
  LifeRec r; clear(r, Kind::Egg);
  uint32_t rem = 0; bool hatched = false; uint32_t ms = 0; uint32_t steps = 0;
  while (!hatched && ms < 3600000u) {                         // tap on every 250 ms frame: 2 counted a second
    hatched = eggStep(r, rem, 250, 1);
    ms += 250; steps++;
  }
  TEST_ASSERT_TRUE(hatched);
  TEST_ASSERT_EQUAL_UINT8(100, r.warmth);
  TEST_ASSERT_EQUAL_UINT8(100, r.tapPts);                     // all of it from taps
  TEST_ASSERT_EQUAL_UINT32(25000, ms);                        // 50 counted taps, one per 500 ms
  TEST_ASSERT_EQUAL_UINT8(3, crackLevel(r.warmth));

  LifeRec c; clear(c, Kind::Egg);                              // calm: one tap a second -> ~50 s
  rem = 0; ms = 0; hatched = false;
  while (!hatched && ms < 3600000u) { hatched = eggStep(c, rem, 1000, 1); ms += 1000; }
  TEST_ASSERT_EQUAL_UINT32(50000, ms);

  LifeRec q; clear(q, Kind::Egg);                              // untouched: an hour of steps, no warmth
  rem = 0;
  for (uint32_t t = 0; t < 3600000u; t += 250) TEST_ASSERT_FALSE(eggStep(q, rem, 250, 0));
  TEST_ASSERT_EQUAL_UINT8(0, q.warmth);
  TEST_ASSERT_EQUAL_UINT8(0, crackLevel(q.warmth));

  LifeRec m; clear(m, Kind::Egg);                              // a burst of taps in one call counts once
  rem = 0;
  eggStep(m, rem, 600000, 50);                                 // even after a 10 min pause: banks one tap only
  TEST_ASSERT_EQUAL_UINT8(EGG_TAP_PTS, m.warmth);
  eggStep(m, rem, 10, 5);                                      // no credit left: dropped
  TEST_ASSERT_EQUAL_UINT8(EGG_TAP_PTS, m.warmth);

  LifeRec h; clear(h, Kind::Hatched);                          // not an egg: no-op
  rem = 0;
  TEST_ASSERT_FALSE(eggStep(h, rem, 1000, 1));
}

void test_style_tie_order_and_all_zero(void) {
  const uint16_t zero[4] = {0, 0, 0, 0};
  TEST_ASSERT_EQUAL((int)Style::Sparkly, (int)decideStyle(zero));
  const uint16_t tie[4] = {0, 40, 18, 0};                      // sporty and sleepyhead both score 256
  TEST_ASSERT_EQUAL((int)Style::Sporty, (int)decideStyle(tie));
  const uint16_t foodie[4] = {10, 10, 5, 18};
  TEST_ASSERT_EQUAL((int)Style::Foodie, (int)decideStyle(foodie));

  LifeRec r; hatch(r, DEC30_NOON);                             // grown-up freezes the style
  r.counters[1] = 30;
  refresh(r, DEC30_NOON + 6 * 86400, 0);
  TEST_ASSERT_EQUAL((int)Stage::Grown, (int)r.stage);
  TEST_ASSERT_EQUAL((int)Style::Sporty, (int)r.style);
  TEST_ASSERT_EQUAL_UINT8(GIFT_SWEATBAND, styleGift((Style)r.style));
}

void test_flourish_style_by_stage(void) {
  LifeRec r{}; r.kind = (uint8_t)Kind::Egg;                     // an egg: no flourish
  TEST_ASSERT_EQUAL((int)Style::None, (int)flourishStyle(r));
  TEST_ASSERT_EQUAL_UINT16(0, flourishEveryMin(Stage::Egg));

  hatch(r, DEC30_NOON);
  r.counters[1] = 20;                                           // mostly play: sporty leads (20/40 > 0)
  TEST_ASSERT_EQUAL((int)Style::None, (int)flourishStyle(r));   // baby: no hint
  TEST_ASSERT_EQUAL_UINT16(0, flourishEveryMin(Stage::Baby));
  refresh(r, DEC30_NOON + 2 * 86400, 0);
  TEST_ASSERT_EQUAL((int)Stage::Kid, (int)r.stage);
  TEST_ASSERT_EQUAL((int)Style::None, (int)flourishStyle(r));   // kid: no hint
  TEST_ASSERT_EQUAL_UINT16(0, flourishEveryMin(Stage::Kid));

  refresh(r, DEC30_NOON + 4 * 86400, 0);
  TEST_ASSERT_EQUAL((int)Stage::Teen, (int)r.stage);
  TEST_ASSERT_EQUAL((int)Style::Sporty, (int)flourishStyle(r)); // teen: hints at the leader
  TEST_ASSERT_EQUAL_UINT16(8, flourishEveryMin(Stage::Teen));
  r.counters[3] = 10;                                           // snacks: 10/18 beats 20/40, the hint follows
  TEST_ASSERT_EQUAL((int)Style::Foodie, (int)flourishStyle(r));

  refresh(r, DEC30_NOON + 6 * 86400, 0);
  TEST_ASSERT_EQUAL((int)Stage::Grown, (int)r.stage);
  TEST_ASSERT_EQUAL((int)Style::Foodie, (int)r.style);
  r.counters[1] = 400;                                          // the settled style holds, whatever the counters say
  TEST_ASSERT_EQUAL((int)Style::Foodie, (int)flourishStyle(r));
  TEST_ASSERT_EQUAL_UINT16(4, flourishEveryMin(Stage::Grown));
}

void test_care_cap_and_rates(void) {
  LifeRec r; hatch(r, DEC30_NOON);
  CareCap cap; memset(&cap, 0, sizeof(cap));
  int counted = 0;
  for (int i = 0; i < 20; i++) counted += noteCare(r, cap, CareKind::Play, 1000u + i * 1000);
  TEST_ASSERT_EQUAL(CARE_CAP_PER_HOUR, counted);               // mashing counts 4 an hour
  TEST_ASSERT_TRUE(noteCare(r, cap, CareKind::Play, 1000u + 3600000u));
  TEST_ASSERT_EQUAL_UINT16(5, r.counters[1]);

  TEST_ASSERT_EQUAL_UINT16(384, needRateQ8(Stage::Baby));
  TEST_ASSERT_EQUAL_UINT16(256, needRateQ8(Stage::Grown));
  TEST_ASSERT_TRUE(schoolExempt(r, 5));                        // unnamed (naming pending): exempt
  strcpy(r.name, "Bao");
  TEST_ASSERT_TRUE(schoolExempt(r, 1));                        // day-1 baby stays home
  TEST_ASSERT_FALSE(schoolExempt(r, 2));
}

void test_sanitize_cuts_broken_name(void) {
  LifeRec r; clear(r, Kind::Hatched);
  r.stage = 9; r.celebrated = 9; r.warmth = 200;
  memcpy(r.name, "Lo\xC3\xAF" "c\xC3", 7);                     // "Loïc" + half an accent
  sanitize(r);
  TEST_ASSERT_EQUAL((int)Stage::Grown, (int)r.stage);
  TEST_ASSERT_EQUAL_STRING("Lo\xC3\xAF" "c", r.name);
}

void test_gifts_for_skipped_stages(void) {
  TEST_ASSERT_EQUAL_UINT8(GIFT_BOW, giftsEarned((uint8_t)Stage::Baby, (uint8_t)Stage::Kid, 0));
  // teen -> grown with a sporty style: only the sweatband is new
  TEST_ASSERT_EQUAL_UINT8(GIFT_SWEATBAND, giftsEarned((uint8_t)Stage::Teen, (uint8_t)Stage::Grown, (uint8_t)Style::Sporty));
  // baby -> teen in one go (a skip): bow and star clip, both bits
  TEST_ASSERT_EQUAL_UINT8(GIFT_BOW | GIFT_STAR, giftsEarned((uint8_t)Stage::Baby, (uint8_t)Stage::Teen, 0));
  TEST_ASSERT_EQUAL_UINT8(0, giftsEarned((uint8_t)Stage::Kid, (uint8_t)Stage::Kid, 0));
  TEST_ASSERT_EQUAL_UINT8(GIFT_STAR, wornGift(GIFT_BOW | GIFT_STAR));
  TEST_ASSERT_EQUAL_UINT8(GIFT_TIARA, wornGift(GIFT_BOW | GIFT_STAR | GIFT_TIARA));
  TEST_ASSERT_EQUAL_UINT8(0, wornGift(0));
}

void test_name_letters_utf8(void) {
  char b[NAME_BYTES];
  // typing "chloe-diaeresis" one key at a time normalises to "Chloë"
  b[0] = 0;
  TEST_ASSERT_TRUE(nameAppend(b, "c"));
  TEST_ASSERT_TRUE(nameAppend(b, "H"));
  TEST_ASSERT_TRUE(nameAppend(b, "L"));
  TEST_ASSERT_TRUE(nameAppend(b, "o"));
  TEST_ASSERT_TRUE(nameAppend(b, "\xC3\xAB"));
  TEST_ASSERT_EQUAL_STRING("Chlo\xC3\xAB", b);
  TEST_ASSERT_EQUAL_INT(5, nameLetters(b));
  nameBackspace(b);
  TEST_ASSERT_EQUAL_STRING("Chlo", b);
  // 8 letters, 3 of them accented: accepted whole (16 bytes, so the limit counts letters, not bytes)
  b[0] = 0;
  const char* keys[] = {"l", "o", "\xC3\xAF", "c", "\xC3\xA9", "\xC3\xA8", "a", "n"};
  for (const char* k : keys) TEST_ASSERT_TRUE(nameAppend(b, k));
  TEST_ASSERT_EQUAL_INT(8, nameLetters(b));
  TEST_ASSERT_EQUAL_STRING("Lo\xC3\xAF" "c\xC3\xA9\xC3\xA8" "an", b);
  TEST_ASSERT_FALSE(nameAppend(b, "x"));              // a 9th letter is refused
  TEST_ASSERT_EQUAL_INT(8, nameLetters(b));
  // 8 two-byte letters fill NAME_BYTES exactly (16 + NUL)
  b[0] = 0;
  for (int i = 0; i < 8; i++) TEST_ASSERT_TRUE(nameAppend(b, "\xC3\xA7"));
  TEST_ASSERT_EQUAL_INT(16, (int)strlen(b));
  TEST_ASSERT_FALSE(nameAppend(b, "\xC3\xA7"));
  // rejects: digits, punctuation, unlisted accents, multi-letter keys
  b[0] = 0;
  TEST_ASSERT_FALSE(nameAppend(b, "1"));
  TEST_ASSERT_FALSE(nameAppend(b, " "));
  TEST_ASSERT_FALSE(nameAppend(b, "\xC3\xB1"));      // n-tilde is not on the list
  TEST_ASSERT_FALSE(nameAppend(b, "ab"));
  TEST_ASSERT_EQUAL_STRING("", b);
  nameBackspace(b);                                    // no-op when empty
  TEST_ASSERT_EQUAL_STRING("", b);
}

void test_name_from_normalises_and_bounds(void) {
  char b[NAME_BYTES];
  nameFrom(b, "MOCHI");
  TEST_ASSERT_EQUAL_STRING("Mochi", b);
  nameFrom(b, "\xC3\xA9lo\xC3\xAFse");                // e-acute first: capital E-acute
  TEST_ASSERT_EQUAL_STRING("\xC3\x89lo\xC3\xAFse", b);
  nameFrom(b, "A1 b-c!");                              // non-letters skipped
  TEST_ASSERT_EQUAL_STRING("Abc", b);
  nameFrom(b, "abcdefghijkl");                         // cut at 8 letters
  TEST_ASSERT_EQUAL_STRING("Abcdefgh", b);
  nameFrom(b, nullptr);
  TEST_ASSERT_EQUAL_STRING("", b);
  nameFrom(b, "\xC3");                                // a truncated multibyte tail is dropped
  TEST_ASSERT_EQUAL_STRING("", b);
  LifeRec r;
  clear(r, Kind::Hatched);
  setName(r, "fran\xC3\xA7ois!");
  TEST_ASSERT_EQUAL_STRING("Fran\xC3\xA7ois", r.name);
  TEST_ASSERT_TRUE(named(r));
}

// ---- the wardrobe (fresh-days-and-wardrobe D1-D3) -------------------------------------------------

static WardrobeRec fresh() { WardrobeRec w; memset(&w, 0, sizeof(w)); return w; }

void test_piece_values_are_saved_numbers(void) {
  // WardrobeRec::worn persists these: they must never move.
  TEST_ASSERT_EQUAL_UINT8(0, (uint8_t)Piece::None);
  TEST_ASSERT_EQUAL_UINT8(1, (uint8_t)Piece::Bow);
  TEST_ASSERT_EQUAL_UINT8(2, (uint8_t)Piece::Star);
  TEST_ASSERT_EQUAL_UINT8(3, (uint8_t)Piece::Tiara);
  TEST_ASSERT_EQUAL_UINT8(4, (uint8_t)Piece::Sweatband);
  TEST_ASSERT_EQUAL_UINT8(5, (uint8_t)Piece::Nightcap);
  TEST_ASSERT_EQUAL_UINT8(6, (uint8_t)Piece::Chef);
  TEST_ASSERT_EQUAL_UINT8(7, (uint8_t)Piece::FlowerCrown);
  TEST_ASSERT_EQUAL_UINT8(8, (uint8_t)Piece::PartyHat);
  TEST_ASSERT_EQUAL_UINT8(9, (uint8_t)Piece::RainbowBand);
  TEST_ASSERT_EQUAL_UINT8(10, (uint8_t)Piece::GoldCrown);
  TEST_ASSERT_EQUAL_UINT8(11, (uint8_t)Piece::SunHat);
  TEST_ASSERT_EQUAL_UINT8(12, (uint8_t)Piece::Beanie);
  TEST_ASSERT_EQUAL_UINT8(13, (uint8_t)Piece::BunnyEars);
  TEST_ASSERT_EQUAL_UINT8(14, (uint8_t)Piece::Headphones);
  TEST_ASSERT_EQUAL_UINT8(15, (uint8_t)Piece::Feather);
  TEST_ASSERT_EQUAL_UINT8(16, (uint8_t)Piece::CherryClip);
  TEST_ASSERT_EQUAL_UINT8(0, WORN_AUTO);
  TEST_ASSERT_EQUAL_UINT8(0xFF, WORN_NOTHING);
  TEST_ASSERT_EQUAL(10, (int)sizeof(WardrobeRec));
  const WardrobeRec w = fresh();                                 // all zero = "as before": auto, nothing earned
  TEST_ASSERT_EQUAL_UINT8(0, w.milestone);
  TEST_ASSERT_EQUAL_UINT8(WORN_AUTO, w.worn);
  Piece out[PIECE_COUNT];
  TEST_ASSERT_EQUAL_UINT8(0, piecesOwned(0, w, out));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)wornPiece(0, w));
}

void test_milestone_for_day(void) {
  TEST_ASSERT_EQUAL_UINT8(0, milestoneFor(0));
  TEST_ASSERT_EQUAL_UINT8(0, milestoneFor(1));
  TEST_ASSERT_EQUAL_UINT8(0, milestoneFor(13));
  TEST_ASSERT_EQUAL_UINT8(1, milestoneFor(14));
  TEST_ASSERT_EQUAL_UINT8(1, milestoneFor(29));
  TEST_ASSERT_EQUAL_UINT8(2, milestoneFor(30));
  TEST_ASSERT_EQUAL_UINT8(2, milestoneFor(49));
  TEST_ASSERT_EQUAL_UINT8(3, milestoneFor(50));
  TEST_ASSERT_EQUAL_UINT8(3, milestoneFor(99));
  TEST_ASSERT_EQUAL_UINT8(4, milestoneFor(100));
  TEST_ASSERT_EQUAL_UINT8(4, milestoneFor(400));
  // the day table the wardrobe's "dag N" tiles and the party banners read
  TEST_ASSERT_EQUAL_UINT32(0, milestoneDay(0));
  TEST_ASSERT_EQUAL_UINT32(14, milestoneDay(1));
  TEST_ASSERT_EQUAL_UINT32(30, milestoneDay(2));
  TEST_ASSERT_EQUAL_UINT32(50, milestoneDay(3));
  TEST_ASSERT_EQUAL_UINT32(100, milestoneDay(4));
  TEST_ASSERT_EQUAL_UINT32(0, milestoneDay(5));
  for (uint8_t m = 1; m <= MILESTONES; m++)                      // each milestone starts on its own day
    TEST_ASSERT_EQUAL_UINT8(m, milestoneFor(milestoneDay(m)));
  // its piece, in day order
  TEST_ASSERT_EQUAL((int)Piece::None, (int)milestonePiece(0));
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)milestonePiece(1));
  TEST_ASSERT_EQUAL((int)Piece::PartyHat, (int)milestonePiece(2));
  TEST_ASSERT_EQUAL((int)Piece::RainbowBand, (int)milestonePiece(3));
  TEST_ASSERT_EQUAL((int)Piece::GoldCrown, (int)milestonePiece(4));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)milestonePiece(5));
}

void test_skipped_milestones_give_every_piece(void) {
  TEST_ASSERT_EQUAL_UINT8(0x01, milestonePiecesEarned(0, 1));    // day 14 on time
  TEST_ASSERT_EQUAL_UINT8(0x03, milestonePiecesEarned(0, 2));    // jumped from none to day 30: flower crown + party hat
  TEST_ASSERT_EQUAL_UINT8(0x0F, milestonePiecesEarned(0, 4));    // everything at once
  TEST_ASSERT_EQUAL_UINT8(0x06, milestonePiecesEarned(1, 3));    // (1, 3] = days 30 and 50 only
  TEST_ASSERT_EQUAL_UINT8(0x08, milestonePiecesEarned(3, 4));
  TEST_ASSERT_EQUAL_UINT8(0x00, milestonePiecesEarned(2, 2));    // nothing new
  TEST_ASSERT_EQUAL_UINT8(0x00, milestonePiecesEarned(3, 1));    // never taken back (clock moved backwards)
  TEST_ASSERT_EQUAL_UINT8(0x00, milestonePiecesEarned(255, 255));
  TEST_ASSERT_EQUAL_UINT8(0x0F, milestonePiecesEarned(0, 200));  // clamped to the four milestones
  // the same skip as the party commit runs it: day-12 pet seen on day 35 -> milestone 2, both pieces owned
  WardrobeRec w = fresh();
  const uint8_t target = milestoneFor(35);
  w.msPieces |= milestonePiecesEarned(w.milestone, target);
  w.milestone = target;
  TEST_ASSERT_EQUAL_UINT8(2, w.milestone);
  Piece out[PIECE_COUNT];
  TEST_ASSERT_EQUAL_UINT8(2, piecesOwned(0, w, out));
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)out[0]);
  TEST_ASSERT_EQUAL((int)Piece::PartyHat, (int)out[1]);
}

void test_idea_pieces_every_seven(void) {
  TEST_ASSERT_EQUAL_UINT8(0, ideaPieces(0));
  TEST_ASSERT_EQUAL_UINT8(0, ideaPieces(6));
  TEST_ASSERT_EQUAL_UINT8(1, ideaPieces(7));
  TEST_ASSERT_EQUAL_UINT8(1, ideaPieces(13));
  TEST_ASSERT_EQUAL_UINT8(2, ideaPieces(14));
  TEST_ASSERT_EQUAL_UINT8(5, ideaPieces(41));
  TEST_ASSERT_EQUAL_UINT8(6, ideaPieces(42));
  TEST_ASSERT_EQUAL_UINT8(6, ideaPieces(500));                   // the sixth piece is the last
  TEST_ASSERT_EQUAL_UINT8(6, ideaPieces(65535));
}

void test_pieces_owned_in_piece_order(void) {
  Piece out[PIECE_COUNT];
  WardrobeRec w = fresh();
  w.msPieces = 0x05;                                             // flower crown + rainbow band
  w.ideasDone = 15;                                              // two idea pieces
  const uint8_t n = piecesOwned(GIFT_BOW | GIFT_STAR | GIFT_CHEF, w, out);
  TEST_ASSERT_EQUAL_UINT8(7, n);
  const Piece want[] = {Piece::Bow, Piece::Star, Piece::Chef, Piece::FlowerCrown, Piece::RainbowBand, Piece::SunHat, Piece::Beanie};
  for (int i = 0; i < 7; i++) TEST_ASSERT_EQUAL((int)want[i], (int)out[i]);
  // everything: all sixteen, in Piece order (a real pet never owns all six gift bits, the mask doesn't care)
  WardrobeRec all = fresh();
  all.msPieces = 0x0F; all.ideasDone = 500;
  TEST_ASSERT_EQUAL_UINT8(PIECE_COUNT, piecesOwned(0x3F, all, out));
  for (int i = 0; i < PIECE_COUNT; i++) TEST_ASSERT_EQUAL(i + 1, (int)out[i]);
  // a style gift is owned once, by the gift bit
  TEST_ASSERT_EQUAL_UINT8(1, piecesOwned(GIFT_TIARA, fresh(), out));
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)out[0]);
}

static Piece pieceOfGiftBit(int g) {                             // an independent bit -> piece, for the loop below
  for (int i = 0; i < 6; i++) if (g == (1 << i)) return (Piece)(i + 1);
  return Piece::None;
}

void test_worn_piece_auto_matches_worn_gift(void) {
  TEST_ASSERT_EQUAL((int)Piece::Bow, (int)giftPiece(GIFT_BOW));
  TEST_ASSERT_EQUAL((int)Piece::Star, (int)giftPiece(GIFT_STAR));
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)giftPiece(GIFT_TIARA));
  TEST_ASSERT_EQUAL((int)Piece::Sweatband, (int)giftPiece(GIFT_SWEATBAND));
  TEST_ASSERT_EQUAL((int)Piece::Nightcap, (int)giftPiece(GIFT_NIGHTCAP));
  TEST_ASSERT_EQUAL((int)Piece::Chef, (int)giftPiece(GIFT_CHEF));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)giftPiece(0));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)giftPiece(GIFT_BOW | GIFT_STAR));   // not a single bit
  TEST_ASSERT_EQUAL((int)Piece::None, (int)giftPiece(0x40));
  // every 6-bit gifts value, no milestones: exactly what the pet wears today
  for (int ideas = 0; ideas <= 500; ideas += 500) {              // and idea pieces never win auto, however many
    WardrobeRec w = fresh();
    w.ideasDone = (uint16_t)ideas;
    for (int g = 0; g < 64; g++) {
      TEST_ASSERT_EQUAL_MESSAGE((int)pieceOfGiftBit(wornGift((uint8_t)g)), (int)wornPiece((uint8_t)g, w), "auto == wornGift");
    }
  }
  // the gift bits above the six are ignored, as wornGift ignores them
  const WardrobeRec w = fresh();
  TEST_ASSERT_EQUAL((int)Piece::None, (int)wornPiece(0xC0, w));
  TEST_ASSERT_EQUAL((int)Piece::Bow, (int)wornPiece(0xC1, w));
}

void test_worn_piece_auto_takes_newest_milestone(void) {
  WardrobeRec w = fresh();
  w.msPieces = 0x01;                                             // day 14
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)wornPiece(GIFT_BOW | GIFT_STAR | GIFT_TIARA, w));   // over the style gift
  w.msPieces = 0x03;                                             // day 30 as well
  TEST_ASSERT_EQUAL((int)Piece::PartyHat, (int)wornPiece(GIFT_BOW | GIFT_STAR | GIFT_TIARA, w));
  w.msPieces = 0x05;                                             // 14 and 50 (30 skipped by the data, not by the rule): newest wins
  TEST_ASSERT_EQUAL((int)Piece::RainbowBand, (int)wornPiece(GIFT_CHEF, w));
  w.msPieces = 0x0F;
  w.ideasDone = 500;                                             // idea pieces do not beat it
  TEST_ASSERT_EQUAL((int)Piece::GoldCrown, (int)wornPiece(GIFT_SWEATBAND, w));
  w.msPieces = 0xF0;                                             // junk above the four bits: ignored
  TEST_ASSERT_EQUAL((int)Piece::Sweatband, (int)wornPiece(GIFT_SWEATBAND, w));
}

void test_worn_piece_choice_nothing_and_unowned(void) {
  WardrobeRec w = fresh();
  const uint8_t gifts = GIFT_BOW | GIFT_STAR | GIFT_NIGHTCAP;
  w.msPieces = 0x01;
  w.ideasDone = 8;                                               // one idea piece: the sun hat
  w.worn = (uint8_t)Piece::Bow;                                  // an owned gift chosen over the newer pieces
  TEST_ASSERT_EQUAL((int)Piece::Bow, (int)wornPiece(gifts, w));
  w.worn = (uint8_t)Piece::SunHat;                               // a chosen idea piece
  TEST_ASSERT_EQUAL((int)Piece::SunHat, (int)wornPiece(gifts, w));
  w.worn = (uint8_t)Piece::FlowerCrown;                          // a chosen milestone piece
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)wornPiece(gifts, w));
  w.worn = WORN_NOTHING;                                         // "nothing"
  TEST_ASSERT_EQUAL((int)Piece::None, (int)wornPiece(gifts, w));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)wornPiece(0, w));
  // an unowned choice falls back to auto (the newest milestone piece here), it never wears what it doesn't own
  w.worn = (uint8_t)Piece::Tiara;                                // no tiara
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)wornPiece(gifts, w));
  w.worn = (uint8_t)Piece::PartyHat;                             // day 30 not reached
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)wornPiece(gifts, w));
  w.worn = (uint8_t)Piece::Beanie;                               // only one idea piece
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)wornPiece(gifts, w));
  w.msPieces = 0;
  TEST_ASSERT_EQUAL((int)Piece::Nightcap, (int)wornPiece(gifts, w));    // ... and plain auto is today's wornGift
  // garbage must not index anything: 17..0xFE, and 0xFF is the only "nothing"
  const uint8_t junk[] = {17, 18, 100, 0x80, 0xFE};
  for (unsigned i = 0; i < sizeof(junk); i++) {
    w.worn = junk[i];
    TEST_ASSERT_EQUAL((int)Piece::Nightcap, (int)wornPiece(gifts, w));
  }
  // the same worn value is a different piece on a pet that owns it
  w.worn = (uint8_t)Piece::Tiara;
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)wornPiece(gifts | GIFT_TIARA, w));
}

void test_newest_given_per_party(void) {
  const WardrobeRec w = fresh();
  // kid, teen and grown-up commits, as the party gives them
  TEST_ASSERT_EQUAL((int)Piece::Bow, (int)newestGiven(0, GIFT_BOW, w, w));
  TEST_ASSERT_EQUAL((int)Piece::Star, (int)newestGiven(GIFT_BOW, GIFT_BOW | GIFT_STAR, w, w));
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)newestGiven(GIFT_BOW | GIFT_STAR, GIFT_BOW | GIFT_STAR | GIFT_TIARA, w, w));
  TEST_ASSERT_EQUAL((int)Piece::Chef, (int)newestGiven(GIFT_BOW | GIFT_STAR, GIFT_BOW | GIFT_STAR | GIFT_CHEF, w, w));
  // skipped stages: the newest of the new gifts
  TEST_ASSERT_EQUAL((int)Piece::Star, (int)newestGiven(0, GIFT_BOW | GIFT_STAR, w, w));                      // baby -> teen
  TEST_ASSERT_EQUAL((int)Piece::Sweatband, (int)newestGiven(0, GIFT_BOW | GIFT_STAR | GIFT_SWEATBAND, w, w));   // baby -> grown
  TEST_ASSERT_EQUAL((int)Piece::Nightcap, (int)newestGiven(GIFT_BOW, GIFT_BOW | GIFT_STAR | GIFT_NIGHTCAP, w, w));   // kid -> grown
  // nothing new: None, and the caller keeps `worn`
  TEST_ASSERT_EQUAL((int)Piece::None, (int)newestGiven(GIFT_BOW, GIFT_BOW, w, w));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)newestGiven(0, 0, w, w));
  // a stage party's commit, using the real earned bits
  uint8_t gifts = GIFT_BOW;
  const uint8_t earned = giftsEarned((uint8_t)Stage::Kid, (uint8_t)Stage::Teen, 0);
  TEST_ASSERT_EQUAL((int)Piece::Star, (int)newestGiven(gifts, gifts | earned, w, w));
}

void test_newest_given_milestones_and_ideas(void) {
  const uint8_t gifts = GIFT_BOW | GIFT_STAR | GIFT_TIARA;
  WardrobeRec before = fresh(), after = fresh();
  // day 14 on time
  after.msPieces = milestonePiecesEarned(0, 1); after.milestone = 1;
  TEST_ASSERT_EQUAL((int)Piece::FlowerCrown, (int)newestGiven(gifts, gifts, before, after));
  // a skipped milestone (nothing -> day 30): both pieces new, the party hat is the newest
  after.msPieces = milestonePiecesEarned(0, 2); after.milestone = 2;
  TEST_ASSERT_EQUAL((int)Piece::PartyHat, (int)newestGiven(gifts, gifts, before, after));
  // day 12 -> day 120 in one go: the golden crown
  after.msPieces = milestonePiecesEarned(0, 4); after.milestone = 4;
  TEST_ASSERT_EQUAL((int)Piece::GoldCrown, (int)newestGiven(gifts, gifts, before, after));
  // from day 30 to day 50: only the rainbow band is new
  before.msPieces = 0x03; before.milestone = 2;
  after.msPieces = 0x07; after.milestone = 3;
  TEST_ASSERT_EQUAL((int)Piece::RainbowBand, (int)newestGiven(gifts, gifts, before, after));
  // unchanged record: nothing
  TEST_ASSERT_EQUAL((int)Piece::None, (int)newestGiven(gifts, gifts, after, after));
  // idea presents: every 7th idea gives the next piece, in order, the others give none
  WardrobeRec a = fresh(), b = fresh();
  a.ideasDone = 6; b.ideasDone = 7;
  TEST_ASSERT_EQUAL((int)Piece::SunHat, (int)newestGiven(gifts, gifts, a, b));
  a.ideasDone = 7; b.ideasDone = 8;
  TEST_ASSERT_EQUAL((int)Piece::None, (int)newestGiven(gifts, gifts, a, b));
  a.ideasDone = 13; b.ideasDone = 14;
  TEST_ASSERT_EQUAL((int)Piece::Beanie, (int)newestGiven(gifts, gifts, a, b));
  a.ideasDone = 41; b.ideasDone = 42;
  TEST_ASSERT_EQUAL((int)Piece::CherryClip, (int)newestGiven(gifts, gifts, a, b));
  a.ideasDone = 42; b.ideasDone = 43;                            // after the sixth piece, no more presents
  TEST_ASSERT_EQUAL((int)Piece::None, (int)newestGiven(gifts, gifts, a, b));
}

void test_kid_that_chose_nothing_gets_the_star_clip(void) {
  // the kid chose "nothing" ...
  uint8_t gifts = GIFT_BOW;
  WardrobeRec w = fresh();
  w.worn = WORN_NOTHING;
  TEST_ASSERT_EQUAL((int)Piece::None, (int)wornPiece(gifts, w));
  // ... then the teen party commits: gifts rise, and `worn` is set to what it gave
  const WardrobeRec before = w;
  const uint8_t giftsBefore = gifts;
  gifts |= giftsEarned((uint8_t)Stage::Kid, (uint8_t)Stage::Teen, 0);
  const Piece given = newestGiven(giftsBefore, gifts, before, w);
  TEST_ASSERT_EQUAL((int)Piece::Star, (int)given);
  TEST_ASSERT_TRUE(given != Piece::None);
  w.worn = (uint8_t)given;
  TEST_ASSERT_EQUAL((int)Piece::Star, (int)wornPiece(gifts, w));
  // the child may choose the bow after that; the star clip does not creep back
  w.worn = (uint8_t)Piece::Bow;
  TEST_ASSERT_EQUAL((int)Piece::Bow, (int)wornPiece(gifts, w));
  // and "nothing" over a milestone: the party hat pops on at its party all the same
  gifts = GIFT_BOW | GIFT_STAR | GIFT_CHEF;
  w = fresh();
  w.worn = WORN_NOTHING; w.msPieces = 0x01; w.milestone = 1;
  TEST_ASSERT_EQUAL((int)Piece::None, (int)wornPiece(gifts, w));
  const WardrobeRec ms1 = w;
  w.msPieces |= milestonePiecesEarned(w.milestone, 2); w.milestone = 2;
  w.worn = (uint8_t)newestGiven(gifts, gifts, ms1, w);
  TEST_ASSERT_EQUAL((int)Piece::PartyHat, (int)wornPiece(gifts, w));
}

void test_sanitize_wardrobe_record(void) {
  WardrobeRec w;
  memset(&w, 0xFF, sizeof(w));                                   // erased flash
  sanitize(w);
  TEST_ASSERT_EQUAL_UINT8(MILESTONES, w.milestone);
  TEST_ASSERT_EQUAL_UINT8(0x0F, w.msPieces);
  TEST_ASSERT_EQUAL_UINT8(0x0F, w.styleGifts);
  TEST_ASSERT_EQUAL_UINT8(30, w.styleCount[0]);                  // counts saturate at the style's need
  TEST_ASSERT_EQUAL_UINT8(40, w.styleCount[1]);
  TEST_ASSERT_EQUAL_UINT8(18, w.styleCount[2]);
  TEST_ASSERT_EQUAL_UINT8(18, w.styleCount[3]);
  TEST_ASSERT_EQUAL_UINT8(WORN_NOTHING, w.worn);                 // 0xFF is a valid choice
  w.worn = 17;
  sanitize(w);
  TEST_ASSERT_EQUAL_UINT8(WORN_AUTO, w.worn);                    // an unknown piece goes back to auto
  w.worn = 16;
  sanitize(w);
  TEST_ASSERT_EQUAL_UINT8(16, w.worn);
  WardrobeRec z = fresh();
  sanitize(z);                                                   // fresh stays fresh
  TEST_ASSERT_EQUAL_UINT8(0, z.milestone);
  TEST_ASSERT_EQUAL_UINT8(0, z.msPieces);
  TEST_ASSERT_EQUAL_UINT8(WORN_AUTO, z.worn);
}

// A hatched grown-up with a settled style (the counters gave that style), and its party celebrated.
static LifeRec grownUp(Style st) {
  LifeRec r; hatch(r, DEC30_NOON);
  strcpy(r.name, "Mochi");
  r.stage = r.celebrated = (uint8_t)Stage::Grown;
  r.style = (uint8_t)st;
  r.counters[(uint8_t)st - 1] = 40;
  r.gifts = GIFT_BOW | GIFT_STAR | styleGift(st);
  return r;
}

// One counted care each: 4 an hour, so step an hour after every 4th.
static uint32_t practiceAt(int n) { return 1000u + (uint32_t)(n / CARE_CAP_PER_HOUR) * 3600000u + (uint32_t)(n % CARE_CAP_PER_HOUR) * 1000u; }

void test_practice_foodie_earns_the_tiara_on_the_30th_bath(void) {
  const LifeRec r = grownUp(Style::Foodie);
  LifeRec copy; memcpy(&copy, &r, sizeof(r));
  WardrobeRec w = fresh();
  CareCap cap; memset(&cap, 0, sizeof(cap));
  TEST_ASSERT_EQUAL_UINT8(30, practiceNeed(Style::Sparkly));
  TEST_ASSERT_EQUAL_UINT8(40, practiceNeed(Style::Sporty));
  TEST_ASSERT_EQUAL_UINT8(18, practiceNeed(Style::Sleepyhead));
  TEST_ASSERT_EQUAL_UINT8(18, practiceNeed(Style::Foodie));
  TEST_ASSERT_EQUAL_UINT8(0, practiceNeed(Style::None));
  for (int n = 0; n < 29; n++)
    TEST_ASSERT_EQUAL((int)Piece::None, (int)notePractice(w, cap, r, CareKind::Clean, practiceAt(n)));
  TEST_ASSERT_EQUAL_UINT8(29, w.styleCount[0]);
  TEST_ASSERT_EQUAL_UINT8(0, w.styleGifts);
  const WardrobeRec before = w;
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)notePractice(w, cap, r, CareKind::Clean, practiceAt(29)));   // the 30th
  TEST_ASSERT_EQUAL_UINT8(30, w.styleCount[0]);
  TEST_ASSERT_EQUAL_UINT8(GIFT_TIARA >> 2, w.styleGifts);
  // the present path: the tiara is new and goes on, the pet is still a foodie, the life record untouched
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)newestGiven(r.gifts, r.gifts, before, w));
  w.worn = (uint8_t)newestGiven(r.gifts, r.gifts, before, w);
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)wornPiece(r.gifts, w));
  TEST_ASSERT_EQUAL_MEMORY(&copy, &r, sizeof(r));
  TEST_ASSERT_EQUAL((int)Style::Foodie, (int)flourishStyle(r));
  // saturation: more baths stay at the need and give nothing new
  for (int n = 30; n < 40; n++)
    TEST_ASSERT_EQUAL((int)Piece::None, (int)notePractice(w, cap, r, CareKind::Clean, practiceAt(n)));
  TEST_ASSERT_EQUAL_UINT8(30, w.styleCount[0]);
  TEST_ASSERT_EQUAL_UINT8(GIFT_TIARA >> 2, w.styleGifts);
}

void test_practice_cap_and_mapping(void) {
  const LifeRec r = grownUp(Style::Sparkly);
  WardrobeRec w = fresh();
  CareCap cap; memset(&cap, 0, sizeof(cap));
  for (int i = 0; i < 10; i++) notePractice(w, cap, r, CareKind::Snack, 1000u + i * 1000u);   // mashing
  TEST_ASSERT_EQUAL_UINT8(4, w.styleCount[3]);                                             // only 4 an hour
  notePractice(w, cap, r, CareKind::Snack, 1000u + 3600000u);                              // a new hour
  TEST_ASSERT_EQUAL_UINT8(5, w.styleCount[3]);
  // a book and a tuck-in both feed the nightcap, and share its 4 an hour
  for (int i = 0; i < 3; i++) notePractice(w, cap, r, CareKind::Read, 5000u + i);
  for (int i = 0; i < 3; i++) notePractice(w, cap, r, CareKind::TuckIn, 6000u + i);
  TEST_ASSERT_EQUAL_UINT8(4, w.styleCount[2]);
  notePractice(w, cap, r, CareKind::Play, 7000u);
  TEST_ASSERT_EQUAL_UINT8(1, w.styleCount[1]);
  TEST_ASSERT_EQUAL_UINT8(0, w.styleCount[0]);                                             // its own style: nothing
  // sharing the cap with noteCare: a grown-up's noteCare refuses without taking a point
  LifeRec g = grownUp(Style::Sparkly);
  CareCap c2; memset(&c2, 0, sizeof(c2));
  WardrobeRec w2 = fresh();
  for (int i = 0; i < 4; i++) {
    TEST_ASSERT_FALSE(noteCare(g, c2, CareKind::Play, 100u + i));
    notePractice(w2, c2, g, CareKind::Play, 100u + i);
  }
  TEST_ASSERT_EQUAL_UINT8(4, w2.styleCount[1]);
  TEST_ASSERT_EQUAL_UINT16(0, g.counters[1]);
}

void test_practice_not_for_a_teen_or_its_own_style(void) {
  LifeRec teen = grownUp(Style::Sporty);
  teen.stage = teen.celebrated = (uint8_t)Stage::Teen;
  teen.style = (uint8_t)Style::None;
  WardrobeRec w = fresh();
  CareCap cap; memset(&cap, 0, sizeof(cap));
  for (int n = 0; n < 40; n++) notePractice(w, cap, teen, CareKind::Clean, practiceAt(n));
  TEST_ASSERT_EQUAL_UINT8(0, w.styleCount[0]);                 // teen baths don't count toward the tiara
  TEST_ASSERT_EQUAL_UINT8(0, w.styleGifts);
  // and they never took a point from the cap: the teen's own style counting still gets 4 this hour
  int counted = 0;
  for (int i = 0; i < 4; i++) counted += noteCare(teen, cap, CareKind::Clean, practiceAt(39) + 1 + i);
  TEST_ASSERT_EQUAL(4, counted);
  // its own style: a sporty grown-up's play never counts, the sweatband comes from its party only
  const LifeRec sporty = grownUp(Style::Sporty);
  WardrobeRec ws = fresh();
  CareCap cs; memset(&cs, 0, sizeof(cs));
  for (int n = 0; n < 60; n++)
    TEST_ASSERT_EQUAL((int)Piece::None, (int)notePractice(ws, cs, sporty, CareKind::Play, practiceAt(n)));
  TEST_ASSERT_EQUAL_UINT8(0, ws.styleCount[1]);
  TEST_ASSERT_EQUAL_UINT8(0, ws.styleGifts);
  // an egg or a grown-up without a style counts nothing
  LifeRec egg; clear(egg, Kind::Egg);
  TEST_ASSERT_EQUAL((int)Piece::None, (int)notePractice(ws, cs, egg, CareKind::Snack, 1u));
  LifeRec nostyle = grownUp(Style::Sparkly); nostyle.style = (uint8_t)Style::None;
  TEST_ASSERT_EQUAL((int)Piece::None, (int)notePractice(ws, cs, nostyle, CareKind::Snack, 2u));
  TEST_ASSERT_EQUAL_UINT8(0, ws.styleCount[3]);
}

void test_style_gifts_owned_never_auto(void) {
  const uint8_t gifts = GIFT_BOW | GIFT_STAR | GIFT_NIGHTCAP;   // a grown-up sleepyhead
  WardrobeRec w = fresh();
  w.styleGifts = (GIFT_TIARA | GIFT_CHEF) >> 2;                 // earned the tiara and the chef hat
  const uint32_t own = ownedMask(gifts, w);
  TEST_ASSERT_TRUE(own >> (uint8_t)Piece::Tiara & 1u);
  TEST_ASSERT_TRUE(own >> (uint8_t)Piece::Chef & 1u);
  TEST_ASSERT_TRUE(own >> (uint8_t)Piece::Nightcap & 1u);
  TEST_ASSERT_FALSE(own >> (uint8_t)Piece::Sweatband & 1u);
  Piece out[PIECE_COUNT];
  TEST_ASSERT_EQUAL_UINT8(5, piecesOwned(gifts, w, out));       // bow, star, tiara, nightcap, chef
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)out[2]);
  TEST_ASSERT_EQUAL((int)Piece::Chef, (int)out[4]);
  // auto still wears the party's nightcap: the earned accessories only go on through `worn`
  TEST_ASSERT_EQUAL((int)Piece::Nightcap, (int)wornPiece(gifts, w));
  w.worn = (uint8_t)Piece::Tiara;
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)wornPiece(gifts, w));
  // newestGiven: the tiara earned by care
  WardrobeRec a = fresh(), b = fresh();
  b.styleGifts = GIFT_TIARA >> 2;
  TEST_ASSERT_EQUAL((int)Piece::Tiara, (int)newestGiven(gifts, gifts, a, b));
  TEST_ASSERT_EQUAL((int)Piece::None, (int)newestGiven(gifts, gifts, b, b));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_stage_from_day);
  RUN_TEST(test_day_counting_across_year);
  RUN_TEST(test_stage_is_monotonic_and_clock_adopts);
  RUN_TEST(test_egg_hatches_from_taps_only);
  RUN_TEST(test_style_tie_order_and_all_zero);
  RUN_TEST(test_care_cap_and_rates);
  RUN_TEST(test_sanitize_cuts_broken_name);
  RUN_TEST(test_gifts_for_skipped_stages);
  RUN_TEST(test_name_letters_utf8);
  RUN_TEST(test_name_from_normalises_and_bounds);
  RUN_TEST(test_flourish_style_by_stage);
  RUN_TEST(test_piece_values_are_saved_numbers);
  RUN_TEST(test_milestone_for_day);
  RUN_TEST(test_skipped_milestones_give_every_piece);
  RUN_TEST(test_idea_pieces_every_seven);
  RUN_TEST(test_pieces_owned_in_piece_order);
  RUN_TEST(test_worn_piece_auto_matches_worn_gift);
  RUN_TEST(test_worn_piece_auto_takes_newest_milestone);
  RUN_TEST(test_worn_piece_choice_nothing_and_unowned);
  RUN_TEST(test_newest_given_per_party);
  RUN_TEST(test_newest_given_milestones_and_ideas);
  RUN_TEST(test_kid_that_chose_nothing_gets_the_star_clip);
  RUN_TEST(test_sanitize_wardrobe_record);
  RUN_TEST(test_practice_foodie_earns_the_tiara_on_the_30th_bath);
  RUN_TEST(test_practice_cap_and_mapping);
  RUN_TEST(test_practice_not_for_a_teen_or_its_own_style);
  RUN_TEST(test_style_gifts_owned_never_auto);
  return UNITY_END();
}
