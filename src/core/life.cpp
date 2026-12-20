#include "life.h"
#include "care.h"
#include <string.h>

namespace life {

Stage stageForDay(uint32_t day) {
  if (day < 1) day = 1;
  const uint32_t s = 1 + (day - 1) / DAYS_PER_STAGE;     // 1 baby .. 4 grown (7+ -> 4)
  return (Stage)(s > 4 ? 4 : s);
}

// Howard Hinnant's days_from_civil.
int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int64_t)doe - 719468;
}

static int64_t daysFromYmd(uint32_t ymd) {
  return daysFromCivil((int)(ymd / 10000), (int)(ymd / 100 % 100), (int)(ymd % 100));
}

uint32_t ymdFromEpoch(int64_t utc, int tzOffsetMin) {
  const int64_t local = utc + (int64_t)tzOffsetMin * 60;
  int64_t days = local / 86400;
  if (local % 86400 < 0) days--;                          // floor for pre-1970
  return care::ymdFromDays(days);
}

uint32_t dayNumber(uint32_t hatchYmd, uint32_t todayYmd) {
  const int64_t d = daysFromYmd(todayYmd) - daysFromYmd(hatchYmd);
  return d < 0 ? 1 : (uint32_t)(d + 1);
}

uint32_t clockDay(const LifeRec& r, int64_t nowUtc, int tzOffsetMin) {
  if (r.kind != (uint8_t)Kind::Hatched || r.hatchEpoch == 0 || nowUtc < care::CATCHUP_MIN_VALID_UTC) return 0;
  return dayNumber(ymdFromEpoch(r.hatchEpoch, tzOffsetMin), ymdFromEpoch(nowUtc, tzOffsetMin));
}

uint32_t effectiveDay(uint32_t clockDay_, uint32_t awakeMin) {
  const uint32_t a = 1 + awakeMin / 1440;
  return clockDay_ > a ? clockDay_ : a;
}

bool adoptClock(LifeRec& r, int64_t nowUtc) {
  if (r.kind != (uint8_t)Kind::Hatched || r.hatchEpoch != 0 || nowUtc < care::CATCHUP_MIN_VALID_UTC) return false;
  r.hatchEpoch = (uint32_t)(nowUtc - (int64_t)r.awakeMin * 60);
  return true;
}

uint32_t currentDay(const LifeRec& r, int64_t nowUtc, int tzOffsetMin) {
  return effectiveDay(clockDay(r, nowUtc, tzOffsetMin), r.awakeMin);
}

bool refresh(LifeRec& r, int64_t nowUtc, int tzOffsetMin) {
  if (r.kind != (uint8_t)Kind::Hatched) return false;
  adoptClock(r, nowUtc);
  const Stage s = stageForDay(currentDay(r, nowUtc, tzOffsetMin));
  if ((uint8_t)s <= r.stage) return false;               // never backwards
  r.stage = (uint8_t)s;
  if (s == Stage::Grown && r.style == (uint8_t)Style::None)
    r.style = (uint8_t)decideStyle(r.counters);          // frozen from here on
  return true;
}

void tickAwake(LifeRec& r) { if (r.awakeMin < 0xFFFF) r.awakeMin++; }

void clear(LifeRec& r, Kind k) {
  memset(&r, 0, sizeof(r));
  r.kind = (uint8_t)k;
}

bool named(const LifeRec& r) { return r.name[0] != 0; }

// ---- the name -------------------------------------------------------------------
// Decode one letter (1 or 2 byte UTF-8) at `s`; returns its byte width, or 0 when it isn't one.
static int decodeAt(const char* s, uint32_t& cp) {
  const uint8_t c = (uint8_t)s[0];
  if (c < 0x80) { cp = c; return 1; }
  if ((c >> 5) == 6 && ((uint8_t)s[1] & 0xC0) == 0x80) { cp = ((uint32_t)(c & 0x1F) << 6) | ((uint8_t)s[1] & 0x3F); return 2; }
  return 0;
}

