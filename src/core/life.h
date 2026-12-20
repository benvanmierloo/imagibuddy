#pragma once
#include <stdint.h>

// Pure life-cycle logic (hatch-and-grow D1): egg warmth, stage from real days,
// style from care, stage-based care rates, naps and rig proportions per stage.
// Hardware-free (no Arduino includes), native-tested. main passes plain inputs:
// a UTC epoch (0 = clock unknown), the local UTC offset, elapsed ms.
namespace life {

enum class Stage : uint8_t { Egg, Baby, Kid, Teen, Grown };
enum class Style : uint8_t { None, Sparkly, Sporty, Sleepyhead, Foodie };
enum class Kind  : uint8_t { Unstarted, Egg, Hatched };
// What the care sites report. Each feeds one style counter (D10).
enum class CareKind : uint8_t { Clean, Play, Read, Snack, TuckIn };

static constexpr int NAME_BYTES = 17;       // UTF-8, 8 letters x 2 bytes + NUL ("" = not named yet)

// Gift bits (LifeRec::gifts): one accessory each (D9).
enum : uint8_t { GIFT_BOW = 1, GIFT_STAR = 2, GIFT_TIARA = 4, GIFT_SWEATBAND = 8, GIFT_NIGHTCAP = 16, GIFT_CHEF = 32 };

// One animal's life, saved verbatim under the NVS key "life" (design D4).
struct LifeRec {
  uint32_t hatchEpoch;          // UTC seconds of hatching; 0 = unknown / not hatched
  uint16_t awakeMin;            // powered-on minutes since hatch (no-clock fallback)
  uint16_t counters[4];         // sparkly, sporty, sleepyhead, foodie (saturating)
  char     name[NAME_BYTES];    // UTF-8, "" = not named yet
  uint8_t  kind;                // Kind
  uint8_t  stage;               // last stage reached (monotonic; Egg until hatched)
  uint8_t  celebrated;          // last stage whose party played (pending = stage > celebrated)
  uint8_t  warmth, tapPts;      // egg progress 0..100, and the share that came from taps (<= warmth; all of it since tap-to-hatch)
  uint8_t  style;               // Style (None until grown-up)
  uint8_t  gifts;               // GIFT_* bitmask
};
static_assert(sizeof(LifeRec) == 40, "LifeRec is a saved layout (LifeSaveV1)");

// ---- stages on real days -------------------------------------------------
static constexpr uint32_t DAYS_PER_STAGE = 2;         // baby 1-2, kid 3-4, teen 5-6, grown 7+
Stage stageForDay(uint32_t day);                      // day >= 1 (0 counts as 1)

int64_t  daysFromCivil(int y, int m, int d);          // days since 1970-01-01 (proleptic Gregorian)
uint32_t ymdFromEpoch(int64_t utc, int tzOffsetMin);  // local yyyymmdd
// Hatch date = day 1: 30 Dec -> 1 Jan is day 3. Today before the hatch date -> 1.
uint32_t dayNumber(uint32_t hatchYmd, uint32_t todayYmd);
// Calendar day for a hatched record, or 0 when the clock or the hatch date is unknown.
uint32_t clockDay(const LifeRec& r, int64_t nowUtc, int tzOffsetMin);
// max(clock day, 1 + awakeMin/1440) (D3); clockDay 0 = unknown.
uint32_t effectiveDay(uint32_t clockDay, uint32_t awakeMin);
// Clock became valid while hatchEpoch == 0: hatchEpoch = now - awakeMin*60, so the
// calendar takes over without stepping back. Returns true when it adopted.
bool adoptClock(LifeRec& r, int64_t nowUtc);
// The boot/minute recompute: adopt the clock, then raise the stage (never lower it).
// Grown-up freezes the style. Returns true when the stage rose (a party is then pending).
bool refresh(LifeRec& r, int64_t nowUtc, int tzOffsetMin);
uint32_t currentDay(const LifeRec& r, int64_t nowUtc, int tzOffsetMin);   // effective day, for the age slot
inline bool partyPending(const LifeRec& r) { return r.kind == (uint8_t)Kind::Hatched && r.stage > r.celebrated; }
void tickAwake(LifeRec& r);                           // +1 powered-on minute (saturating)

// ---- records ---------------------------------------------------------------
void clear(LifeRec& r, Kind k);                       // zeroed record of that kind (Egg/Unstarted)
// Clamp every field of a loaded record; cut `name` to valid UTF-8 within NAME_BYTES.
void sanitize(LifeRec& r);
bool named(const LifeRec& r);

// ---- the name (D12) ---------------------------------------------------------------
// Letters only: A-Z, a-z and the nine accented letters e-acute e-grave e-circ e-diaeresis a-grave
// c-cedilla i-diaeresis o-diaeresis u-diaeresis (all U+00xx, so 2 bytes) in both cases. At most
// NAME_MAX_LETTERS, counted as letters, never bytes (8 x 2 bytes + NUL = NAME_BYTES). Stored
// "first upper, rest lower". All of these are pure and take a NAME_BYTES-sized buffer.
static constexpr int NAME_MAX_LETTERS = 8;
bool nameLetter(uint32_t codepoint);                  // is this an accepted name letter?
int  nameLetters(const char* utf8);                   // the letter count (0 for null / empty)
// Type one key (UTF-8, exactly one accepted letter) onto the end of `buf`. False, and `buf`
// unchanged, when the key isn't an accepted letter or the name already has 8 letters.
bool nameAppend(char* buf, const char* key);
void nameBackspace(char* buf);                        // drop the last letter (a no-op when empty)
// `buf` = the accepted letters of `src` (anything else is skipped), at most 8, first upper and the
// rest lower; always NUL-terminated within NAME_BYTES.
void nameFrom(char* buf, const char* src);
void setName(LifeRec& r, const char* src);            // nameFrom() into r.name

// ---- the egg (D6) -----------------------------------------------------------
static constexpr uint8_t  EGG_TAP_PTS    = 2;         // per counted tap: 50 counted taps hatch the egg
static constexpr uint32_t EGG_TAP_GAP_MS = 500;       // at most one counted tap per 500 ms (2 a second): fastest hatch ~25 s
// Advance the egg: warmth comes from taps only (no passive warmth, an untouched egg waits). remMs is the
// tap-rate credit (runtime only, not saved): elapsedMs is added and capped at one EGG_TAP_GAP_MS, each
// counted tap spends one gap, taps without credit are dropped. True when warmth reaches 100 (it stays 100).
// No-op unless the record is an Egg.
bool eggStep(LifeRec& r, uint32_t& remMs, uint32_t elapsedMs, uint8_t taps);
uint8_t crackLevel(uint8_t warmth);                   // 0..3 cracks, at ~1/3, ~2/3, ~9/10
// Hatch: Hatched, Baby on day 1, its party already celebrated (the hatch is its own),
// no name yet. nowUtc 0 = clock unknown (hatchEpoch stays 0, awakeMin counts).
void hatch(LifeRec& r, int64_t nowUtc);

// ---- style from care (D10) -----------------------------------------------------
static constexpr uint8_t CARE_CAP_PER_HOUR = 4;
// Runtime-only mash limiter (not saved): per counter, its hour window start and points in it.
struct CareCap { uint32_t winStartMs[4]; uint8_t pts[4]; bool started[4]; };
// Count one care action for a hatched baby/kid/teen; true if it counted. nowMs = uptime.
bool noteCare(LifeRec& r, CareCap& cap, CareKind k, uint32_t nowMs);
Style decideStyle(const uint16_t counters[4]);        // highest normalised score; ties sparkly>sporty>sleepyhead>foodie; all zero = sparkly
uint8_t styleGift(Style s);
// The style whose idle flourish the pet does (style-reveal D3): a hatched grown-up its settled style,
// a hatched teen the style it would get now (the hint follows the care), anything else None.
Style flourishStyle(const LifeRec& r);
// Minutes between those flourishes: grown-up 4, teen 8 (a rarer hint), else 0 (none).
uint16_t flourishEveryMin(Stage s);
// The gift bits earned by the stages in (celebrated, stage] (D7: a skip gives every skipped
// gift): kid = bow, teen = star clip, grown-up = the style's gift (tiara/sweatband/nightcap/chef).
uint8_t giftsEarned(uint8_t celebrated, uint8_t stage, uint8_t style);
// The accessory worn: the newest gift (highest bit), 0 = none.
uint8_t wornGift(uint8_t gifts);                           // tiara / sweatband / nightcap / chef hat bit

// ---- the wardrobe (fresh-days-and-wardrobe D1-D3) -------------------------------------------------
// One wearable per value. `WardrobeRec::worn` persists these numbers, so never renumber or insert:
// only append. Gift bit i (GIFT_BOW = bit 0 ...) is piece i + 1; milestone m (1..4) is piece 6 + m;
// idea piece k (1..6) is piece 10 + k.
enum class Piece : uint8_t {
  None = 0,
  Bow = 1, Star = 2, Tiara = 3, Sweatband = 4, Nightcap = 5, Chef = 6,            // party gifts (GIFT_*)
  FlowerCrown = 7, PartyHat = 8, RainbowBand = 9, GoldCrown = 10,                 // milestone days 14 / 30 / 50 / 100
  SunHat = 11, Beanie = 12, BunnyEars = 13, Headphones = 14, Feather = 15, CherryClip = 16   // one per 7 ideas
};
static constexpr uint8_t PIECE_COUNT = 16;            // pieces other than None
static_assert((uint8_t)Piece::CherryClip == PIECE_COUNT, "Piece values are saved (WardrobeRec::worn): append only");
static_assert(GIFT_BOW == 1 << ((uint8_t)Piece::Bow - 1) && GIFT_STAR == 1 << ((uint8_t)Piece::Star - 1) &&
              GIFT_TIARA == 1 << ((uint8_t)Piece::Tiara - 1) && GIFT_SWEATBAND == 1 << ((uint8_t)Piece::Sweatband - 1) &&
              GIFT_NIGHTCAP == 1 << ((uint8_t)Piece::Nightcap - 1) && GIFT_CHEF == 1 << ((uint8_t)Piece::Chef - 1),
              "gift bit i <-> piece i + 1");

static constexpr uint8_t WORN_AUTO    = 0;            // WardrobeRec::worn: the newest gift, as before the wardrobe
static constexpr uint8_t WORN_NOTHING = 0xFF;         // WardrobeRec::worn: the child chose "nothing"

static constexpr uint8_t MILESTONES      = 4;         // days 14 / 30 / 50 / 100
static constexpr uint8_t IDEAS_PER_PIECE = 7;
static constexpr uint8_t IDEA_PIECES_MAX = 6;         // ideas keep their happy reaction after the sixth piece

// One animal's wardrobe, saved under the NVS key "wardrobe" (io/wardrobe_save wraps an array of these;
// the record is saved verbatim, so its layout is the format). All zero = fresh = "as before the wardrobe":
// no milestone, nothing earned, newest gift worn. Field order leaves no padding.
struct WardrobeRec {
  uint8_t  milestone;           // highest milestone celebrated: 0 = none, 1..4 = day 14/30/50/100; only ever rises
  uint8_t  msPieces;            // milestone pieces owned: bit (m - 1) = milestone m's piece (low 4 bits)
  uint16_t ideasDone;           // ideas that came true (saturating)
  uint8_t  styleGifts;          // the other styles' accessories earned: GIFT_TIARA..GIFT_CHEF shifted down by 2 (low 4 bits)
  uint8_t  styleCount[4];       // grown-up care toward each style (sparkly, sporty, sleepyhead, foodie), saturating at its need
  uint8_t  worn;                // WORN_AUTO, a Piece (1..16) or WORN_NOTHING
};
static_assert(sizeof(WardrobeRec) == 10, "WardrobeRec is a saved layout (WardrobeSaveV1)");

// Milestone m (1..4) falls on this life day (14/30/50/100); 0 for m == 0 or out of range.
uint32_t milestoneDay(uint8_t m);
// The highest milestone reached on this life day: 0 for days < 14, then 1..4 at days 14, 30, 50, 100.
uint8_t  milestoneFor(uint32_t day);
Piece    milestonePiece(uint8_t m);                    // milestone m (1..4) -> FlowerCrown..GoldCrown, else None
// The msPieces bits earned by the milestones in (from, to] (a skip gives every skipped piece, as giftsEarned does).
uint8_t  milestonePiecesEarned(uint8_t from, uint8_t to);
// Idea pieces earned by `ideasDone` ideas: min(n / 7, 6); the k-th (1-based) is Piece::SunHat + k - 1, in that order.
uint8_t  ideaPieces(uint16_t ideasDone);
// A single gift bit (GIFT_*) as its Piece; None for 0 or anything that is not exactly one of the six bits.
Piece    giftPiece(uint8_t giftBit);

// Clamp every field of a loaded record (milestone <= 4, low 4 bits only, counts <= their need, worn valid or auto).
void sanitize(WardrobeRec& w);
// The pieces an animal owns, as a bitmask (bit p = Piece p; bit 0 unused): the gift bits, the milestone pieces and
// the idea pieces and the other styles' accessories (`styleGifts`).
uint32_t ownedMask(uint8_t gifts, const WardrobeRec& w);
// The owned pieces in Piece order, written to `out`; returns how many (at most PIECE_COUNT).
uint8_t  piecesOwned(uint8_t gifts, const WardrobeRec& w, Piece out[PIECE_COUNT]);
// The piece worn: WORN_NOTHING -> None; an owned choice -> that piece; WORN_AUTO, an unowned choice or an
// unknown value -> auto = the newest milestone piece, else the newest gift (exactly `wornGift` when there are
// no milestones). Idea pieces and `styleGifts` never win auto: a present puts them on through `worn` (newestGiven).
Piece    wornPiece(uint8_t gifts, const WardrobeRec& w);
// The piece a commit puts on: the newest of the pieces owned after but not before (the highest Piece value:
// milestone over gift, a later gift over an earlier one). None = the commit gave nothing new, and the caller
// MUST leave `worn` alone (writing 0 would turn a child's choice back into auto). Every party and present
// that gives a piece sets `worn` to this, so a child that chose "nothing" still sees the new piece.
Piece    newestGiven(uint8_t giftsBefore, uint8_t giftsAfter, const WardrobeRec& before, const WardrobeRec& after);

// ---- the other styles' accessories (fresh-days-and-wardrobe D10) ----------------------------------------
// The care a style's accessory needs from a grown-up: its style weighting reference (30 baths, 40 plays,
// 18 books or tuck-ins, 18 snacks); 0 for Style::None.
uint8_t practiceNeed(Style s);
// Count one care action toward another style's accessory, from the same care sites as noteCare. Only for a
// hatched grown-up with a settled style, never toward its own style, through the same CareCap (4 an hour per
// kind; noteCare refuses a grown-up before it touches the cap, so they never share a point). The count
// saturates at practiceNeed. Returns the accessory (Tiara / Sweatband / Nightcap / Chef) when this care brings
// its count to the need and its styleGifts bit is not set yet (the bit is then set), else None. `r` (its
// style and counters) is never changed. The caller saves `w` when a count moved.
Piece notePractice(WardrobeRec& w, CareCap& cap, const LifeRec& r, CareKind k, uint32_t nowMs);

// ---- stage-based care (D13) -----------------------------------------------------
// Rate on the decay and poop intervals: 256 = x1. Baby 384 (x1.5), kid 320 (x1.25), else 256.
uint16_t needRateQ8(Stage s);
struct NapPolicy { uint16_t awakeMin, napMin; };      // {0,0} = never naps
NapPolicy napPolicy(Stage s);                         // baby 90/20, kid 180/20, else none
// Hatch day is a home day (D11b): no school for an egg, while naming is pending,
// or for a baby on its first day.
bool schoolExempt(const LifeRec& r, uint32_t day);

// ---- rig proportions per stage (D8) -------------------------------------------------
struct StageProfile { float body, head, eyeBoost; };
StageProfile stageProfile(Stage s);                   // Egg/Grown = 1.0

}  // namespace life
