#include "setup_rules.h"
#include <stdlib.h>
#include <string.h>
#include "../setup/sky_cities.h"

namespace setup_rules {

SetupValues emptyValues() {
  SetupValues v;
  memset(&v, 0, sizeof(v));
  v.lat100 = BRUSSELS_LAT100;
  v.lon100 = BRUSSELS_LON100;
  v.schoolDays = UNSET_DAYS;
  for (int d = 0; d < 7; d++) v.schoolStartMin[d] = v.schoolEndMin[d] = UNSET_MIN;
  v.bedMin = v.wakeMin = UNSET_MIN;
  return v;
}

SetupValues upgradeV1(const SetupValuesV1& o) {
  SetupValues v;
  memset(&v, 0, sizeof(v));                                // no uninitialised padding in the stored blob
  v.lang = o.lang;
  memcpy(v.childName, o.childName, sizeof(v.childName));
  v.birthMonth = o.birthMonth;
  v.birthDay = o.birthDay;
  v.birthYear = o.birthYear;
  memcpy(v.ssid, o.ssid, sizeof(v.ssid));
  memcpy(v.pass, o.pass, sizeof(v.pass));
  memcpy(v.tzIana, o.tzIana, sizeof(v.tzIana));
  memcpy(v.tzPosix, o.tzPosix, sizeof(v.tzPosix));
  v.lat100 = o.lat100;
  v.lon100 = o.lon100;
  v.schoolDays = o.schoolDays;
  v.pad = o.pad;
  for (int d = 0; d < 7; d++) { v.schoolStartMin[d] = o.schoolStartMin; v.schoolEndMin[d] = o.schoolEndMin; }
  v.bedMin = o.bedMin;
  v.wakeMin = o.wakeMin;
  memcpy(v.breaks, o.breaks, sizeof(v.breaks));
  return v;
}
static_assert(sizeof(SetupValues::childName) == sizeof(SetupValuesV1::childName) &&
              sizeof(SetupValues::ssid) == sizeof(SetupValuesV1::ssid) &&
              sizeof(SetupValues::pass) == sizeof(SetupValuesV1::pass) &&
              sizeof(SetupValues::tzIana) == sizeof(SetupValuesV1::tzIana) &&
              sizeof(SetupValues::tzPosix) == sizeof(SetupValuesV1::tzPosix) &&
              sizeof(SetupValues::breaks) == sizeof(SetupValuesV1::breaks), "upgradeV1 copies whole arrays");

namespace {
bool nameAscii(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == ' ' || c == '-' || c == '\'';
}
}  // namespace

bool cleanName(const char* in, char* out, size_t outSize) {
  if (!in || !out || outSize == 0) return false;
  out[0] = 0;
  while (*in == ' ') in++;                                 // trim leading spaces
  char buf[64];                                            // trimmed copy, checked against outSize at the end
  size_t o = 0;
  int cps = 0;
  const unsigned char* p = (const unsigned char*)in;
  while (*p) {
    const unsigned char c = p[0];
    char enc[3];
    size_t n;
    if (c < 0x80) {
      if (!nameAscii(c)) return false;
      enc[0] = (char)c; n = 1; p += 1;
    } else if (c == 0xC3 && (p[1] & 0xC0) == 0x80) {       // U+00C0..U+00FF
      const unsigned cp = 0xC0 | (p[1] & 0x3F);
      if (cp == 0xD7 || cp == 0xF7) return false;          // × and ÷
      enc[0] = (char)p[0]; enc[1] = (char)p[1]; n = 2; p += 2;
    } else if (c == 0xE2 && p[1] == 0x80 && p[2] == 0x99) {  // U+2019 (phones' smart apostrophe)
      enc[0] = '\''; n = 1; p += 3;
    } else {
      return false;                                        // anything else (emoji, other scripts, bad UTF-8)
    }
    if (o + n >= sizeof(buf)) return false;                // runaway input
    memcpy(buf + o, enc, n);
    o += n;
    cps++;
  }
  while (o > 0 && buf[o - 1] == ' ') { o--; cps--; }       // trim trailing spaces
  if (cps < 1 || cps > NAME_MAX_CP || o >= outSize) return false;
  memcpy(out, buf, o);
  out[o] = 0;
  return true;
}

bool validName(const char* utf8) {
  char tmp[sizeof(SetupValues::childName)];
  return cleanName(utf8, tmp, sizeof(tmp));
}

const char* nameError(const char* utf8) {
  char tmp[sizeof(SetupValues::childName)];
  if (cleanName(utf8, tmp, sizeof(tmp))) return nullptr;
  const char* p = utf8 ? utf8 : "";
  while (*p == ' ') p++;
  if (!*p) return "required";
  char big[64];                                            // same letters, no length limit: only the length is wrong?
  int cps = 0;
  for (const unsigned char* q = (const unsigned char*)p; *q; q++) if ((*q & 0xC0) != 0x80) cps++;
  if (cps > NAME_MAX_CP && strlen(p) < sizeof(big)) {
    // Re-check the first NAME_MAX_CP code points: if they pass, the name is just too long.
    size_t o = 0; int n = 0;
    for (const unsigned char* q = (const unsigned char*)p; *q && o + 1 < sizeof(big); q++) {
      if ((*q & 0xC0) != 0x80 && ++n > NAME_MAX_CP) break;
      big[o++] = (char)*q;
    }
    big[o] = 0;
    if (cleanName(big, tmp, sizeof(tmp))) return "length";
  }
  return "letters";
}

bool validDate(int y, int m, int d) {
  if (y < 1900 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
  static const int DIM[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  return d <= DIM[m - 1] + (m == 2 && leap ? 1 : 0);
}

bool validYmd(uint32_t ymd) { return validDate((int)(ymd / 10000), (int)(ymd / 100 % 100), (int)(ymd % 100)); }

care::Schedule schedule(const SetupValues& v) {
  care::Schedule s = care::defaultSchedule();
  if (v.schoolDays != UNSET_DAYS) s.schoolDays = v.schoolDays & 0x7F;
  for (int d = 0; d < 7; d++) {                            // per weekday (D4): the pair, or both compiled
    const uint16_t start = v.schoolStartMin[d], end = v.schoolEndMin[d];
    if (start != UNSET_MIN && end != UNSET_MIN && start < end && end <= 1440) {
      s.schoolStartMin[d] = start;
      s.schoolEndMin[d] = end;
    }
  }
  const uint16_t bed  = v.bedMin  != UNSET_MIN ? v.bedMin  : s.bedtimeMin;
  const uint16_t wake = v.wakeMin != UNSET_MIN ? v.wakeMin : s.wakeMin;
  if (bed < 1440 && wake < 1440 && bed != wake) { s.bedtimeMin = bed; s.wakeMin = wake; }
  if (v.birthMonth && validDate(v.birthYear ? v.birthYear : 2000, v.birthMonth, v.birthDay)) {
    s.birthdayMonth = v.birthMonth;
    s.birthdayDay = v.birthDay;
  }
  int n = 0;
  for (int i = 0; i < MAX_BREAKS; i++) {
    const care::DateRange r = v.breaks[i];
    if (r.from && validYmd(r.from) && validYmd(r.to) && r.from <= r.to) s.breaks[n++] = r;
  }
  return s;
}

bool birthday(const SetupValues& v, uint8_t& month, uint8_t& day) {
  const care::Schedule s = schedule(v);   // the stored date when valid, else the compiled default
  month = s.birthdayMonth;
  day = s.birthdayDay;
  if (month >= 1 && month <= 12 && validDate(2000, month, day)) return true;   // (2000: 29 Feb counts)
  month = day = 0;
  return false;
}

const char* greetingName(const SetupValues& v) { return validName(v.childName) ? v.childName : ""; }

namespace {
bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isDigit(char c) { return c >= '0' && c <= '9'; }

bool tzName(const char*& p) {                            // >= 3 letters, or <...> (letters, digits, +, -)
  if (*p == '<') {
    const char* q = p + 1;
    int n = 0;
    while (*q && *q != '>') { if (!isAlpha(*q) && !isDigit(*q) && *q != '+' && *q != '-') return false; q++; n++; }
    if (*q != '>' || n < 3) return false;
    p = q + 1;
    return true;
  }
  int n = 0;
  while (isAlpha(*p)) { p++; n++; }
  return n >= 3;
}

bool tzNum(const char*& p, int maxV) {                   // 1-3 digits, <= maxV
  if (!isDigit(*p)) return false;
  int v = 0, n = 0;
  while (isDigit(*p) && n < 3) { v = v * 10 + (*p - '0'); p++; n++; }
  return !isDigit(*p) && v <= maxV;
}

bool tzTime(const char*& p, int maxH) {                  // [+-]h[:mm[:ss]]
  if (*p == '+' || *p == '-') p++;
  if (!tzNum(p, maxH)) return false;
  for (int i = 0; i < 2 && *p == ':'; i++) { p++; if (!tzNum(p, 59)) return false; }
  return true;
}

bool tzRule(const char*& p) {                            // ,Mm.w.d[/time]
  if (*p++ != ',' || *p++ != 'M') return false;
  if (!tzNum(p, 12) || *p++ != '.' || !tzNum(p, 5) || *p++ != '.' || !tzNum(p, 6)) return false;
  if (*p == '/') { p++; if (!tzTime(p, 167)) return false; }
  return true;
}

const char* get(const Form& f, const char* key) { return f.get ? f.get(f.ctx, key) : nullptr; }

bool parseYmd(const char* s, uint32_t& ymd) {           // "YYYY-MM-DD"
  if (!s || strlen(s) != 10 || s[4] != '-' || s[7] != '-') return false;
  static const int DIGITS[] = {0, 1, 2, 3, 5, 6, 8, 9};
  for (int i : DIGITS) if (!isDigit(s[i])) return false;
  const int y = atoi(s), m = atoi(s + 5), d = atoi(s + 8);
  if (!validDate(y, m, d)) return false;
  ymd = (uint32_t)(y * 10000 + m * 100 + d);
  return true;
}

uint16_t parseHm(const char* s) {                        // "HH:MM" -> minutes, else UNSET_MIN
  if (!s || strlen(s) != 5 || s[2] != ':' || !isDigit(s[0]) || !isDigit(s[1]) || !isDigit(s[3]) || !isDigit(s[4]))
    return UNSET_MIN;
  const int h = (s[0] - '0') * 10 + (s[1] - '0'), m = (s[3] - '0') * 10 + (s[4] - '0');
  return (h < 24 && m < 60) ? (uint16_t)(h * 60 + m) : UNSET_MIN;
}
}  // namespace

bool validPosixTz(const char* rule) {
  if (!rule) return false;
  const size_t len = strlen(rule);
  if (len < 4 || len >= sizeof(SetupValues::tzPosix)) return false;
  const char* p = rule;
  if (!tzName(p) || !tzTime(p, 24)) return false;
  if (!*p) return true;                                  // fixed offset, no summer time
  if (!tzName(p)) return false;
  if (*p && *p != ',' && !tzTime(p, 24)) return false;
  return tzRule(p) && tzRule(p) && !*p;
}

bool skyCity(const char* iana, int16_t& lat100, int16_t& lon100) {
  if (iana && iana[0])
    for (int i = 0; i < SKY_CITY_COUNT; i++)
      if (strcmp(iana, SKY_CITIES[i].iana) == 0) { lat100 = SKY_CITIES[i].lat100; lon100 = SKY_CITIES[i].lon100; return true; }
  lat100 = BRUSSELS_LAT100;
  lon100 = BRUSSELS_LON100;
  return false;
}

WifiResult parseWifi(const Form& f, const SetupValues& cur, bool netSecured) {
  WifiResult r;
  memset(&r, 0, sizeof(r));
  const char* ssid = get(f, "ssid");
  const char* pass = get(f, "pass");
  const size_t ssidLen = ssid ? strlen(ssid) : 0, passLen = pass ? strlen(pass) : 0;
  if (ssidLen == 0) r.errSsid = "required";
  else if (ssidLen >= sizeof(r.ssid)) r.errSsid = "length";
  else {
    strlcpy(r.ssid, ssid, sizeof(r.ssid));
    if (passLen == 0) {
      if (strcmp(ssid, cur.ssid) == 0 && cur.pass[0]) strlcpy(r.pass, cur.pass, sizeof(r.pass));   // "unchanged"
      else if (netSecured) r.errPass = "pass";                                                     // else an open network
    } else if (passLen < 8 || passLen > 63) {
      r.errPass = "passlen";                                                                       // WPA2: 8..63 characters
    } else {
      strlcpy(r.pass, pass, sizeof(r.pass));
    }
  }
  r.ok = !r.errSsid && !r.errPass;
  r.changed = strcmp(r.ssid, cur.ssid) != 0 || strcmp(r.pass, cur.pass) != 0;
  return r;
}

const char* const FIELD_KEYS[FIELD_COUNT] = {"name", "birth", "tz"};

FormResult parseForm(const Form& f, const SetupValues& cur) {
  FormResult r;
  memset(&r, 0, sizeof(r));
  r.v = cur;                                               // the network included: this form never changes it
  SetupValues& v = r.v;

  const char* lang = get(f, "lang");
  v.lang = (lang && strcmp(lang, "en") == 0) ? 1 : 0;

  const char* name = get(f, "name");
  if ((r.err[F_NAME] = nameError(name)) == nullptr) cleanName(name, v.childName, sizeof(v.childName));

  uint32_t birth = 0;
  if (!parseYmd(get(f, "birth"), birth)) r.err[F_BIRTH] = get(f, "birth") && *get(f, "birth") ? "date" : "required";
  else { v.birthYear = (uint16_t)(birth / 10000); v.birthMonth = (uint8_t)(birth / 100 % 100); v.birthDay = (uint8_t)(birth % 100); }

  const char* tz = get(f, "tz");
  if (!tz || !*tz) strlcpy(v.tzPosix, BRUSSELS_TZ, sizeof(v.tzPosix));
  else if (!validPosixTz(tz)) r.err[F_TZ] = "rule";
  else strlcpy(v.tzPosix, tz, sizeof(v.tzPosix));
  const char* iana = get(f, "tzIana");
  if (iana && strlen(iana) < sizeof(v.tzIana)) strlcpy(v.tzIana, iana, sizeof(v.tzIana));
  else v.tzIana[0] = 0;
  skyCity(v.tzIana, v.lat100, v.lon100);

  const char* days = get(f, "days");
  if (days) {                                            // the optional section was sent: take all of it
    const long d = (*days && strspn(days, "0123456789") == strlen(days)) ? atol(days) : -1;
    v.schoolDays = (d >= 0 && d <= 0x7F) ? (uint8_t)d : UNSET_DAYS;
    for (int w = 0; w < 7; w++) {                        // s0..s6 / e0..e6, by wday (Sun = 0); empty or bad = UNSET
      const char ks[3] = {'s', (char)('0' + w), 0}, ke[3] = {'e', (char)('0' + w), 0};
      v.schoolStartMin[w] = parseHm(get(f, ks));
      v.schoolEndMin[w] = parseHm(get(f, ke));
    }
    v.bedMin = parseHm(get(f, "bed"));
    v.wakeMin = parseHm(get(f, "wake"));
    for (int i = 0; i < MAX_BREAKS; i++) {
      char kf[4] = {'b', (char)('0' + i), 'f', 0}, kt[4] = {'b', (char)('0' + i), 't', 0};
      uint32_t from = 0, to = 0;
      const bool ok = parseYmd(get(f, kf), from) && parseYmd(get(f, kt), to) && from <= to;
      v.breaks[i] = ok ? care::DateRange{from, to} : care::DateRange{0, 0};
    }
  }

  r.ok = true;
  for (int i = 0; i < FIELD_COUNT; i++) if (r.err[i]) r.ok = false;
  const char* hol = get(f, "holiday");
  r.holiday = hol && strcmp(hol, "1") == 0;
  return r;
}

// Signed view of a uint32 difference: wrap-safe, and a stamp a few ms ahead of `now`
// (taken later in the same loop pass) reads as slightly negative, not as 49 days.
static int32_t diff(uint32_t now, uint32_t t) { return (int32_t)(now - t); }

void bootHoldMarkWake(BootHold& h, uint32_t now) {
  h.wake = true;
  h.wakeAt = now;
}

BootAct bootHoldStep(BootHold& h, bool pressed, uint32_t now) {
  // A mark with no press down only waits out the grace; after that it is a stray one.
  if (h.wake && !h.down && diff(now, h.wakeAt) > (int32_t)BOOT_WAKE_GRACE_MS) h.wake = false;
  if (pressed && !h.down) { h.down = true; h.since = now; h.hinted = h.erased = false; return BootAct::None; }
  if (!h.down) return BootAct::None;
  const uint32_t held = now - h.since;
  if (pressed) {
    if (!h.erased && held >= BOOT_ERASE_MS) { h.erased = true; return BootAct::Erase; }
    if (!h.hinted && held >= BOOT_HINT_MS) { h.hinted = true; return BootAct::Hint; }
    return BootAct::None;
  }
  h.down = false;                                        // released
  const bool waking = h.wake;
  h.wake = false;                                        // the mark covers this press only
  if (h.erased) return BootAct::None;                    // the erase screen is already up
  if (held >= BOOT_HINT_MS) return BootAct::Settings;
  if (h.hinted) return BootAct::Cancel;
  return waking ? BootAct::None : BootAct::Sleep;        // short press: sleep now, unless it woke the device
}

SetupIdle setupIdle(uint32_t now, uint32_t lastActivity, uint32_t lastPhone, bool busy, bool firstTime,
                    uint32_t sleepMs) {
  const int32_t a = diff(now, lastActivity), p = diff(now, lastPhone);
  const uint32_t sinceAct = a < 0 ? 0 : (uint32_t)a;
  const uint32_t sincePhone = p < 0 ? 0 : (uint32_t)p;
  const uint32_t idle = sinceAct < sincePhone ? sinceAct : sincePhone;   // since the later of the two
  if (firstTime && !busy && idle >= sleepMs) return SetupIdle::Sleep;
  return sinceAct >= SETUP_DIM_MS ? SetupIdle::Dim : SetupIdle::Awake;
}

uint32_t pageOpenStamp(uint32_t now, uint32_t lastRequest, uint32_t openMs) {
  return diff(now, lastRequest) <= (int32_t)openMs ? now : lastRequest + openMs;
}

SetupPhase setupStart(bool haveNetwork) { return haveNetwork ? SetupPhase::Trying : SetupPhase::Step1; }

SetupPhase setupNext(SetupPhase p, SetupEvent e) {
  switch (p) {
    case SetupPhase::Step1:
      return e == SetupEvent::WifiSent ? SetupPhase::Trying : p;
    case SetupPhase::Trying:
      return e == SetupEvent::Joined ? SetupPhase::Step2 : e == SetupEvent::JoinFailed ? SetupPhase::Failed : p;
    case SetupPhase::Step2:
      return e == SetupEvent::NotWorking ? SetupPhase::Help : e == SetupEvent::ChangeWifi ? SetupPhase::Step1 : p;
    case SetupPhase::Help:   // the page may have opened after all, and ask for another network
      return e == SetupEvent::TryAgain ? SetupPhase::Step2
             : e == SetupEvent::GoOffline ? SetupPhase::Offline
             : e == SetupEvent::ChangeWifi ? SetupPhase::Step1 : p;
    case SetupPhase::Failed:
      return e == SetupEvent::FixWifi ? SetupPhase::Step1 : e == SetupEvent::GoOffline ? SetupPhase::Offline : p;
    case SetupPhase::Offline:
      return p;
  }
  return p;
}

CodePath matchCode(const char* path, const char* code, const char*& rest) {
  rest = nullptr;
  if (!path || !code || path[0] != '/' || strlen(code) != (size_t)CODE_LEN) return CodePath::Refused;
  if (strncmp(path + 1, code, CODE_LEN) != 0) return CodePath::Refused;
  const char* after = path + 1 + CODE_LEN;
  if (!*after) return CodePath::NoSlash;
  if (*after != '/') return CodePath::Refused;
  rest = after;
  return CodePath::Ok;
}

}  // namespace setup_rules
