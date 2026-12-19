#include "grove_save.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "../species/registry.h"

namespace {
  const int      MAX_SP      = 8;           // same fixed capacity as the care, life and play blobs
  const uint8_t  GROVE_MAGIC = 0x47;        // 'G'
  const uint8_t  GROVE_VER   = 1;
  const uint32_t LAZY_MS     = 15UL * 60 * 1000;   // the minute counter and day clock: at most every 15 min

  struct GroveSaveV1 {
    uint8_t magic;
    uint8_t ver;
    uint8_t pad[2];
    uint32_t poweredOnMin;                  // global powered-on minutes (dark minutes count: the device is on)
    grove::DayClock clock;                  // the fed day's anchor + last day (never steps back)
    grove::GroveState sp[MAX_SP];           // by registry slot (append-only)
  };
  static_assert(sizeof(GroveSaveV1) == 84, "grove v1 blob is 84 bytes");

  Preferences prefs;
  GroveSaveV1 s_rec;
  bool        s_lazy = false;               // only the counter / day clock (or a legacy conversion) changed (throttled)
  uint32_t    s_last = 0;                   // millis() of the last write

  void fresh() {
    memset(&s_rec, 0, sizeof(s_rec));
    s_rec.magic = GROVE_MAGIC;
    s_rec.ver   = GROVE_VER;
  }
}

void grove_save::begin() {
  prefs.begin("giraffe", false);            // same namespace as save / play_save (separate handle)
  // Dispatch on stored size + magic + version. A future version upgrades field by field here (as
  // play_save's v1 -> v2); anything unknown starts fresh. A fresh record is written at the first event.
  const size_t len = prefs.getBytesLength("grove");
  GroveSaveV1 buf;
  if (len == sizeof(buf) && prefs.getBytes("grove", &buf, sizeof(buf)) == sizeof(buf) &&
      buf.magic == GROVE_MAGIC && buf.ver == GROVE_VER) {
    s_rec = buf;
  } else {
    if (len) Serial.printf("[grove] unknown record (len %u) -> fresh\n", (unsigned)len);
    else Serial.println("[grove] no record -> fresh");
    fresh();
  }
  // grove-steady-care D1: a record written by the four-star firmware holds star bits in the low nibble
  // of `stars`; convert them to the count once (idempotent) and save it at the next write.
  for (int i = 0; i < MAX_SP; i++) {
    const uint8_t was = s_rec.sp[i].stars;
    if (grove::upgradeLegacy(s_rec.sp[i])) {
      Serial.printf("[grove] slot %d: old star bits 0x%X -> %u stars\n", i, (unsigned)was, (unsigned)(s_rec.sp[i].stars >> 4));
      s_lazy = true;
    }
  }
  s_last = millis();
  Serial.printf("[grove] record v%u: powered-on %lu min, clock anchor day %u (+%u min at %lu), last day %u\n",
                (unsigned)s_rec.ver, (unsigned long)s_rec.poweredOnMin, (unsigned)s_rec.clock.anchorDay,
                (unsigned)s_rec.clock.anchorInto, (unsigned long)s_rec.clock.anchorMin, (unsigned)s_rec.clock.lastDay);
}

grove::GroveState& grove_save::rec(int slot) { return s_rec.sp[(slot >= 0 && slot < MAX_SP) ? slot : 0]; }

uint32_t grove_save::poweredOnMin() { return s_rec.poweredOnMin; }

void grove_save::addMinutes(uint32_t minutes) {
  if (!minutes) return;
  s_rec.poweredOnMin = s_rec.poweredOnMin > 0xFFFFFFFFUL - minutes ? 0xFFFFFFFFUL : s_rec.poweredOnMin + minutes;
  s_lazy = true;
}

uint16_t grove_save::today(bool clockKnown, int64_t localMinutes, int dayStartMin) {
  const grove::DayClock before = s_rec.clock;
  const uint16_t d = grove::dayNow(s_rec.clock, s_rec.poweredOnMin, clockKnown, localMinutes, dayStartMin);
  if (memcmp(&before, &s_rec.clock, sizeof(before)) != 0) s_lazy = true;
  return d;
}

#ifdef DEBUG_KEYS
uint16_t grove_save::debugNextDay() {
  if (s_rec.clock.lastDay < grove::DAY_MAX) s_rec.clock.lastDay++;
  writeNow();
  return s_rec.clock.lastDay;
}
#endif

void grove_save::writeNow() {
  prefs.putBytes("grove", &s_rec, sizeof(s_rec));
  s_lazy = false;
  s_last = millis();
}

void grove_save::flushIfDirty() {
  if (s_lazy) writeNow();
}

void grove_save::tick(uint32_t now) {
  if (s_lazy && now - s_last >= LAZY_MS) writeNow();
}

void grove_save::log(int slot, uint16_t today, const char* why) {
  const grove::GroveState& g = rec(slot);
  Serial.printf("[grove] %s day=%u stars=%u good=%u lvl=%u reveal=%u (starsDay %u, credited %u) (%s)\n",
                slot < speciesCount() ? speciesAt(slot).name : "-", (unsigned)today,
                (unsigned)grove::countToday(g, today), (unsigned)g.goodDays, (unsigned)grove::level(g.goodDays),
                (unsigned)g.pendingReveal, (unsigned)g.starsDay, (unsigned)g.lastCredited, why);
}
