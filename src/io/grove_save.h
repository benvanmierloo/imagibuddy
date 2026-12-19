#pragma once
#include <stdint.h>
#include "../core/grove.h"

// Grove record (grove-and-rooms D13): NVS key "grove" in the "giraffe" namespace, with its own magic,
// version and dirty flags, apart from the "pet", "life" and "play" blobs. It holds the global
// powered-on minute counter (the no-clock day), the day clock that keeps the fed day from stepping
// back (core/grove.h dayNow), and one GroveState per registry slot (the star count, its day, good-care
// days, last credited day, pending reveal). The old four-star firmware's star bits are converted to the
// count at load (grove::upgradeLegacy); the layout stays v1.
//
// Written at once on an event (a star earned, a day scored, a reveal played: writeNow), before the
// device goes dark or restarts (flushIfDirty), and for the minute counter and day clock alone at most
// every 15 min (tick). A power cut loses at most 15 powered-on minutes, never a star or a credit.
// Read once at boot: absent -> every animal fresh; an unknown record -> fresh (no boot loop).
// Factory reset erases all NVS, so this key goes with it.
namespace grove_save {

void begin();                              // load (or fresh), convert legacy star bits, log "[grove] record ..." (main logs the animals)
grove::GroveState& rec(int slot);          // the slot's state: edit it, then writeNow()
uint32_t poweredOnMin();
void addMinutes(uint32_t minutes);         // the powered-on counter (loop's minute tick, dark gaps included)
// The grove day for the rules now (core dayNow on the record's clock): the calendar's grove day while the
// clock is known (localMinutes = local minutes since the epoch, dayStartMin = grove::dayStart(wake time),
// minutes after midnight), else the powered-on count from the last known day. Never steps back. The
// clock's anchor is saved lazily (tick).
uint16_t today(bool clockKnown, int64_t localMinutes, int dayStartMin);
// DEBUG_KEYS '&': move the grove day on by one for good, as if a day passed: the clock's last returned day + 1,
// saved at once. dayNow never returns less than that, whatever the clock says, so it never steps back and
// survives a restart; the real day only moves on again once the calendar (or the powered-on count) passes it.
// Call today() first, so the last day is current. Returns the new day.
#ifdef DEBUG_KEYS
uint16_t debugNextDay();
#endif
void writeNow();                           // persist at once (an event)
void flushIfDirty();                       // persist now if anything changed (before dark, before a restart)
void tick(uint32_t now);                   // the counter's throttled write (<= once / 15 min)
// One line: "[grove] <species> day=D stars=N good=G lvl=L reveal=R (starsDay S, credited C) (why)",
// N = today's star count only.
void log(int slot, uint16_t today, const char* why);

}  // namespace grove_save