static uint32_t letterCase(uint32_t cp, bool upper) {
  if (cp < 0x80) {
    if (upper && cp >= 'a' && cp <= 'z') return cp - 32;
    if (!upper && cp >= 'A' && cp <= 'Z') return cp + 32;
    return cp;
  }
  // Latin-1: the accented capitals are the small letters - 0x20 (U+00C0..U+00DE).
  if (upper && cp >= 0xE0 && cp <= 0xFE) return cp - 0x20;
  if (!upper && cp >= 0xC0 && cp <= 0xDE) return cp + 0x20;
  return cp;
}

bool nameLetter(uint32_t cp) {
  if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) return true;
  switch (letterCase(cp, false)) {
    case 0xE9: case 0xE8: case 0xEA: case 0xEB: case 0xE0: case 0xE7: case 0xEF: case 0xF6: case 0xFC: return true;
  }
  return false;
}

int nameLetters(const char* s) {
  int n = 0;
  while (s && *s) {
    uint32_t cp;
    const int w = decodeAt(s, cp);
    s += w ? w : 1;
    n++;
  }
  return n;
}

static void putCp(char* out, size_t& o, uint32_t cp) {
  if (cp < 0x80) out[o++] = (char)cp;
  else { out[o++] = (char)(0xC0 | (cp >> 6)); out[o++] = (char)(0x80 | (cp & 0x3F)); }
}

void nameFrom(char* buf, const char* src) {
  size_t o = 0;
  int n = 0;
  while (src && *src && n < NAME_MAX_LETTERS) {
    uint32_t cp;
    const int w = decodeAt(src, cp);
    src += w ? w : 1;
    if (!w || !nameLetter(cp)) continue;
    putCp(buf, o, letterCase(cp, n == 0));
    n++;
  }
  buf[o] = 0;
}

bool nameAppend(char* buf, const char* key) {
  uint32_t cp;
  const int w = key ? decodeAt(key, cp) : 0;
  if (!w || key[w] != 0 || !nameLetter(cp)) return false;
  if (nameLetters(buf) >= NAME_MAX_LETTERS) return false;
  const size_t len = strlen(buf);
  if (len + (size_t)w >= (size_t)NAME_BYTES) return false;
  memcpy(buf + len, key, (size_t)w + 1);
  char tmp[NAME_BYTES];
  nameFrom(tmp, buf);
  memcpy(buf, tmp, strlen(tmp) + 1);
  return true;
}

void nameBackspace(char* buf) {
  size_t len = strlen(buf);
  if (!len) return;
  len--;
  while (len > 0 && ((uint8_t)buf[len] & 0xC0) == 0x80) len--;   // back to the lead byte
  buf[len] = 0;
}

void setName(LifeRec& r, const char* src) { nameFrom(r.name, src); }

// Drop a truncated or invalid UTF-8 tail (and force the NUL).
static void fixName(char* n) {
  n[NAME_BYTES - 1] = 0;
  const size_t len = strlen(n);
  size_t i = 0;
  while (i < len) {
    const uint8_t c = (uint8_t)n[i];
    const size_t w = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
    bool ok = w != 0 && i + w <= len;
    for (size_t k = 1; ok && k < w; k++) ok = ((uint8_t)n[i + k] & 0xC0) == 0x80;
    if (!ok) { n[i] = 0; return; }
    i += w;
  }
}

void sanitize(LifeRec& r) {
  if (r.kind > (uint8_t)Kind::Hatched) clear(r, Kind::Unstarted);
  if (r.stage > (uint8_t)Stage::Grown) r.stage = (uint8_t)Stage::Grown;
  if (r.kind == (uint8_t)Kind::Hatched) {
    if (r.stage < (uint8_t)Stage::Baby) r.stage = (uint8_t)Stage::Baby;
  } else {
    r.stage = 0;
  }
  if (r.celebrated > r.stage) r.celebrated = r.stage;
  if (r.warmth > 100) r.warmth = 100;
  if (r.tapPts > r.warmth) r.tapPts = r.warmth;
  if (r.style > (uint8_t)Style::Foodie) r.style = (uint8_t)Style::None;
  r.gifts &= 0x3F;
  fixName(r.name);
}

