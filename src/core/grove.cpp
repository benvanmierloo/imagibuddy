#include "grove.h"
#include "meter.h"

namespace grove {

static_assert(LOW_NEED == METER_MID_BELOW, "a need counts below the HUD meter's green line");
static_assert(GOOD_DAY_STARS <= MAX_STARS, "a good day must fit the saved count");

static constexpr uint8_t LEGACY_MASK = 0x0F;   // the old firmware's four star bits

static uint8_t countOf(uint8_t stars) { return stars >> 4; }
static uint8_t withCount(uint8_t stars, uint8_t n) { return (uint8_t)((n << 4) | (stars & LEGACY_MASK)); }

bool score(GroveState& g, uint16_t today) {
  // starsDay > lastCredited also rules out the fresh state (both 0) and any day already credited.
  if (g.starsDay >= today) return false;
  if (g.starsDay <= g.lastCredited) return false;
  if (countOf(g.stars) < GOOD_DAY_STARS) return false;
  if (g.goodDays < DAY_MAX) g.goodDays++;
  g.lastCredited = g.starsDay;
  g.pendingReveal = 1;
  return true;
}

bool earn(GroveState& g, uint16_t today) {
  score(g, today);
  if (today > g.starsDay) {       // a later day: the old one was scored above, now start the new one
    g.stars = 0;
    g.starsDay = today;
  }                               // today <= starsDay: join the open day (never clear, never re-credit)
  const uint8_t n = countOf(g.stars);
  if (n >= MAX_STARS) return false;
  g.stars = withCount(g.stars, n + 1);
  return true;
}

uint8_t countToday(const GroveState& g, uint16_t today) {
  return today <= g.starsDay ? countOf(g.stars) : 0;
}

bool upgradeLegacy(GroveState& g) {
  uint8_t bits = g.stars & LEGACY_MASK;
  if (!bits) return false;
  uint8_t n = 0;
  for (; bits; bits >>= 1) n += bits & 1;
  uint8_t c = n >= 3 ? GOOD_DAY_STARS : n;
  if (countOf(g.stars) > c) c = countOf(g.stars);   // never drop a count already there
  g.stars = (uint8_t)(c << 4);
  return true;
}

bool counts(Care k, uint8_t needBefore, bool firstTuckTonight) {
  switch (k) {
    case CARE_MEAL: case CARE_DRINK: case CARE_PLAY: case CARE_BATH: return needBefore < LOW_NEED;
    case CARE_TUCK: return firstTuckTonight;
    default: return false;
  }
}

bool paced(const Pacing& p, Care k, uint32_t nowMs) {
  if (k >= CARE_KINDS || !(p.used & (1u << k))) return false;
  return (uint32_t)(nowMs - p.lastMs[k]) < PACE_MS;
}

void mark(Pacing& p, Care k, uint32_t nowMs) {
  if (k >= CARE_KINDS) return;
  p.lastMs[k] = nowMs;
  p.used |= (uint8_t)(1u << k);
}

static int minuteOfDay(int m) { m %= 1440; return m < 0 ? m + 1440 : m; }

bool bedStarCounts(int nowMin, int dayStartMin, int wakeMin) {
  const int now = minuteOfDay(nowMin), from = minuteOfDay(dayStartMin), to = minuteOfDay(wakeMin);
  if (from == to) return true;                              // no gap between the day change and the wake time
  const bool early = from < to ? (now >= from && now < to) : (now >= from || now < to);
  return !early;
}

uint8_t level(uint16_t goodDays) {
  if (goodDays >= 8) return 4;
  if (goodDays >= 5) return 3;
  if (goodDays >= 3) return 2;
  if (goodDays >= 1) return 1;
  return 0;
}

uint8_t flowers(uint16_t goodDays) {
  return goodDays < MAX_FLOWERS ? (uint8_t)goodDays : MAX_FLOWERS;
}

bool shows(Unlock u, uint16_t goodDays) {
  return u < UNLOCK_COUNT && level(goodDays) >= (uint8_t)u + 1;
}

Unlock newest(uint16_t goodDays) {
  switch (goodDays) {
    case 3: return UNLOCK_POND;
    case 5: return UNLOCK_SWING;
    case 8: return UNLOCK_TREEHOUSE;
    default: return UNLOCK_FLOWERS;
  }
}

int dayStart(int wakeMin) {
  return wakeMin < DAY_START_MIN ? wakeMin : DAY_START_MIN;
}

uint16_t groveDay(int64_t localMinutes, int dayStartMin) {
  const int64_t m = localMinutes - dayStartMin;
  int64_t d = m / 1440;
  if (m % 1440 < 0) d--;                                  // floor, for times before the epoch
  if (d < 1) return 1;
  if (d > DAY_MAX) return DAY_MAX;
  return (uint16_t)d;
}

uint16_t noClockDay(uint32_t poweredOnMin) {
  const uint32_t d = poweredOnMin / 1440 + 1;
  return d > DAY_MAX ? DAY_MAX : (uint16_t)d;
}

uint16_t dayNow(DayClock& c, uint32_t poweredOnMin, bool clockKnown, int64_t localMinutes, int dayStartMin) {
  uint32_t d;
  if (clockKnown) {
    d = groveDay(localMinutes, dayStartMin);
    if (d >= c.lastDay) {                                  // re-anchor (not on a calendar behind the last day)
      int64_t into = (localMinutes - dayStartMin) % 1440;
      if (into < 0) into += 1440;
      c.anchorDay  = (uint16_t)d;
      c.anchorMin  = poweredOnMin;
      c.anchorInto = (uint16_t)into;
    }
  } else if (c.anchorDay) {
    const uint32_t since = poweredOnMin >= c.anchorMin ? poweredOnMin - c.anchorMin : 0;
    d = c.anchorDay + (since + c.anchorInto) / 1440;
  } else {
    d = noClockDay(poweredOnMin);
  }
  if (d < c.lastDay) d = c.lastDay;
  if (d > DAY_MAX) d = DAY_MAX;
  if (d < 1) d = 1;
  c.lastDay = (uint16_t)d;
  return (uint16_t)d;
}

}  // namespace grove
