#include "place.h"
#include "font_range.h"
#include <string.h>

namespace place {

namespace {

// The next character; 0 at the end, -1 for broken UTF-8 (also an overlong form or a surrogate).
int32_t next(const char*& p) {
  const uint8_t c = (uint8_t)*p;
  if (!c) return 0;
  p++;
  if (c < 0x80) return c;
  const int more = c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0;
  if (!more) return -1;
  int32_t v = c & (0x3F >> more);
  for (int i = 0; i < more; i++, p++) {
    if (((uint8_t)*p & 0xC0) != 0x80) return -1;
    v = v << 6 | (*p & 0x3F);
  }
  if ((more == 2 && v < 0x800) || (more == 3 && v < 0x10000) || v > 0x10FFFF || (v >= 0xD800 && v < 0xE000)) return -1;
  return v;
}

// Characters in a text without control characters; -1 = not such a text.
int length(const char* p) {
  int n = 0;
  for (int32_t c; (c = next(p)) != 0; n++) if (c < 0x20 || (c >= 0x7F && c < 0xA0)) return -1;
  return n;
}

// One part up to a '|' or the end, into `out`. False when it doesn't fit.
bool part(const char*& p, char* out, size_t size) {
  const size_t n = strcspn(p, "|");
  if (n >= size) return false;
  memcpy(out, p, n);
  out[n] = 0;
  p += n;
  return true;
}
bool bar(const char*& p) { return *p == '|' ? (p++, true) : false; }

// "-3.7", "51.05": hundredths. At most two decimals, as the page sends them.
bool degrees(const char* s, int max, int16_t& out) {
  const bool neg = *s == '-';
  if (neg) s++;
  int v = 0, digits = 0;
  for (; *s >= '0' && *s <= '9'; s++) { if (++digits > 3) return false; v = v * 10 + (*s - '0'); }
  if (!digits) return false;
  int dec = 0;
  if (*s == '.') {
    s++;
    for (; *s >= '0' && *s <= '9'; s++) { if (++dec > 2) return false; v = v * 10 + (*s - '0'); }
    if (!dec) return false;
  }
  for (; dec < 2; dec++) v *= 10;
  if (*s || v > max * 100) return false;
  out = (int16_t)(neg ? -v : v);
  return true;
}

}  // namespace

int tenths(int h) { const int v = h + 5; return v / 10 - (v % 10 < 0); }

bool valid(const Place& p) {
  const auto ended = [](const char* s, size_t n) { return memchr(s, 0, n) != nullptr; };
  if (!ended(p.country, sizeof(p.country)) || !ended(p.name, sizeof(p.name)) || !ended(p.region, sizeof(p.region)) ||
      !ended(p.postcode, sizeof(p.postcode))) return false;
  if (strlen(p.country) != 2 || p.country[0] < 'A' || p.country[0] > 'Z' || p.country[1] < 'A' || p.country[1] > 'Z') return false;
  const int n = length(p.name);
  return n >= 1 && n <= NAME_CHARS && length(p.region) >= 0 && length(p.postcode) >= 0 &&
         p.lat100 >= -9000 && p.lat100 <= 9000 && p.lon100 >= -18000 && p.lon100 <= 18000;
}

Action parse(const char* s, const Place& stored, Place& out) {
  if (!s) return Action::Keep;
  if (!*s) return Action::Clear;
  Place p = {};
  char lat[9], lon[9];
  if (!part(s, p.country, sizeof(p.country)) || !bar(s) || !part(s, p.name, sizeof(p.name)) || !bar(s) ||
      !part(s, p.region, sizeof(p.region)) || !bar(s) || !part(s, p.postcode, sizeof(p.postcode)) || !bar(s) ||
      !part(s, lat, sizeof(lat)) || !bar(s) || !part(s, lon, sizeof(lon)) || *s ||
      !degrees(lat, 90, p.lat100) || !degrees(lon, 180, p.lon100) || !valid(p)) return Action::Bad;
  out = p;
  return memcmp(&p, &stored, sizeof(p)) == 0 ? Action::Same : Action::New;     // (both zero-filled before their texts)
}

bool drawable(const char* s) {
  for (int32_t c; (c = next(s)) != 0;) {
    bool in = false;
    for (const FontRange& r : FONT_RANGE_LIST) in |= c >= 0 && (uint32_t)c >= r.lo && (uint32_t)c <= r.hi;
    if (!in) return false;
  }
  return true;
}

}  // namespace place
