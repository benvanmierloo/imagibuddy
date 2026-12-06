#pragma once
#include <stdint.h>

// Pure grove rules (grove-and-rooms D12, grove-steady-care D1-D5): the daily care-star count, which
// care counts and its hourly pacing, the good-care day, its once-only credit, and the levels it
// unlocks. Hardware-free (no Arduino/LVGL includes), native-tested. main/io pass plain numbers: a day
// number from groveDay() or noClockDay(), and one GroveState per animal (saved by io/grove_save, D13).
//
// Day numbers. A day is a uint16 where 0 means "never": groveDay() and noClockDay() never return 0,
// so a real day is never mistaken for the empty state (see GroveState).
//
// Only ever grows: nothing in here decrements goodDays, and a day number that steps back can
// never take progress away or credit a day twice. The cost is that the open day stays open until
// `today` passes starsDay: after calendar days (~20000) a boot without network time yields small
// no-clock days, so no new day starts until the clock returns. So the caller (io/grove_save) feeds
// dayNow(), which never steps back across its two sources (score/earn alone cannot tell them apart).
namespace grove {

static constexpr uint8_t  GOOD_DAY_STARS = 6;       // stars that make a good-care day (the one knob, D-Risks)
static constexpr uint8_t  MAX_STARS      = 15;      // the count saturates here (the upper nibble of `stars`)
static constexpr uint8_t  MAX_FLOWERS    = 8;
static constexpr uint8_t  MAX_LEVEL      = 4;
static constexpr uint16_t DAY_MAX        = 65535;

// One animal's grove. POD, saved verbatim (NVS: array of 8, one per species).
//
// All-zero is the "fresh" state: no stars, no good days, nothing credited, no reveal pending.
// starsDay == 0 means "no stars were ever recorded" and lastCredited == 0 means "no day was ever
// credited". Because real days start at 1, `starsDay > lastCredited` is false for a fresh record,
// so it can never credit, whatever `stars` holds.
struct GroveState {
  uint16_t goodDays;      // good-care days credited so far (saturating, never decreases)
  uint16_t starsDay;      // the day `stars` belongs to (0 = none yet)
  uint16_t lastCredited;  // the last day that added a good day (0 = none yet); each day credits once
  uint8_t  stars;         // upper nibble: the star count on starsDay (0..15); lower nibble: only ever the
                          // old firmware's star bits, converted at load by upgradeLegacy()
  uint8_t  pendingReveal; // 1 = a credit happened and the reveal has not played yet
};
static_assert(sizeof(GroveState) == 8, "GroveState is a saved layout (grove NVS record, array of 8)");

// Credit `starsDay` as a good-care day when it is over (starsDay < today), had at least
// GOOD_DAY_STARS stars and was not credited before (starsDay > lastCredited). On credit: goodDays++
// (saturating), lastCredited = starsDay, pendingReveal = 1, and true is returned. Otherwise nothing
// changes and false is returned, so any number of repeated calls (reboots, activations, wake edges)
// credit a day exactly once. It leaves `stars` alone: the old day's count stays until earn() starts a
// new day (countToday() hides it in the meantime). Only the count is read, never the legacy bits.
bool score(GroveState& g, uint16_t today);

// A star on `today`: score() the old day first, so no star is lost to the reset; when `today` is a
// later day, start it at 0; then count++ (saturating at MAX_STARS). True when the count went up (the
// pop), false only when it was already at MAX_STARS (the day is long since good; nothing to show).
// Whether a care earns a star at all is the caller's: counts() and paced() first (D4).
// A `today` before starsDay (the clock stepped back, or the day start moved) is treated as
// starsDay: the star joins the day already open, nothing is cleared, and nothing can be
// credited twice (lastCredited still guards the day).
bool earn(GroveState& g, uint16_t today);

// The stars earned on `today`: 0 when the stored count is from an earlier day. A `today` before
// starsDay counts as starsDay, like earn(). For the Grove's star bar and the log.
uint8_t countToday(const GroveState& g, uint16_t today);

// A record saved by the old four-star firmware (star bits in the low nibble): n = the bits set;
// the count becomes GOOD_DAY_STARS when n >= 3 (an open day that was good stays good, and is still
// credited once by lastCredited), else n; the low nibble is cleared. The count never drops: a record
// with both nibbles set (old firmware after a rollback keeps the upper one) keeps the larger count.
// Does nothing when the low nibble is 0, so it is idempotent. True when it changed `g`.
// io/grove_save runs it on every slot at load.
bool upgradeLegacy(GroveState& g);

// --- Which care counts (D2) and its pacing (D3) ---

// The kinds of care that can earn a star. Snacks, books and medicine are not among them.
enum Care : uint8_t { CARE_MEAL, CARE_DRINK, CARE_PLAY, CARE_BATH, CARE_TUCK, CARE_KINDS };

// A need below this was not green on the HUD meter (= core/meter.h METER_MID_BELOW, asserted in
// grove.cpp): yellow or red.
static constexpr uint8_t LOW_NEED = 60;

// Whether a care meets a need: for a meal, drink, play or bath, the meter it fills (Hunger, Thirst,
// Fun, Hygiene) was below LOW_NEED just before the care (needBefore); for a tuck-in, it is the first
// of the night (firstTuckTonight; needBefore is ignored). An unknown kind never counts.
bool counts(Care k, uint8_t needBefore, bool firstTuckTonight);

// One star per kind of care each hour, per animal, in RAM (one per slot, like life::CareCap; a
// restart starts the hour over). lastMs is millis() of the kind's last star, `used` has bit k set once
// kind k earned a star, so ms 0 is a real time and an all-zero Pacing paces nothing.
static constexpr uint32_t PACE_MS = 60UL * 60 * 1000;
struct Pacing {
  uint32_t lastMs[CARE_KINDS];
  uint8_t  used;
};
// True when kind k earned a star less than PACE_MS ago (nowMs - lastMs, unsigned, so it is safe
// across millis() wrapping; a kind idle for more than ~49 days can read as paced for one hour).
bool paced(const Pacing& p, Care k, uint32_t nowMs);
// Kind k earned a star at nowMs. Call it only after earn() returned true, never for a care that did
// not count or was paced, or the hour would keep sliding forward.
void mark(Pacing& p, Care k, uint32_t nowMs);

// Whether a tuck-in may earn a star at nowMin (minutes after midnight, local): false from the day
// change to the wake time ([dayStartMin, wakeMin), 03:00-07:00 by default), so an early-morning tuck-in
// cannot count for the day that just began; true otherwise, and always when the two are equal. Only
// meaningful while the clock is known. All three are minutes after midnight (taken mod 1440).
bool bedStarCounts(int nowMin, int dayStartMin, int wakeMin);

// 0..4: 0 below 1 good day, 1 at >= 1 (flowers), 2 at >= 3 (pond), 3 at >= 5 (swing), 4 at >= 8 (treehouse).
uint8_t level(uint16_t goodDays);
// min(goodDays, 8): one flower per good day.
uint8_t flowers(uint16_t goodDays);

// The four things a grove shows (D9), in the order they arrive. ui/grove draws them, the reveal names them.
enum Unlock : uint8_t { UNLOCK_FLOWERS, UNLOCK_POND, UNLOCK_SWING, UNLOCK_TREEHOUSE, UNLOCK_COUNT };
// Whether `u` shows at `goodDays` (flowers from 1, pond from 3, swing from 5, treehouse from 8).
bool shows(Unlock u, uint16_t goodDays);
// The newest unlock a reveal names at `goodDays` (D13): the pond at exactly 3, the swing at 5, the
// treehouse at 8, else the flowers (a day that added only a flower, or nothing new past 8).
Unlock newest(uint16_t goodDays);

// The day change, in minutes after midnight, for the care rules' wake time (D5): 03:00, or the wake
// time when that is earlier. An evening and the hours after midnight share one day; breakfast always
// starts the new one.
static constexpr int DAY_START_MIN = 3 * 60;
int dayStart(int wakeMin);

// The grove day for a local clock: the calendar day number (days since 1970-01-01) of (local time -
// day start). localMinutes is minutes since the Unix epoch in local time (UTC seconds + UTC offset,
// over 60); dayStartMin is dayStart(wake time), in minutes after midnight. Floor division, so negative
// values round down. Clamped to 1..65535 (never 0).
uint16_t groveDay(int64_t localMinutes, int dayStartMin);

// The grove day with no network time: 24 h of powered-on time, counted from 1 (poweredOnMin / 1440 + 1),
// so the first day is 1, not the "never" 0. poweredOnMin is the global counter in the grove record.
uint16_t noClockDay(uint32_t poweredOnMin);

// The day the save layer feeds the rules: one number that never steps back across its two sources
// (the calendar's groveDay, ~20000, and the powered-on counter). Saved in the grove record.
//
// While the clock is known, each call anchors the counter to the calendar: the grove day, the
// counter's value and how far into that grove day it is. While the clock is unknown, the day is the
// anchor day plus whole days of powered-on time since the grove day began (so a device that stays on
// rolls over near the day start, as with a clock); before any clock was ever seen it is noClockDay().
// When the clock returns, calendar days resume (they are never behind a powered-on count, which only
// runs while the device is on). Whatever the sources say, the result is never below the last day
// returned (a day start moved later, a clock stepped back): the open day just stays open.
struct DayClock {
  uint32_t anchorMin;    // poweredOnMin when the clock was last known
  uint16_t anchorDay;    // the grove day then (0 = the clock was never known)
  uint16_t anchorInto;   // minutes into that grove day then (0..1439)
  uint16_t lastDay;      // the last day returned (0 = none yet)
  uint16_t pad;
};
static_assert(sizeof(DayClock) == 12, "DayClock is a saved layout (grove NVS record)");

// localMinutes and dayStartMin as for groveDay(); ignored while !clockKnown. Never 0, saturates at DAY_MAX.
uint16_t dayNow(DayClock& c, uint32_t poweredOnMin, bool clockKnown, int64_t localMinutes, int dayStartMin);

}  // namespace grove
