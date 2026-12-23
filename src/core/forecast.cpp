#include "forecast.h"
#include <string.h>

namespace forecast {

namespace {

// A decimal number up to `end` (a comma, or the line's end), in tenths, rounded towards zero past them. No sign but a
// minus, no exponent, no spaces: whatever else stands there makes the answer unusable.
bool number(const char*& p, char end, bool whole, int64_t& tenths) {
  const bool neg = *p == '-';
  if (neg) p++;
  int64_t v = 0;
  int digits = 0;
  for (; *p >= '0' && *p <= '9'; p++) { if (++digits > 11) return false; v = v * 10 + (*p - '0'); }
  if (!digits) return false;
  v *= 10;
  if (*p == '.') {
    if (whole) return false;
    p++;
    if (*p < '0' || *p > '9') return false;
    v += *p - '0';
    while (*p >= '0' && *p <= '9') p++;
  }
  if (*p != end) return false;
  if (end) p++;
  tenths = neg ? -v : v;
  return true;
}

int64_t floorDiv(int64_t a, int64_t b) { return a / b - (a % b < 0); }

// The hour's index, -1 = not covered.
int indexOf(const Forecast& f, int64_t utc) {
  const int64_t i = floorDiv(utc, 3600) - (int64_t)f.firstHour;
  return f.count && i >= 0 && i < f.count ? (int)i : -1;
}
Sky skyAt(const Forecast& f, int i) { return (Sky)(f.sky[i] & ~WINDY); }

}  // namespace

Sky skyOf(int c) {
  if (c == 0 || c == 1) return Sky::Clear;
  if (c == 2) return Sky::Few;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82) || (c >= 95 && c <= 99)) return Sky::Rain;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return Sky::Snow;
  return Sky::Overcast;          // 3, fog (45, 48), and whatever the service may add
}

bool valid(const Forecast& f) {
  if (f.count < HOURS_MIN || f.count > HOURS_MAX) return false;
  for (int i = 0; i < f.count; i++) if ((f.sky[i] & ~WINDY) > (uint8_t)Sky::Snow) return false;
  return true;
}

bool covers(const Forecast& f, int64_t utc) { return indexOf(f, utc) >= 0; }

bool Parser::line() {
  if (len_ && buf_[len_ - 1] == '\r') len_--;
  buf_[len_] = 0;
  const int len = len_;
  len_ = 0;
  if (!rows_) { rows_ = strncmp(buf_, "time,weather_code", 17) == 0; return true; }   // the position's block comes first
  if (!len) return true;                                                              // (a last empty line)
  const char* p = buf_;
  int64_t t, code, temp, gust;
  if (!number(p, ',', true, t) || !number(p, ',', true, code) || !number(p, ',', false, temp) || !number(p, 0, false, gust)) return false;
  t /= 10; code /= 10;
  if (t <= 0 || t % 3600 || t / 3600 > UINT32_MAX || f_.count == HOURS_MAX) return false;
  if (code < 0 || code > 99 || temp < -900 || temp > 700 || gust < 0) return false;
  if (!f_.count) f_.firstHour = (uint32_t)(t / 3600);
  else if (t / 3600 != (int64_t)f_.firstHour + f_.count) return false;                 // a gap, or out of order
  f_.sky[f_.count] = (uint8_t)skyOf((int)code) | (gust >= WINDY_KMH * 10 ? WINDY : 0);
  f_.temp[f_.count] = (int8_t)floorDiv(temp + 5, 10);
  f_.count++;
  return true;
}

bool Parser::feed(char c) {
  if (bad_) return false;
  if (c == '\n') bad_ = !line();
  else if (len_ == (int)sizeof(buf_) - 1) bad_ = true;     // no line of the answer is this long
  else buf_[len_++] = c;
  return !bad_;
}

bool Parser::finish(int16_t lat10, int16_t lon10, Forecast& out) {
  if (!bad_ && len_) bad_ = !line();                       // the last line without its end
  if (bad_ || f_.count < HOURS_MIN) return false;
  f_.lat10 = lat10;
  f_.lon10 = lon10;
  out = f_;
  return true;
}

