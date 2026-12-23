#pragma once
#include <stdint.h>

// Pure schedule + catch-up math for the care rules (kind-care-rules D5).
// Hardware-free: no Arduino includes, native-tested. main keeps ONE Schedule
// (s_schedule) and passes it to every call, so first-time-setup can override it
// at runtime without signature changes.
namespace care {

static constexpr uint32_t CATCHUP_CAP_MS       = 14400000;  // 4 h of world time, max per boot
static constexpr uint32_t CATCHUP_MAX_DAYS     = 14;        // stop walking a gap after this many days
static constexpr int64_t  CATCHUP_MIN_VALID_UTC = 1735689600; // 2025-01-01: older last-seen = unknown
static constexpr uint32_t SCHOOL_SLOWDOWN      = 4;         // school time counts 1/4
static constexpr uint32_t CATCHUP_MSG_MIN_MS   = 900000;    // real gap >= 15 min => "I napped while you were gone!"
static constexpr uint32_t CATCHUP_MSG_SHOW_MS  = 5000;      // how long that message shows
static constexpr uint32_t HEARTBEAT_SAVE_MS    = 300000;    // keep last-seen <= 5 min stale while the clock is known
static constexpr uint32_t NO_CLOCK_NAP_MS      = 7200000;   // clock unknown: nap after 2 h untouched

static constexpr int MAX_BREAKS = 22;           // school-holiday ranges: 6 typed (setup_rules::MAX_BREAKS) + 16 found (core/holidays)
struct DateRange { uint32_t from, to; };        // local dates yyyymmdd, inclusive; 0 = unused

struct Schedule {
  uint8_t  schoolDays;          // weekday bitmask, Sun = bit 0: which days are school days
  uint16_t schoolStartMin[7];   // per weekday, indexed by wday (Sun = 0): minutes after local midnight
  uint16_t schoolEndMin[7];     // per weekday, exclusive. A day with end <= start has no school window.
                                // Ignored on a day whose schoolDays bit is clear.
  uint16_t bedtimeMin;          // night starts
  uint16_t wakeMin;             // night ends (exclusive); may wrap past midnight
  uint8_t  birthdayMonth, birthdayDay;
  DateRange breaks[MAX_BREAKS];  // school holidays: no school all day (all 0 in defaultSchedule())
};

Schedule defaultSchedule();     // built from include/care_config.h

// ymd = local date yyyymmdd (0 = unknown: no break applies), wday 0 = Sunday
// (struct tm convention), minuteOfDay 0..1439, local time. False inside a break.
bool inSchool(const Schedule& s, uint32_t ymd, int wday, int minuteOfDay);
bool inBreak(const Schedule& s, uint32_t ymd);

// Days since 1970-01-01 -> yyyymmdd (proleptic Gregorian).
uint32_t ymdFromDays(int64_t days);
bool inNight(const Schedule& s, int minuteOfDay);   // bedtime..wake, wraps midnight

// World time the pet would have lived through between lastSeenUtc and nowUtc:
// night counts 0, school 1/4, other time 1. Capped at CATCHUP_CAP_MS (and at
// CATCHUP_MAX_DAYS of walking). 0 when lastSeen is unknown (0), before 2025,
// or not before now. tzOffsetMin = local - UTC in minutes.
uint32_t catchUpWorldMs(const Schedule& s, int64_t lastSeenUtc, int64_t nowUtc, int tzOffsetMin);

// Morning appetite at boot (need-pacing D3): true when a wake time (the end of the night window,
// local minute wakeMin) lies in (lastSeenUtc, nowUtc]. False when lastSeen is unknown (0, before
// 2025, like catchUpWorldMs), when now <= lastSeen, or with no night (bedtime == wake). No loop:
// the first wake after lastSeen falls on its local day or the next, so any gap is O(1).
// tzOffsetMin = local - UTC in minutes, ONE fixed offset (like catchUpWorldMs).
bool wakeBetween(const Schedule& s, int64_t lastSeenUtc, int64_t nowUtc, int tzOffsetMin);

// The next schedule edge strictly after nowUtc (UTC seconds): bedtime and wake time (every day), and
// on a school day (schoolDays bit set and not inBreak, same rules as inSchool) that day's own school
// start and school end. A school day whose own window is empty (end <= start) has no school edges;
// bedtime and wake still count. Used to arm the dark device's timer wake (power-saving D7), so the
// care flags never change inside a sleep. tzOffsetMin = local - UTC in minutes, ONE fixed offset for the
// whole search (like catchUpWorldMs; main re-reads it after every wake, so a DST change only
// shifts an edge computed across it until the next wake). Looks up to 15 local days ahead;
// returns 0 when there is no edge (bedtime == wake and no school day with a window in range).
int64_t nextEdgeUtc(const Schedule& s, int64_t nowUtc, int tzOffsetMin);

// The nightly time check (power-saving D8): the UTC of the next check moment that is not yet
// done. The check is at local minute checkMin of each night (bedtime..wake); a night counts as
// done when lastCheckUtc (the last check's UTC, 0 = never) lies at or after that night's
// bedtime, so a clock that NTP stepped back a little never repeats it. Due now when the result
// is <= nowUtc (still due until the wake time: a postponed check runs at the next chance that
// night, else is skipped). 0 = never: no night, or checkMin outside the night window. ONE
// fixed tzOffsetMin, like nextEdgeUtc.
int64_t timeCheckUtc(const Schedule& s, int checkMin, int64_t nowUtc, int tzOffsetMin, int64_t lastCheckUtc);

// The clock retry (a boot whose Wi-Fi/NTP failed and has no kept clock): how long after the boot
// the next quiet restart may ask again, by the number of retries already made since power-on
// (0 = this is the first): 1 h, 2 h, 4 h, then every 8 h. Never 0, never shorter than the one
// before, so a router that is gone for good costs at most three dark restarts a day.
static constexpr uint32_t CLOCK_RETRY_FIRST_MS = 3600000;   // 1 h
static constexpr uint32_t CLOCK_RETRY_MAX_MS   = 28800000;  // 8 h
uint32_t clockRetryDelayMs(uint32_t retriesDone, uint32_t firstMs = CLOCK_RETRY_FIRST_MS);

// Body width for a weight (visible-weight D2): 0.85 at 10, exactly 1.0f from 18 to 22 (so the rig
// keeps its plain blit), 1.25 at 40, linear between, clamped outside 10..40.
float bodyWidth(uint8_t weight);

}  // namespace care