bool eggStep(LifeRec& r, uint32_t& remMs, uint32_t elapsedMs, uint8_t taps) {
  if (r.kind != (uint8_t)Kind::Egg) return false;
  remMs = remMs >= EGG_TAP_GAP_MS || elapsedMs >= EGG_TAP_GAP_MS - remMs ? EGG_TAP_GAP_MS   // a pause banks
                                                                         : remMs + elapsedMs;  // at most one tap
  const uint32_t counted = taps && remMs >= EGG_TAP_GAP_MS ? 1 : 0;                  // so one tap per call at most
  remMs -= counted * EGG_TAP_GAP_MS;
  const uint32_t tp = counted * EGG_TAP_PTS;
  const uint32_t t = (uint32_t)r.tapPts + tp;
  r.tapPts = t > 100 ? 100 : (uint8_t)t;
  const uint32_t w = (uint32_t)r.warmth + tp;
  r.warmth = w > 100 ? 100 : (uint8_t)w;
  return r.warmth >= 100;
}

uint8_t crackLevel(uint8_t w) { return w >= 90 ? 3 : w >= 66 ? 2 : w >= 33 ? 1 : 0; }

void hatch(LifeRec& r, int64_t nowUtc) {
  clear(r, Kind::Hatched);                               // a fresh life: counters 0, no name
  r.stage = r.celebrated = (uint8_t)Stage::Baby;
  r.warmth = 100;
  r.hatchEpoch = nowUtc >= care::CATCHUP_MIN_VALID_UTC ? (uint32_t)nowUtc : 0;
}

// Normalising references: the expected count for six days of balanced care (D10).
static const uint16_t REF[4] = {30, 40, 18, 18};

Style decideStyle(const uint16_t c[4]) {
  int best = 0;
  uint32_t bestScore = (uint32_t)c[0] * 256 / REF[0];
  for (int i = 1; i < 4; i++) {
    const uint32_t s = (uint32_t)c[i] * 256 / REF[i];
    if (s > bestScore) { best = i; bestScore = s; }      // strict > keeps the tie order
  }
  return (Style)(best + 1);                              // all zero -> sparkly
}

uint8_t styleGift(Style s) {
  switch (s) {
    case Style::Sparkly:    return GIFT_TIARA;
    case Style::Sporty:     return GIFT_SWEATBAND;
    case Style::Sleepyhead: return GIFT_NIGHTCAP;
    case Style::Foodie:     return GIFT_CHEF;
    case Style::None:       break;
  }
  return 0;
}

Style flourishStyle(const LifeRec& r) {
  if (r.kind != (uint8_t)Kind::Hatched) return Style::None;
  if (r.stage == (uint8_t)Stage::Grown) return (Style)r.style;
  if (r.stage == (uint8_t)Stage::Teen) return decideStyle(r.counters);   // computed live: no cache, no save field (D4)
  return Style::None;
}

uint16_t flourishEveryMin(Stage s) {
  switch (s) {
    case Stage::Grown: return 4;
    case Stage::Teen:  return 8;
    default:           return 0;
  }
}

// The style counter a care kind feeds: 0 sparkly (a bath), 1 sporty (play), 2 sleepyhead (a book or a
// tuck-in), 3 foodie (a snack). Shared by the style (noteCare) and the grown-up practice (notePractice).
static int careIndex(CareKind k) {
  switch (k) {
    case CareKind::Clean:  return 0;
    case CareKind::Play:   return 1;
    case CareKind::Read:
    case CareKind::TuckIn: return 2;
    case CareKind::Snack:  return 3;
  }
  return 0;
}

// Take one point from counter i's hour window (a new window after an hour); false when it is used up.
static bool capTake(CareCap& cap, int i, uint32_t nowMs) {
  if (!cap.started[i] || nowMs - cap.winStartMs[i] >= 3600000u) {
    cap.started[i] = true; cap.winStartMs[i] = nowMs; cap.pts[i] = 0;
  }
  if (cap.pts[i] >= CARE_CAP_PER_HOUR) return false;
  cap.pts[i]++;
  return true;
}

