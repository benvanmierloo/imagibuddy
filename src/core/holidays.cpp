#include "holidays.h"
#include "life.h"
#include "setup_rules.h"
#include <stdio.h>
#include <string.h>

namespace holidays {

namespace {

using care::DateRange;

int64_t days(uint32_t ymd) { return life::daysFromCivil((int)(ymd / 10000), (int)(ymd / 100 % 100), (int)(ymd % 100)); }

bool capital(char c) { return c >= 'A' && c <= 'Z'; }
bool digit(char c) { return c >= '0' && c <= '9'; }
bool overlap(const DateRange& a, const DateRange& b) { return a.from <= b.to && b.from <= a.to; }

// "2026-12-21" and nothing after it but `end`.
bool date(const char* p, char end, uint32_t& ymd) {
  uint32_t v = 0;
  for (int i = 0; i < 10; i++) {
    if (i == 4 || i == 7) { if (p[i] != '-') return false; }
    else if (digit(p[i])) v = v * 10 + (uint32_t)(p[i] - '0');
    else return false;
  }
  ymd = v;
  return p[10] == end && setup_rules::validYmd(v);
}

bool usable(const DateRange& r) {
  return setup_rules::validYmd(r.from) && setup_rules::validYmd(r.to) && r.from <= r.to && days(r.to) - days(r.from) < LINE_DAYS_MAX;
}

bool validRegion(const Record& r) {
  if (!capital(r.country[0]) || !capital(r.country[1]) || r.country[2] || r.kind > (uint8_t)Kind::Subdivision) return false;
  const size_t n = strnlen(r.code, sizeof(r.code));
  if (n == sizeof(r.code) || strncmp(r.code, r.country, 2) != 0) return false;
  if (r.kind == (uint8_t)Kind::Country) return n == 2;
  if (n < 4 || r.code[2] != '-') return false;
  for (const char* p = r.code + 3; *p; p++)
    if (!capital(*p) && !digit(*p) && !(*p >= 'a' && *p <= 'z') && *p != '-' && !((uint8_t)*p & 0x80)) return false;
  return true;
}

}  // namespace

bool valid(const Record& r) {
  if (!validRegion(r) || r.count > FOUND_MAX) return false;
  for (int i = 0; i < r.count; i++) {      // (joined ranges may be longer than one line's)
    const DateRange& d = r.found[i];
    if (!setup_rules::validYmd(d.from) || !setup_rules::validYmd(d.to) || d.from > d.to || (i && d.from <= r.found[i - 1].to)) return false;
  }
  return true;
}

bool sameRegion(const Record& a, const Record& b) {
  return a.kind == b.kind && strcmp(a.country, b.country) == 0 && strcmp(a.code, b.code) == 0;
}

int add(DateRange* list, int n, int max, DateRange r) {
  int k = 0;
  for (int i = 0; i < n; i++) {            // take out those it overlaps
    if (overlap(list[i], r)) {
      if (list[i].from < r.from) r.from = list[i].from;
      if (list[i].to > r.to) r.to = list[i].to;
    } else list[k++] = list[i];
  }
  int at = 0;
  while (at < k && list[at].from < r.from) at++;
  if (at == max) return k;                 // full, and this is the latest
  if (k == max) k--;
  for (int i = k; i > at; i--) list[i] = list[i - 1];
  list[at] = r;
  return k + 1;
}

void merge(care::Schedule& s, const Record& r) {
  int typed = 0;
  while (typed < care::MAX_BREAKS && s.breaks[typed].from) typed++;
  int n = typed;
  for (int i = 0; i < r.count && n < care::MAX_BREAKS; i++) {
    bool free = true;
    for (int k = 0; k < typed; k++) free = free && !overlap(s.breaks[k], r.found[i]);
    if (free) s.breaks[n++] = r.found[i];
  }
}

bool Parser::field() {
  buf_[len_ < (int)sizeof(buf_) ? len_ : (int)sizeof(buf_) - 1] = 0;
  const bool whole = len_ < (int)sizeof(buf_);
  len_ = 0;
  const int c = col_++;
  if (!cols_) {
    static const char* const HEAD[] = {"Id", "StartDate", "EndDate"};
    return c > 2 || (whole && strcmp(buf_, HEAD[c]) == 0);
  }
  if (c == 1) return whole && date(buf_, 0, row_.from);
  if (c == 2) return whole && date(buf_, 0, row_.to);
  return true;
}

bool Parser::line() {
  if (!any_) return true;                  // an empty line
  if (!field()) return false;
  const int cols = col_;
  col_ = 0;
  any_ = false;
  if (!cols_) { cols_ = cols; return cols > 2; }
  if (cols != cols_ || !usable(row_)) return false;
  n_ = add(list_, n_, FOUND_MAX, row_);
  return true;
}

bool Parser::feed(char c) {
  if (bad_ || ++bytes_ > BODY_MAX) { bad_ = true; return false; }
  if (c == '"') { quoted_ = !quoted_; any_ = true; }          // ("" in quotes: off and on again)
  else if (quoted_) { if (len_ < (int)sizeof(buf_)) buf_[len_++] = c; }
  else if (c == '\n') bad_ = !line();
  else if (c == ',') { any_ = true; bad_ = !field(); }
  else if (c != '\r') { any_ = true; if (len_ < (int)sizeof(buf_)) buf_[len_++] = c; }
  return !bad_;
}

bool Parser::finish(Record& r) {
  if (!bad_) bad_ = quoted_ || !line() || !cols_;             // the service's last line has no line break
  if (bad_ || !n_) return false;
  r.count = (uint8_t)n_;
  memset(r.found, 0, sizeof(r.found));
  memcpy(r.found, list_, (size_t)n_ * sizeof(DateRange));
  return true;
}

bool address(const Record& r, const char* base, uint32_t today, char* out, int size) {
  char code[3 * sizeof(r.code)];
  char* w = code;
  for (const char* p = r.code; *p; p++) {
    if ((uint8_t)*p & 0x80) w += snprintf(w, 4, "%%%02X", (unsigned)(uint8_t)*p);
    else *w++ = *p;
  }
  *w = 0;
  const uint32_t to = care::ymdFromDays(days(today) + DAYS_AHEAD);
  const char* key = r.kind == (uint8_t)Kind::Group ? "&groupCode=" : r.kind == (uint8_t)Kind::Subdivision ? "&subdivisionCode=" : "";
  const int n = snprintf(out, (size_t)size, "%s?countryIsoCode=%s%s%s&validFrom=%04u-%02u-%02u&validTo=%04u-%02u-%02u&languageIsoCode=EN",
                         base, r.country, key, *key ? code : "", (unsigned)(today / 10000), (unsigned)(today / 100 % 100), (unsigned)(today % 100),
                         (unsigned)(to / 10000), (unsigned)(to / 100 % 100), (unsigned)(to % 100));
  return n > 0 && n < size;
}

Action parse(const char* region, const char* dates, const Record& stored, Record& out) {
  if (!region) return Action::Keep;
  if (!*region) return Action::Clear;
  Record r = {};
  const char* k = strchr(region, '|');
  if (!k || k - region != 2 || !k[1] || k[2] != '|') return Action::Bad;
  memcpy(r.country, region, 2);
  r.kind = k[1] == 'C' ? (uint8_t)Kind::Country : k[1] == 'G' ? (uint8_t)Kind::Group : k[1] == 'S' ? (uint8_t)Kind::Subdivision : 0xFF;
  if (strlen(k + 3) >= sizeof(r.code)) return Action::Bad;
  strcpy(r.code, k + 3);
  if (!validRegion(r)) return Action::Bad;
  const bool same = stored.country[0] && sameRegion(r, stored);

  int n = 0;
  bool ok = dates && *dates && strlen(dates) <= 4096;
  for (const char* p = dates; ok && *p;) {
    DateRange d;
    ok = strnlen(p, 21) == 21 && date(p, '/', d.from) && (date(p + 11, ',', d.to) || date(p + 11, 0, d.to)) && usable(d);
    if (!ok) break;
    n = add(r.found, n, FOUND_MAX, d);
    p += p[21] ? 22 : 21;
  }
  if (ok) r.count = (uint8_t)n;
  else if (same) r = stored;               // what is known stays
  else memset(r.found, 0, sizeof(r.found));
  out = r;
  return same ? Action::Same : Action::New;
}

}  // namespace holidays
