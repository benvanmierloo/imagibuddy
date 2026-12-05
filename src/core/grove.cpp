#include "grove.h"

namespace grove {

static uint8_t starCount(uint8_t stars) {
  stars &= STAR_MASK;
  uint8_t n = 0;
  for (; stars; stars >>= 1) n += stars & 1;
  return n;
}

bool score(GroveState& g, uint16_t today) {
  // starsDay > lastCredited also rules out the fresh state (both 0) and any day already credited.
  if (g.starsDay >= today) return false;
  if (g.starsDay <= g.lastCredited) return false;
  if (starCount(g.stars) < GOOD_DAY_STARS) return false;
  if (g.goodDays < DAY_MAX) g.goodDays++;
  g.lastCredited = g.starsDay;
  g.pendingReveal = 1;
  return true;
}

bool earn(GroveState& g, Star s, uint16_t today) {
  score(g, today);
  if (today > g.starsDay) {       // a later day: the old one was scored above, now start the new one
    g.stars = 0;
    g.starsDay = today;
  }                               // today <= starsDay: join the open day (never clear, never re-credit)
  const uint8_t bit = (uint8_t)s & STAR_MASK;
  const bool isNew = bit != 0 && (g.stars & bit) == 0;
  g.stars |= bit;
  return isNew;
}

uint8_t starsToday(const GroveState& g, uint16_t today) {
  return today <= g.starsDay ? (uint8_t)(g.stars & STAR_MASK) : 0;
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

uint16_t groveDay(int64_t localMinutes, int wakeMin) {
  const int64_t m = localMinutes - wakeMin;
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

uint16_t dayNow(DayClock& c, uint32_t poweredOnMin, bool clockKnown, int64_t localMinutes, int wakeMin) {
  uint32_t d;
  if (clockKnown) {
    d = groveDay(localMinutes, wakeMin);
    if (d >= c.lastDay) {                                  // re-anchor (not on a calendar behind the last day)
      int64_t into = (localMinutes - wakeMin) % 1440;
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