bool noteCare(LifeRec& r, CareCap& cap, CareKind k, uint32_t nowMs) {
  if (r.kind != (uint8_t)Kind::Hatched) return false;
  if (r.stage < (uint8_t)Stage::Baby || r.stage > (uint8_t)Stage::Teen) return false;
  const int i = careIndex(k);
  if (!capTake(cap, i, nowMs)) return false;
  if (r.counters[i] < 0xFFFF) r.counters[i]++;
  return true;
}

uint8_t practiceNeed(Style s) {
  return s >= Style::Sparkly && s <= Style::Foodie ? (uint8_t)REF[(uint8_t)s - 1] : 0;
}

Piece notePractice(WardrobeRec& w, CareCap& cap, const LifeRec& r, CareKind k, uint32_t nowMs) {
  // Only a hatched grown-up with its style settled. noteCare refuses a grown-up before it touches the cap,
  // and this refuses everything younger before it does, so sharing one CareCap never counts a care twice.
  if (r.kind != (uint8_t)Kind::Hatched || r.stage != (uint8_t)Stage::Grown) return Piece::None;
  if (r.style < (uint8_t)Style::Sparkly || r.style > (uint8_t)Style::Foodie) return Piece::None;
  const int i = careIndex(k);
  if (i == r.style - 1) return Piece::None;               // its own style's accessory comes from the party only
  if (!capTake(cap, i, nowMs)) return Piece::None;
  if (w.styleCount[i] < REF[i]) w.styleCount[i]++;       // saturates at the need
  const uint8_t bit = (uint8_t)(1u << i);
  if (w.styleCount[i] < REF[i] || (w.styleGifts & bit)) return Piece::None;
  w.styleGifts |= bit;                                     // reached (or already at) the need, not owned yet
  return (Piece)((uint8_t)Piece::Tiara + i);
}

uint16_t needRateQ8(Stage s) {
  switch (s) {
    case Stage::Baby: return 384;
    case Stage::Kid:  return 320;
    default:          return 256;
  }
}

NapPolicy napPolicy(Stage s) {
  switch (s) {
    case Stage::Baby: return {90, 20};
    case Stage::Kid:  return {180, 20};
    default:          return {0, 0};
  }
}

bool schoolExempt(const LifeRec& r, uint32_t day) {
  if (r.kind != (uint8_t)Kind::Hatched) return true;     // egg (or not started)
  if (!named(r)) return true;                            // naming pending
  return r.stage == (uint8_t)Stage::Baby && day <= 1;
}

uint8_t giftsEarned(uint8_t celebrated, uint8_t stage, uint8_t style) {
  uint8_t g = 0;
  for (uint8_t s = celebrated + 1; s <= stage; s++) {
    if (s == (uint8_t)Stage::Kid) g |= GIFT_BOW;
    else if (s == (uint8_t)Stage::Teen) g |= GIFT_STAR;
    else if (s == (uint8_t)Stage::Grown) g |= styleGift((Style)style);
  }
  return g;
}

uint8_t wornGift(uint8_t gifts) {
  for (uint8_t b = GIFT_CHEF; b; b >>= 1)
    if (gifts & b) return b;
  return 0;
}

// ---- the wardrobe (fresh-days-and-wardrobe D1-D3) -------------------------------------------------

static const uint16_t MILESTONE_DAYS[MILESTONES] = {14, 30, 50, 100};
static constexpr uint8_t GIFT_ALL = 0x3F;                 // the six gift bits
static constexpr uint8_t MS_ALL   = 0x0F;                 // the four milestone bits

uint32_t milestoneDay(uint8_t m) { return m >= 1 && m <= MILESTONES ? MILESTONE_DAYS[m - 1] : 0; }

uint8_t milestoneFor(uint32_t day) {
  uint8_t m = 0;
  while (m < MILESTONES && day >= MILESTONE_DAYS[m]) m++;
  return m;
}