Look look(const Forecast& f, int64_t utc, int tzMin, int dayStartMin, bool night, bool sunUp) {
  Look l = {};
  const int i = indexOf(f, utc);
  if (i < 0) return l;
  l.covered = true;
  l.sky = skyAt(f, i);
  l.windy = f.sky[i] & WINDY;
  const bool wet = l.sky == Sky::Rain || l.sky == Sky::Snow;
  const bool afterRain = i > 0 && skyAt(f, i - 1) == Sky::Rain;
  l.rainbow = sunUp && afterRain && (l.sky == Sky::Clear || l.sky == Sky::Few);
  if (night) return l;
  l.falling = wet;
  l.blowing = l.windy && !wet;
  const int64_t local = utc + tzMin * 60, start = floorDiv(local - dayStartMin * 60, 86400) * 86400 + dayStartMin * 60 - tzMin * 60;
  for (int k = i; k >= 0 && ((int64_t)f.firstHour + k + 1) * 3600 > start && !l.pile; k--) l.pile = skyAt(f, k) == Sky::Snow;
  l.puddle = !l.pile && (l.sky == Sky::Rain || afterRain);
  return l;
}

bool dayMax(Forecast& f, int64_t utc, int tzMin, uint16_t groveDay, int& maxC, bool& changed) {
  changed = false;
  const int i = indexOf(f, utc);
  if (i < 0) return false;
  if (f.maxDay != groveDay) {
    const int64_t midnight = (floorDiv(utc + tzMin * 60, 86400) + 1) * 86400 - tzMin * 60;
    int8_t m = f.temp[i];
    for (int k = i + 1; k < f.count && ((int64_t)f.firstHour + k) * 3600 < midnight; k++) if (f.temp[k] > m) m = f.temp[k];
    f.maxDay = groveDay;
    f.dayMax = m;
    changed = true;
  }
  maxC = f.dayMax;
  return true;
}

bool snowTomorrow(const Forecast& f, int64_t utc, int tzMin, int wakeMin, int bedMin) {
  if (indexOf(f, utc) < 0) return false;
  const int64_t midnight = (floorDiv(utc + tzMin * 60, 86400) + 1) * 86400 - tzMin * 60;
  for (int k = 0; k < f.count; k++) {
    const int64_t t = ((int64_t)f.firstHour + k) * 3600 - midnight;      // this hour's start in the next day
    if (t + 3600 > wakeMin * 60 && t < bedMin * 60 && skyAt(f, k) == Sky::Snow) return true;
  }
  return false;
}

Thought thought(const ThoughtIn& in) {
  const int toBed = (in.bedMin - in.nowMin + 1440) % 1440;
  if (in.snowTomorrow && !in.snowTold && toBed > 0 && toBed <= EVENING_MIN) return Thought::Snow;
  if (!in.hatTurn || !in.hasMax) return Thought::None;
  if (in.maxC <= COLD_C && in.beanie) return Thought::Beanie;
  if (in.maxC >= HOT_C && in.sunHat) return Thought::SunHat;
  return Thought::None;
}

bool fromLetters(const char* s, int64_t utc, int8_t tempC, int16_t lat10, int16_t lon10, Forecast& out) {
  static const char L[] = "CFORS";
  const size_t n = strlen(s);
  if (!n) return false;
  Forecast f = {};
  f.firstHour = (uint32_t)floorDiv(utc, 3600);
  f.lat10 = lat10; f.lon10 = lon10;
  for (f.count = 0; f.count < HOURS_MAX; f.count++) {
    const char c = s[f.count % n];
    const char* p = strchr(L, c);
    if (c != 'W' && !p) return false;
    f.sky[f.count] = c == 'W' ? (uint8_t)Sky::Few | WINDY : (uint8_t)(p - L);
    f.temp[f.count] = tempC;
  }
  out = f;
  return true;
}

}  // namespace forecast
