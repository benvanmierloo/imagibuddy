#pragma once
#include <stdint.h>

// Pure grove rules (grove-and-rooms D12): the four daily care stars, the good-care day, its
// once-only credit, and the levels it unlocks. Hardware-free (no Arduino/LVGL includes),
// native-tested. main/io pass plain numbers: a day number from groveDay() or noClockDay(), and
// one GroveState per animal (saved by io/grove_save, design D13).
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

enum Star : uint8_t { STAR_TUMMY = 1, STAR_FUN = 2, STAR_CLEAN = 4, STAR_BED = 8 };
static constexpr uint8_t STAR_MASK = 0x0F;   // the four star bits; anything above is ignored

static constexpr uint8_t  GOOD_DAY_STARS = 3;       // stars that make a good-care day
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
  uint8_t  stars;         // STAR_* bits earned on starsDay
  uint8_t  pendingReveal; // 1 = a credit happened and the reveal has not played yet
};
static_assert(sizeof(GroveState) == 8, "GroveState is a saved layout (grove NVS record, array of 8)");

// Credit `starsDay` as a good-care day when it is over (starsDay < today), had at least three
// stars and was not credited before (starsDay > lastCredited). On credit: goodDays++ (saturating),
// lastCredited = starsDay, pendingReveal = 1, and true is returned. Otherwise nothing changes and
// false is returned, so any number of repeated calls (reboots, activations, wake edges) credit a
// day exactly once. It leaves `stars` alone: the old day's stars stay until earn() starts a new day
// (starsToday() hides them in the meantime).
bool score(GroveState& g, uint16_t today);

// A care action on `today`: score() the old day first, so no star is lost to the reset; when
// `today` is a later day, clear the stars and start it; then set the star. True when the star was
// not already set for this day (the pop), false for a repeat.
// A `today` before starsDay (the clock stepped back, or the wake time moved) is treated as
// starsDay: the star joins the day already open, nothing is cleared, and nothing can be
// credited twice (lastCredited still guards the day).
bool earn(GroveState& g, Star s, uint16_t today);

// The stars that belong to `today`, as STAR_* bits: 0 when the stored stars are from an earlier day.
// A `today` before starsDay counts as starsDay, like earn(). For the Grove's star bar.
uint8_t starsToday(const GroveState& g, uint16_t today);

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

// The grove day for a local clock: the calendar day number (days since 1970-01-01) of (local time - wake time). localMinutes is minutes since the Unix epoch in local time
// (UTC seconds + UTC offset, over 60); wakeMin is the care rules' wake time in minutes after
// midnight. An evening, the night after it and the hours before the next wake time share one day.
// Floor division, so negative values round down. Clamped to 1..65535 (never 0).
uint16_t groveDay(int64_t localMinutes, int wakeMin);

// The grove day with no network time: 24 h of powered-on time, counted from 1 (poweredOnMin / 1440 + 1),
// so the first day is 1, not the "never" 0. poweredOnMin is the global counter in the grove record.
uint16_t noClockDay(uint32_t poweredOnMin);

// The day the save layer feeds the rules: one number that never steps back across its two sources
// (the calendar's groveDay, ~20000, and the powered-on counter). Saved in the grove record.
//
// While the clock is known, each call anchors the counter to the calendar: the grove day, the
// counter's value and how far into that grove day it is. While the clock is unknown, the day is the
// anchor day plus whole days of powered-on time since the grove day began (so a device that stays on
// rolls over near the wake time, as with a clock); before any clock was ever seen it is noClockDay().
// When the clock returns, calendar days resume (they are never behind a powered-on count, which only
// runs while the device is on). Whatever the sources say, the result is never below the last day
// returned (a wake time moved later, a clock stepped back): the open day just stays open.
struct DayClock {
  uint32_t anchorMin;    // poweredOnMin when the clock was last known
  uint16_t anchorDay;    // the grove day then (0 = the clock was never known)
  uint16_t anchorInto;   // minutes into that grove day then (0..1439)
  uint16_t lastDay;      // the last day returned (0 = none yet)
  uint16_t pad;
};
static_assert(sizeof(DayClock) == 12, "DayClock is a saved layout (grove NVS record)");

// localMinutes and wakeMin as for groveDay(); ignored while !clockKnown. Never 0, saturates at DAY_MAX.
uint16_t dayNow(DayClock& c, uint32_t poweredOnMin, bool clockKnown, int64_t localMinutes, int wakeMin);

}  // namespace grove