Piece milestonePiece(uint8_t m) { return m >= 1 && m <= MILESTONES ? (Piece)((uint8_t)Piece::FlowerCrown + m - 1) : Piece::None; }

uint8_t milestonePiecesEarned(uint8_t from, uint8_t to) {
  if (to > MILESTONES) to = MILESTONES;
  uint8_t bits = 0;
  for (uint8_t m = from; m < to; m++) bits |= (uint8_t)(1u << m);        // milestone m + 1 is bit m
  return bits;
}

uint8_t ideaPieces(uint16_t ideasDone) {
  const uint16_t n = ideasDone / IDEAS_PER_PIECE;
  return n < IDEA_PIECES_MAX ? (uint8_t)n : IDEA_PIECES_MAX;
}

Piece giftPiece(uint8_t giftBit) {
  for (uint8_t i = 0; i < 6; i++)
    if (giftBit == (1u << i)) return (Piece)(i + 1);
  return Piece::None;
}

void sanitize(WardrobeRec& w) {
  if (w.milestone > MILESTONES) w.milestone = MILESTONES;
  w.msPieces &= MS_ALL;
  w.styleGifts &= 0x0F;
  for (int i = 0; i < 4; i++)
    if (w.styleCount[i] > REF[i]) w.styleCount[i] = (uint8_t)REF[i];
  if (w.worn > PIECE_COUNT && w.worn != WORN_NOTHING) w.worn = WORN_AUTO;
}

uint32_t ownedMask(uint8_t gifts, const WardrobeRec& w) {
  const uint32_t ideas = ideaPieces(w.ideasDone);
  return ((uint32_t)(gifts & GIFT_ALL) << 1)                                  // gift bit i -> piece i + 1
       | ((uint32_t)(w.msPieces & MS_ALL) << ((uint8_t)Piece::FlowerCrown))   // milestone bit m-1 -> piece 6 + m
       | (((1u << ideas) - 1u) << (uint8_t)Piece::SunHat)                     // the first `ideas` idea pieces
       | ((uint32_t)(w.styleGifts & 0x0F) << (uint8_t)Piece::Tiara);          // style bit i -> Tiara + i (D10)
}

uint8_t piecesOwned(uint8_t gifts, const WardrobeRec& w, Piece out[PIECE_COUNT]) {
  const uint32_t own = ownedMask(gifts, w);
  uint8_t n = 0;
  for (uint8_t p = 1; p <= PIECE_COUNT; p++)
    if (own >> p & 1u) out[n++] = (Piece)p;
  return n;
}

Piece wornPiece(uint8_t gifts, const WardrobeRec& w) {
  if (w.worn == WORN_NOTHING) return Piece::None;
  if (w.worn >= 1 && w.worn <= PIECE_COUNT && (ownedMask(gifts, w) >> w.worn & 1u)) return (Piece)w.worn;
  // Auto reads only the milestone and gift bits: idea pieces and the other styles' accessories never win it.
  for (uint8_t m = MILESTONES; m >= 1; m--)
    if (w.msPieces & (1u << (m - 1))) return milestonePiece(m);
  return giftPiece(wornGift(gifts & GIFT_ALL));
}

Piece newestGiven(uint8_t giftsBefore, uint8_t giftsAfter, const WardrobeRec& before, const WardrobeRec& after) {
  const uint32_t added = ownedMask(giftsAfter, after) & ~ownedMask(giftsBefore, before);
  for (uint8_t p = PIECE_COUNT; p >= 1; p--)
    if (added >> p & 1u) return (Piece)p;
  return Piece::None;
}

StageProfile stageProfile(Stage s) {
  switch (s) {
    case Stage::Baby: return {0.45f, 0.62f, 1.15f};
    case Stage::Kid:  return {0.70f, 0.70f, 1.08f};
    case Stage::Teen: return {0.85f, 0.85f, 1.04f};
    default:          return {1.f, 1.f, 1.f};
  }
}

}  // namespace life
