#include <unity.h>
#include <stddef.h>
#include <string.h>
#include "care_config.h"
#include "core/setup_rules.h"

void setUp(void) {}
void tearDown(void) {}

void test_dutch_name_accepted(void) {
  char out[25];
  TEST_ASSERT_TRUE(setup_rules::cleanName("  Chlo\xC3\xAB ", out, sizeof(out)));   // "Chloë", trimmed
  TEST_ASSERT_EQUAL_STRING("Chlo\xC3\xAB", out);
}

void test_emoji_and_long_names_refused(void) {
  TEST_ASSERT_FALSE(setup_rules::validName("Chlo\xF0\x9F\x98\x80"));   // Zo + U+1F600
  TEST_ASSERT_FALSE(setup_rules::validName("Abcdefghijklm"));        // 13 letters
  TEST_ASSERT_TRUE(setup_rules::validName("Abcdefghijkl"));          // 12 letters
}

void test_impossible_date_refused(void) {
  TEST_ASSERT_FALSE(setup_rules::validDate(2017, 2, 31));
  TEST_ASSERT_TRUE(setup_rules::validDate(2016, 2, 29));
}

// D4: each weekday's pair falls back on its own. Tue 15:00-08:00 is invalid -> compiled times
// on Tuesday only; Wed 08:30-12:00 is kept; the unset days keep the defaults.
void test_school_end_before_start_falls_back_per_day(void) {
  setup_rules::SetupValues v = setup_rules::emptyValues();
  v.schoolStartMin[2] = 15 * 60; v.schoolEndMin[2] = 8 * 60;          // Tuesday: end before start
  v.schoolStartMin[3] = 8 * 60 + 30; v.schoolEndMin[3] = 12 * 60;     // Wednesday: half day
  const care::Schedule s = setup_rules::schedule(v), d = care::defaultSchedule();
  TEST_ASSERT_EQUAL_UINT16(8 * 60 + 30, s.schoolStartMin[3]);
  TEST_ASSERT_EQUAL_UINT16(12 * 60, s.schoolEndMin[3]);
  for (int w = 0; w < 7; w++) {
    if (w == 3) continue;
    TEST_ASSERT_EQUAL_UINT16(d.schoolStartMin[w], s.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(d.schoolEndMin[w], s.schoolEndMin[w]);
  }
  TEST_ASSERT_EQUAL_UINT16(CARE_SCHOOL_START_MIN, s.schoolStartMin[2]);
  TEST_ASSERT_EQUAL_UINT16(CARE_SCHOOL_END_MIN, s.schoolEndMin[2]);
}

void test_all_unset_equals_default_schedule(void) {
  const care::Schedule s = setup_rules::schedule(setup_rules::emptyValues()), d = care::defaultSchedule();
  TEST_ASSERT_EQUAL_UINT8(d.schoolDays, s.schoolDays);
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, setup_rules::emptyValues().schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, setup_rules::emptyValues().schoolEndMin[w]);
    TEST_ASSERT_EQUAL_UINT16(d.schoolStartMin[w], s.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(d.schoolEndMin[w], s.schoolEndMin[w]);
  }
  TEST_ASSERT_EQUAL_UINT16(d.bedtimeMin, s.bedtimeMin);
  TEST_ASSERT_EQUAL_UINT16(d.wakeMin, s.wakeMin);
}

// --- D3: the v1 -> v2 settings upgrade (a real child's saved settings) ---
static setup_rules::SetupValuesV1 filledV1() {
  setup_rules::SetupValuesV1 o;
  memset(&o, 0, sizeof(o));
  o.lang = 1;                                                          // EN
  strcpy(o.childName, "Chlo\xC3\xAB");
  o.birthYear = 2015; o.birthMonth = 6; o.birthDay = 21;
  strcpy(o.ssid, "home-net");
  strcpy(o.pass, "secret123");
  strcpy(o.tzIana, "Europe/Amsterdam");
  strcpy(o.tzPosix, "CET-1CEST,M3.5.0,M10.5.0/3");
  o.lat100 = 5237; o.lon100 = 490;                                     // not the Brussels default
  o.schoolDays = 0x3E;                                                 // Mon-Fri
  o.schoolStartMin = 8 * 60 + 15; o.schoolEndMin = 15 * 60 + 45;
  o.bedMin = 20 * 60 + 30; o.wakeMin = 6 * 60 + 45;
  o.breaks[0] = {20261219, 20270103};
  return o;
}

void test_upgrade_v1_copies_every_field(void) {
  const setup_rules::SetupValuesV1 o = filledV1();
  const setup_rules::SetupValues v = setup_rules::upgradeV1(o);
  TEST_ASSERT_EQUAL_UINT8(1, v.lang);
  TEST_ASSERT_EQUAL_STRING("Chlo\xC3\xAB", v.childName);
  TEST_ASSERT_EQUAL_UINT16(2015, v.birthYear);
  TEST_ASSERT_EQUAL_UINT8(6, v.birthMonth);
  TEST_ASSERT_EQUAL_UINT8(21, v.birthDay);
  TEST_ASSERT_EQUAL_STRING("home-net", v.ssid);
  TEST_ASSERT_EQUAL_STRING("secret123", v.pass);
  TEST_ASSERT_EQUAL_STRING("Europe/Amsterdam", v.tzIana);
  TEST_ASSERT_EQUAL_STRING("CET-1CEST,M3.5.0,M10.5.0/3", v.tzPosix);
  TEST_ASSERT_EQUAL_INT16(5237, v.lat100);
  TEST_ASSERT_EQUAL_INT16(490, v.lon100);
  TEST_ASSERT_EQUAL_HEX8(0x3E, v.schoolDays);
  TEST_ASSERT_EQUAL_UINT16(20 * 60 + 30, v.bedMin);
  TEST_ASSERT_EQUAL_UINT16(6 * 60 + 45, v.wakeMin);
  TEST_ASSERT_EQUAL_UINT32(20261219, v.breaks[0].from);
  TEST_ASSERT_EQUAL_UINT32(20270103, v.breaks[0].to);
  for (int i = 1; i < setup_rules::MAX_BREAKS; i++) TEST_ASSERT_EQUAL_UINT32(0, v.breaks[i].from);
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(8 * 60 + 15, v.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(15 * 60 + 45, v.schoolEndMin[w]);
  }
  // Mechanically: the bytes before the school times and from bedMin on are identical.
  TEST_ASSERT_EQUAL_MEMORY(&o, &v, offsetof(setup_rules::SetupValuesV1, schoolStartMin));
  TEST_ASSERT_EQUAL_MEMORY(&o.bedMin, &v.bedMin, sizeof(o) - offsetof(setup_rules::SetupValuesV1, bedMin));
  // ... and the effective schedule is 08:15-15:45 on every school day.
  const care::Schedule s = setup_rules::schedule(v);
  TEST_ASSERT_EQUAL_HEX8(0x3E, s.schoolDays);
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(8 * 60 + 15, s.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(15 * 60 + 45, s.schoolEndMin[w]);
  }
}

void test_upgrade_v1_unset_stays_unset(void) {
  setup_rules::SetupValuesV1 o = filledV1();
  o.schoolStartMin = o.schoolEndMin = setup_rules::UNSET_MIN;
  const setup_rules::SetupValues v = setup_rules::upgradeV1(o);
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, v.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, v.schoolEndMin[w]);
  }
  const care::Schedule s = setup_rules::schedule(v), d = care::defaultSchedule();
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(d.schoolStartMin[w], s.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(d.schoolEndMin[w], s.schoolEndMin[w]);
  }
}

// A raw 280-byte v1 body built at the literal v1 offsets (not offsetof: that would be circular),
// as an on-device blob holds it (little-endian, like the ESP32).
static void put16(uint8_t* b, size_t at, uint16_t x) { b[at] = (uint8_t)x; b[at + 1] = (uint8_t)(x >> 8); }
static void put32(uint8_t* b, size_t at, uint32_t x) { for (int i = 0; i < 4; i++) b[at + i] = (uint8_t)(x >> (8 * i)); }

void test_upgrade_v1_byte_exact_fixture(void) {
  uint8_t raw[280];
  memset(raw, 0, sizeof(raw));
  raw[0] = 0;                                              // lang NL
  memcpy(raw + 1, "Mila", 5);                              // childName[25]
  raw[26] = 3; raw[27] = 14; put16(raw, 28, 2016);         // birthMonth, birthDay, birthYear
  memcpy(raw + 30, "wifi", 5);                             // ssid[33]
  memcpy(raw + 63, "password1", 10);                       // pass[65]
  memcpy(raw + 128, "Europe/Brussels", 16);                // tzIana[41]
  memcpy(raw + 169, "CET-1CEST,M3.5.0,M10.5.0/3", 27);     // tzPosix[48]
  put16(raw, 218, (uint16_t)5085); put16(raw, 220, (uint16_t)435);   // lat100, lon100
  raw[222] = 0x3E;                                         // schoolDays
  put16(raw, 224, 495); put16(raw, 226, 945);              // school 08:15-15:45
  put16(raw, 228, 1230); put16(raw, 230, 405);             // bed 20:30, wake 06:45
  put32(raw, 232, 20261219); put32(raw, 236, 20270103);    // breaks[0]
  put32(raw, 272, 20270701); put32(raw, 276, 20270831);    // breaks[5] (the last 8 bytes)
  setup_rules::SetupValuesV1 o;
  static_assert(sizeof(raw) == sizeof(o), "v1 body is 280 B");
  memcpy(&o, raw, sizeof(o));
  const setup_rules::SetupValues v = setup_rules::upgradeV1(o);
  TEST_ASSERT_EQUAL_UINT8(0, v.lang);
  TEST_ASSERT_EQUAL_STRING("Mila", v.childName);
  TEST_ASSERT_EQUAL_UINT8(3, v.birthMonth);
  TEST_ASSERT_EQUAL_UINT8(14, v.birthDay);
  TEST_ASSERT_EQUAL_UINT16(2016, v.birthYear);
  TEST_ASSERT_EQUAL_STRING("wifi", v.ssid);
  TEST_ASSERT_EQUAL_STRING("password1", v.pass);
  TEST_ASSERT_EQUAL_STRING("Europe/Brussels", v.tzIana);
  TEST_ASSERT_EQUAL_STRING("CET-1CEST,M3.5.0,M10.5.0/3", v.tzPosix);
  TEST_ASSERT_EQUAL_INT16(5085, v.lat100);
  TEST_ASSERT_EQUAL_INT16(435, v.lon100);
  TEST_ASSERT_EQUAL_HEX8(0x3E, v.schoolDays);
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(495, v.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(945, v.schoolEndMin[w]);
  }
  TEST_ASSERT_EQUAL_UINT16(1230, v.bedMin);
  TEST_ASSERT_EQUAL_UINT16(405, v.wakeMin);
  TEST_ASSERT_EQUAL_UINT32(20261219, v.breaks[0].from);
  TEST_ASSERT_EQUAL_UINT32(20270103, v.breaks[0].to);
  TEST_ASSERT_EQUAL_UINT32(20270701, v.breaks[5].from);
  TEST_ASSERT_EQUAL_UINT32(20270831, v.breaks[5].to);
}

void test_no_stored_birthday_means_none(void) {
  uint8_t m = 9, d = 9;
  TEST_ASSERT_FALSE(setup_rules::birthday(setup_rules::emptyValues(), m, d));   // never a 1 Jan placeholder
  TEST_ASSERT_EQUAL_UINT8(0, m);
  TEST_ASSERT_EQUAL_UINT8(0, d);
  TEST_ASSERT_EQUAL_UINT8(0, setup_rules::schedule(setup_rules::emptyValues()).birthdayMonth);
  TEST_ASSERT_EQUAL_UINT8(0, care::defaultSchedule().birthdayMonth);
  setup_rules::SetupValues v = setup_rules::emptyValues();
  v.birthYear = 2015; v.birthMonth = 6; v.birthDay = 21;                          // stored (setup page / SEED_BIRTHDAY)
  TEST_ASSERT_TRUE(setup_rules::birthday(v, m, d));
  TEST_ASSERT_EQUAL_UINT8(6, m);
  TEST_ASSERT_EQUAL_UINT8(21, d);
  v.birthMonth = 2; v.birthDay = 31;                                              // not a real date: none
  TEST_ASSERT_FALSE(setup_rules::birthday(v, m, d));
  TEST_ASSERT_EQUAL_UINT8(0, m);
}

void test_christmas_break_across_new_year(void) {
  setup_rules::SetupValues v = setup_rules::emptyValues();
  v.breaks[0] = {20251220, 20260104};
  const care::Schedule s = setup_rules::schedule(v);
  TEST_ASSERT_FALSE(care::inSchool(s, 20260101, 4, 10 * 60));   // Thu 1 Jan 2026 10:00: holiday
  TEST_ASSERT_TRUE(care::inSchool(s, 20260105, 1, 10 * 60));    // Mon 5 Jan 2026 10:00: school
}

void test_posix_tz_syntax(void) {
  TEST_ASSERT_TRUE(setup_rules::validPosixTz("XST-1XDT,M3.5.0/2,M10.5.0/3"));   // derived Brussels
  TEST_ASSERT_TRUE(setup_rules::validPosixTz(setup_rules::BRUSSELS_TZ));
  TEST_ASSERT_TRUE(setup_rules::validPosixTz("XST-5:30"));                      // fixed offset
  TEST_ASSERT_FALSE(setup_rules::validPosixTz("CET-1CEST"));                    // DST name without rules
  TEST_ASSERT_FALSE(setup_rules::validPosixTz("Europe/Brussels"));
}

void test_sky_city_lookup(void) {
  int16_t lat, lon;
  TEST_ASSERT_TRUE(setup_rules::skyCity("Europe/Amsterdam", lat, lon));
  TEST_ASSERT_EQUAL_INT16(5237, lat);
  TEST_ASSERT_FALSE(setup_rules::skyCity("America/Chicago", lat, lon));         // -> Brussels
  TEST_ASSERT_EQUAL_INT16(setup_rules::BRUSSELS_LAT100, lat);
  TEST_ASSERT_EQUAL_INT16(setup_rules::BRUSSELS_LON100, lon);
}

struct Kv { const char* k; const char* v; };
static const char* kvGet(void* ctx, const char* key) {
  for (const Kv* p = (const Kv*)ctx; p->k; p++) if (strcmp(p->k, key) == 0) return p->v;
  return nullptr;
}

void test_save_form_errors(void) {
  setup_rules::SetupValues cur = setup_rules::emptyValues();
  strcpy(cur.ssid, "home");
  strcpy(cur.pass, "secret123");
  const Kv bad[] = {{"name", "Chlo\xF0\x9F\x98\x80"}, {"birth", "2015-02-31"}, {"ssid", "home"}, {"tz", "XST-1XDT,M3.5.0/2,M10.5.0/3"}, {nullptr, nullptr}};
  setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)bad}, cur);
  TEST_ASSERT_FALSE(r.ok);
  TEST_ASSERT_EQUAL_STRING("letters", r.err[setup_rules::F_NAME]);
  TEST_ASSERT_EQUAL_STRING("date", r.err[setup_rules::F_BIRTH]);
  const Kv good[] = {{"name", "Chlo\xC3\xAB"}, {"birth", "2015-06-21"}, {"ssid", "home"}, {"pass", ""}, {"tz", "XST-1XDT,M3.5.0/2,M10.5.0/3"}, {"tzIana", "Europe/Brussels"}, {"holiday", "1"}, {nullptr, nullptr}};
  r = setup_rules::parseForm({kvGet, (void*)good}, cur);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("home", r.v.ssid);                                    // the network is not this form's
  TEST_ASSERT_EQUAL_STRING("secret123", r.v.pass);
  TEST_ASSERT_TRUE(r.holiday);
  TEST_ASSERT_EQUAL_UINT8(6, r.v.birthMonth);
  TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, r.v.bedMin);                 // no schedule sent: kept unset
  for (int w = 0; w < 7; w++) TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, r.v.schoolStartMin[w]);
}

// --- D6: the schedule section of POST /save: days + s0..s6 / e0..e6 (index = wday, Sun = 0) ---
static setup_rules::SetupValues curWithNet() {
  setup_rules::SetupValues cur = setup_rules::emptyValues();
  strcpy(cur.ssid, "home");
  strcpy(cur.pass, "secret123");
  return cur;
}

void test_form_per_day_times_round_trip(void) {
  const setup_rules::SetupValues cur = curWithNet();
  const Kv form[] = {{"name", "Chlo\xC3\xAB"}, {"birth", "2015-06-21"}, {"ssid", "home"}, {"pass", ""},
                     {"days", "62"}, {"bed", "20:30"}, {"wake", "07:15"},
                     {"s1", "08:30"}, {"e1", "15:30"}, {"s2", "08:30"}, {"e2", "15:30"},
                     {"s3", "08:30"}, {"e3", "12:00"},                        // Wednesday: half day
                     {"s4", "08:30"}, {"e4", "15:30"}, {"s5", "08:30"}, {"e5", "15:00"},
                     {"s6", "09:00"}, {"e6", "10:30"},                        // Saturday: not a school day, times kept
                     {"s0", ""}, {"e0", ""},                                  // Sunday: empty = unset
                     {nullptr, nullptr}};
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_UINT8(62, r.v.schoolDays);
  TEST_ASSERT_EQUAL_UINT16(8 * 60 + 30, r.v.schoolStartMin[1]);
  TEST_ASSERT_EQUAL_UINT16(15 * 60 + 30, r.v.schoolEndMin[1]);
  TEST_ASSERT_EQUAL_UINT16(12 * 60, r.v.schoolEndMin[3]);
  TEST_ASSERT_EQUAL_UINT16(15 * 60, r.v.schoolEndMin[5]);
  TEST_ASSERT_EQUAL_UINT16(9 * 60, r.v.schoolStartMin[6]);                   // an unticked day keeps its posted times
  TEST_ASSERT_EQUAL_UINT16(10 * 60 + 30, r.v.schoolEndMin[6]);
  TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, r.v.schoolStartMin[0]);
  TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, r.v.schoolEndMin[0]);
  TEST_ASSERT_EQUAL_UINT16(20 * 60 + 30, r.v.bedMin);
  TEST_ASSERT_EQUAL_UINT16(7 * 60 + 15, r.v.wakeMin);
  const care::Schedule s = setup_rules::schedule(r.v);                       // and through the effective schedule
  TEST_ASSERT_EQUAL_UINT16(12 * 60, s.schoolEndMin[3]);
  TEST_ASSERT_EQUAL_UINT16(15 * 60, s.schoolEndMin[5]);
  TEST_ASSERT_EQUAL_UINT16(15 * 60 + 30, s.schoolEndMin[2]);
  TEST_ASSERT_EQUAL_UINT16(CARE_SCHOOL_START_MIN, s.schoolStartMin[0]);      // Sunday unset: compiled times
  TEST_ASSERT_EQUAL_UINT16(CARE_SCHOOL_END_MIN, s.schoolEndMin[0]);
}

void test_form_without_days_keeps_per_day_values(void) {
  setup_rules::SetupValues cur = curWithNet();
  cur.schoolDays = 62;
  for (int w = 0; w < 7; w++) { cur.schoolStartMin[w] = (uint16_t)(8 * 60 + w); cur.schoolEndMin[w] = (uint16_t)(15 * 60 + w); }
  cur.bedMin = 20 * 60 + 30;
  // s*/e* alone (no `days`) are not read: the section was not sent.
  const Kv form[] = {{"name", "Chlo\xC3\xAB"}, {"birth", "2015-06-21"}, {"ssid", "home"}, {"pass", ""},
                     {"s3", "09:00"}, {"e3", "10:00"}, {nullptr, nullptr}};
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_UINT8(62, r.v.schoolDays);
  TEST_ASSERT_EQUAL_UINT16(20 * 60 + 30, r.v.bedMin);
  for (int w = 0; w < 7; w++) {
    TEST_ASSERT_EQUAL_UINT16(8 * 60 + w, r.v.schoolStartMin[w]);
    TEST_ASSERT_EQUAL_UINT16(15 * 60 + w, r.v.schoolEndMin[w]);
  }
}

// One bad day falls back alone: Mon 08:15-15:45 and Thu 08:30-12:00 are kept, Tue (end before
// start), Wed (end 12:99) and Fri (end missing) use the compiled times; the form is still accepted.
void test_form_one_bad_day_falls_back_alone(void) {
  const setup_rules::SetupValues cur = curWithNet();
  const Kv form[] = {{"name", "Chlo\xC3\xAB"}, {"birth", "2015-06-21"}, {"ssid", "home"}, {"pass", ""}, {"days", "62"},
                     {"s1", "08:15"}, {"e1", "15:45"},
                     {"s2", "15:00"}, {"e2", "08:00"},
                     {"s3", "08:30"}, {"e3", "12:99"},
                     {"s4", "08:30"}, {"e4", "12:00"},
                     {"s5", "08:30"}, {"e5", ""},
                     {nullptr, nullptr}};
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_UINT16(setup_rules::UNSET_MIN, r.v.schoolEndMin[3]);     // the bad time itself is unset
  const care::Schedule s = setup_rules::schedule(r.v);
  TEST_ASSERT_EQUAL_UINT16(8 * 60 + 15, s.schoolStartMin[1]);
  TEST_ASSERT_EQUAL_UINT16(15 * 60 + 45, s.schoolEndMin[1]);
  TEST_ASSERT_EQUAL_UINT16(8 * 60 + 30, s.schoolStartMin[4]);
  TEST_ASSERT_EQUAL_UINT16(12 * 60, s.schoolEndMin[4]);
  const int bad[] = {2, 3, 5};
  for (int w : bad) {
    TEST_ASSERT_EQUAL_UINT16(CARE_SCHOOL_START_MIN, s.schoolStartMin[w]);   // both times fall back, not just the bad one
    TEST_ASSERT_EQUAL_UINT16(CARE_SCHOOL_END_MIN, s.schoolEndMin[w]);
  }
}

// D13 + setup-deep-sleep D5: a short press means "sleep now", 4 s opens settings on release, 10 s opens
// the erase screen at once.
void test_boot_button_hold(void) {
  using setup_rules::BootAct;
  setup_rules::BootHold h;
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, true, 1000)));
  TEST_ASSERT_EQUAL(int(BootAct::Sleep), int(setup_rules::bootHoldStep(h, false, 3500)));   // 2.5 s: sleep now
  setup_rules::bootHoldStep(h, true, 10000);
  TEST_ASSERT_EQUAL(int(BootAct::Hint), int(setup_rules::bootHoldStep(h, true, 13000)));
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, true, 13050)));     // hint only once
  TEST_ASSERT_EQUAL(int(BootAct::Settings), int(setup_rules::bootHoldStep(h, false, 14000)));
  setup_rules::bootHoldStep(h, true, 20000);
  setup_rules::bootHoldStep(h, true, 23000);
  TEST_ASSERT_EQUAL(int(BootAct::Erase), int(setup_rules::bootHoldStep(h, true, 30000)));
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, false, 31000)));   // no settings after erase
}

using setup_rules::BootAct;
using setup_rules::BootHold;
using setup_rules::SetupIdle;
static BootAct step(BootHold& h, bool pressed, uint32_t t) { return setup_rules::bootHoldStep(h, pressed, t); }
#define ASSERT_ACT(want, got) TEST_ASSERT_EQUAL_INT(int(want), int(got))
#define ASSERT_IDLE(want, got) TEST_ASSERT_EQUAL_INT(int(want), int(got))

// setup-deep-sleep D5: any release before the 3 s hint is "sleep now", however short.
void test_boot_short_press_is_sleep(void) {
  BootHold h;
  step(h, true, 1000);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 1050));      // a 50 ms press
  step(h, true, 2000);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 4999));      // 2999 ms: still short
  step(h, true, 6000);
  step(h, true, 9000);                                   // 3000 ms: the hint
  ASSERT_ACT(BootAct::Settings, step(h, false, 9000));   // released at the hint threshold: settings, not sleep
}

// The holds are untouched: hint at 3 s, settings on release before 10 s, erase at 10 s.
void test_boot_long_holds_unchanged(void) {
  BootHold h;
  step(h, true, 1000);
  ASSERT_ACT(BootAct::None, step(h, true, 3999));
  ASSERT_ACT(BootAct::Hint, step(h, true, 4000));
  ASSERT_ACT(BootAct::None, step(h, true, 5000));
  ASSERT_ACT(BootAct::Settings, step(h, false, 5000));   // a 4 s hold
  step(h, true, 20000);
  ASSERT_ACT(BootAct::Hint, step(h, true, 23000));
  ASSERT_ACT(BootAct::None, step(h, true, 29999));
  ASSERT_ACT(BootAct::Erase, step(h, true, 30000));      // a 10 s hold
  ASSERT_ACT(BootAct::None, step(h, false, 31000));      // nothing on release after erase
}

// A press marked while it is down (the BOOT wake the debounce has already seen): short = None.
void test_boot_wake_press_marked_while_down(void) {
  BootHold h;
  step(h, true, 1000);
  setup_rules::bootHoldMarkWake(h, 1060);
  ASSERT_ACT(BootAct::None, step(h, true, 1500));
  ASSERT_ACT(BootAct::None, step(h, false, 2000));       // released at 1 s: stays awake
}

// A waking press that is kept down still opens the settings (and erase) as usual.
void test_boot_wake_press_keeps_the_holds(void) {
  BootHold h;
  step(h, true, 1000);
  setup_rules::bootHoldMarkWake(h, 1010);
  ASSERT_ACT(BootAct::Hint, step(h, true, 4000));
  ASSERT_ACT(BootAct::Settings, step(h, false, 5000));   // 4 s: settings
  step(h, true, 10000);
  setup_rules::bootHoldMarkWake(h, 10010);
  step(h, true, 13000);
  ASSERT_ACT(BootAct::Erase, step(h, true, 20000));      // 10 s: erase
  ASSERT_ACT(BootAct::None, step(h, false, 21000));
}

// The usual wake: marked before the debounce has seen the press, which starts 100 ms later.
void test_boot_wake_mark_before_the_press(void) {
  BootHold h;
  setup_rules::bootHoldMarkWake(h, 500);
  ASSERT_ACT(BootAct::None, step(h, false, 550));        // not down yet: the mark waits
  ASSERT_ACT(BootAct::None, step(h, true, 600));         // starts 100 ms after the mark
  ASSERT_ACT(BootAct::None, step(h, false, 1100));       // honoured: a short release does nothing
  step(h, true, 2000);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 2100));      // and the mark is spent
}

// The grace is 150 ms: a press at exactly 150 ms is honoured, later ones are not.
void test_boot_wake_grace_edge(void) {
  BootHold h;
  setup_rules::bootHoldMarkWake(h, 500);
  step(h, true, 650);                                    // exactly BOOT_WAKE_GRACE_MS
  ASSERT_ACT(BootAct::None, step(h, false, 700));
  setup_rules::bootHoldMarkWake(h, 1000);
  step(h, true, 1151);                                   // 151 ms: too late, with no step in between
  ASSERT_ACT(BootAct::Sleep, step(h, false, 1200));
}

// A mark nobody follows is dropped, so it cannot eat a later short press.
void test_boot_wake_mark_dropped_without_a_press(void) {
  BootHold h;
  setup_rules::bootHoldMarkWake(h, 500);
  ASSERT_ACT(BootAct::None, step(h, false, 700));        // 200 ms with no press: dropped
  step(h, true, 710);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 800));       // the next short press sleeps
}

// The flag clears at the release of the press it covered.
void test_boot_wake_flag_clears_at_release(void) {
  BootHold h;
  step(h, true, 1000);
  setup_rules::bootHoldMarkWake(h, 1000);
  ASSERT_ACT(BootAct::None, step(h, false, 1600));       // the waking press
  step(h, true, 1700);                                   // within the old grace of the mark: still a fresh press
  ASSERT_ACT(BootAct::Sleep, step(h, false, 1800));
  step(h, true, 3000);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 3200));
}

// A mark stamped a few ms after the step's `now` (taken later in the same loop pass) still counts.
void test_boot_wake_mark_slightly_ahead_of_now(void) {
  BootHold h;
  setup_rules::bootHoldMarkWake(h, 1005);
  step(h, true, 1000);
  ASSERT_ACT(BootAct::None, step(h, false, 1200));
}

// millis() overflow: holds, short presses and the wake grace all use differences.
void test_boot_hold_wraps_with_millis(void) {
  BootHold h;
  step(h, true, 0xFFFFFF00u);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 0x00000100u));      // 512 ms across the wrap
  step(h, true, 0xFFFFF000u);
  ASSERT_ACT(BootAct::Hint, step(h, true, 0xFFFFFFFFu));        // 4095 ms
  ASSERT_ACT(BootAct::Settings, step(h, false, 0x00000200u));   // 4608 ms
  step(h, true, 0xFFFFD000u);
  ASSERT_ACT(BootAct::Erase, step(h, true, 0x00000100u));       // 12.5 s
  ASSERT_ACT(BootAct::None, step(h, false, 0x00000200u));

  setup_rules::bootHoldMarkWake(h, 0xFFFFFFC0u);                // 64 ms before the wrap
  step(h, true, 0x00000020u);                                   // starts 96 ms after the mark
  ASSERT_ACT(BootAct::None, step(h, false, 0x00000100u));       // honoured
  setup_rules::bootHoldMarkWake(h, 0xFFFFFF00u);
  ASSERT_ACT(BootAct::None, step(h, false, 0x00000100u));       // 512 ms: dropped
  step(h, true, 0x00000110u);
  ASSERT_ACT(BootAct::Sleep, step(h, false, 0x00000200u));
}

// setup-deep-sleep D4: dim after 2 min, deep sleep after 5 min (first-time setup only).
void test_setup_idle_dims_then_sleeps(void) {
  const uint32_t t0 = 1000000;
  const uint32_t SLEEP = SETUP_SLEEP_MS, DIM = setup_rules::SETUP_DIM_MS;
  TEST_ASSERT_EQUAL_UINT32(120000, DIM);
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(t0 + 5000, t0, 0, false, true));
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(t0 + DIM - 1, t0, 0, false, true));
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(t0 + DIM, t0, 0, false, true));
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(t0 + SLEEP - 1, t0, 0, false, true));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(t0 + SLEEP, t0, 0, false, true));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(t0 + SLEEP + 60000, t0, 0, false, true));
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(t0 + 3 * SLEEP, t0 + 3 * SLEEP - 1000, 0, false, true));   // a touch resets it
}

// The sleep limit is a parameter: the debug key shortens it to 60 s (before the 2 min dim).
void test_setup_idle_runtime_sleep_limit(void) {
  const uint32_t t0 = 500000;
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(t0 + 59999, t0, 0, false, true, 60000));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(t0 + 60000, t0, 0, false, true, 60000));
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(t0 + 60000, t0, 0, false, false, 60000));  // settings mode: no sleep
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(t0 + 60000, t0, t0 - 1000, false, true, 60000));
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(t0 + 60000, t0, t0 + 1000, false, true, 60000));   // phone seen 59 s ago
}

// Settings mode has its own 10 min return; a pending check or save is never slept through.
void test_setup_idle_never_sleeps_settings_or_busy(void) {
  const uint32_t t0 = 1000000, late = t0 + 60UL * 60 * 1000;                      // an hour on
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(late, t0, 0, false, false));  // settings mode: dim, no sleep
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(late, t0, 0, true, true));    // busy: dim, no sleep
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(late, t0, 0, true, false));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(late, t0, 0, false, true)); // the same clocks, idle and first-time
}

// A joined phone keeps the device awake without undimming it: sleep is 5 min after the phone left.
void test_setup_idle_phone_defers_sleep(void) {
  const uint32_t now = 10UL * 60 * 1000, SLEEP = SETUP_SLEEP_MS;
  const uint32_t longAgo = 1000;                                                    // last touch, ~9 min ago
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(now, longAgo, 0, false, true));                 // no phone: asleep
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(now, longAgo, now - 60000, false, true));         // left 1 min ago: stays up
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(now, longAgo, now - (SLEEP - 1), false, true));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(now, longAgo, now - SLEEP, false, true));       // 5 min after it left
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(now, longAgo, now, false, true));                 // phone joined now
  // The phone is older than the last touch: the touch is the later of the two.
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(now, now - 1000, longAgo, false, true));
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(now, now - setup_rules::SETUP_DIM_MS, now, false, true));   // phone does not stop the dim
}

// millis() overflow: the stamps sit just before 0xFFFFFFFF and now just after 0.
void test_setup_idle_wraps_with_millis(void) {
  const uint32_t SLEEP = SETUP_SLEEP_MS, DIM = setup_rules::SETUP_DIM_MS;
  const uint32_t act = 0xFFFFFFFFu - 1000;                 // touched 1 s before the wrap
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(5, act, act, false, true));            // 1 s later
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(act + DIM, act, act, false, true));      // now wrapped past 0
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(act + DIM - 1, act, 0, false, false));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(act + SLEEP, act, act, false, true));
  // The phone stamp is after the wrap, the touch before it: the phone is the later one.
  const uint32_t now = 130000, phone = 70000;              // phone left 60 s ago, just after the wrap
  ASSERT_IDLE(SetupIdle::Dim, setup_rules::setupIdle(now, act, phone, false, true));
  ASSERT_IDLE(SetupIdle::Sleep, setup_rules::setupIdle(phone + SLEEP, act, phone, false, true));
  // A touch stamped a few ms ahead of `now` is "just now", not 49 days ago.
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(1000, 1005, 0, false, true));
  ASSERT_IDLE(SetupIdle::Awake, setup_rules::setupIdle(0xFFFFFFFFu, 3, 3, false, true));
}

// --- two-step-setup D4: step one's network form, apart from the rest ---
#define ASSERT_PHASE(want, got) TEST_ASSERT_EQUAL_INT(int(want), int(got))

void test_wifi_form_unchanged_password(void) {
  const setup_rules::SetupValues cur = curWithNet();
  const Kv same[] = {{"ssid", "home"}, {"pass", ""}, {nullptr, nullptr}};
  setup_rules::WifiResult r = setup_rules::parseWifi({kvGet, (void*)same}, cur, true);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("secret123", r.pass);
  TEST_ASSERT_FALSE(r.changed);
  const Kv typed[] = {{"ssid", "home"}, {"pass", "newsecret"}, {nullptr, nullptr}};
  r = setup_rules::parseWifi({kvGet, (void*)typed}, cur, true);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("newsecret", r.pass);
  TEST_ASSERT_TRUE(r.changed);
}

void test_wifi_form_other_network(void) {
  const setup_rules::SetupValues cur = curWithNet();
  const Kv other[] = {{"ssid", "cafe"}, {"pass", ""}, {nullptr, nullptr}};
  setup_rules::WifiResult r = setup_rules::parseWifi({kvGet, (void*)other}, cur, true);     // the scan says: secured
  TEST_ASSERT_FALSE(r.ok);
  TEST_ASSERT_EQUAL_STRING("pass", r.errPass);
  r = setup_rules::parseWifi({kvGet, (void*)other}, cur, false);                            // open
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("", r.pass);
  TEST_ASSERT_TRUE(r.changed);
}

void test_wifi_form_errors(void) {
  const setup_rules::SetupValues cur = curWithNet();
  const Kv none[] = {{nullptr, nullptr}};
  TEST_ASSERT_EQUAL_STRING("required", setup_rules::parseWifi({kvGet, (void*)none}, cur, false).errSsid);
  const Kv longName[] = {{"ssid", "123456789012345678901234567890123"}, {nullptr, nullptr}};   // 33
  TEST_ASSERT_EQUAL_STRING("length", setup_rules::parseWifi({kvGet, (void*)longName}, cur, false).errSsid);
  const Kv maxName[] = {{"ssid", "12345678901234567890123456789012"}, {nullptr, nullptr}};     // 32
  TEST_ASSERT_TRUE(setup_rules::parseWifi({kvGet, (void*)maxName}, cur, false).ok);
  const Kv shortPass[] = {{"ssid", "home"}, {"pass", "seven77"}, {nullptr, nullptr}};
  TEST_ASSERT_EQUAL_STRING("passlen", setup_rules::parseWifi({kvGet, (void*)shortPass}, cur, false).errPass);
}

void test_save_without_a_network(void) {
  const Kv form[] = {{"name", "Mila"}, {"birth", "2016-03-14"}, {nullptr, nullptr}};
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, setup_rules::emptyValues());
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("", r.v.ssid);
  TEST_ASSERT_EQUAL_STRING("Mila", r.v.childName);
}

void test_save_ignores_a_network(void) {
  const setup_rules::SetupValues cur = curWithNet();
  const Kv form[] = {{"name", "Mila"}, {"birth", "2016-03-14"}, {"ssid", "evil"}, {"pass", "evilevil"}, {nullptr, nullptr}};
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("home", r.v.ssid);
  TEST_ASSERT_EQUAL_STRING("secret123", r.v.pass);
}

// --- two-step-setup D1: every phase with every event ---
void test_setup_start(void) {
  ASSERT_PHASE(setup_rules::SetupPhase::Trying, setup_rules::setupStart(true));
  ASSERT_PHASE(setup_rules::SetupPhase::Step1, setup_rules::setupStart(false));
}

void test_setup_phase_table(void) {
  using P = setup_rules::SetupPhase;
  using E = setup_rules::SetupEvent;
  const P phases[] = {P::Step1, P::Trying, P::Step2, P::Help, P::Failed, P::Offline};
  const E events[] = {E::WifiSent, E::Joined, E::JoinFailed, E::FixWifi, E::GoOffline, E::NotWorking, E::TryAgain, E::ChangeWifi};
  const struct { P from; E on; P to; } moves[] = {
      {P::Step1, E::WifiSent, P::Trying},
      {P::Trying, E::Joined, P::Step2},      {P::Trying, E::JoinFailed, P::Failed},
      {P::Step2, E::NotWorking, P::Help},    {P::Step2, E::ChangeWifi, P::Step1},
      {P::Help, E::TryAgain, P::Step2},      {P::Help, E::GoOffline, P::Offline}, {P::Help, E::ChangeWifi, P::Step1},
      {P::Failed, E::FixWifi, P::Step1},     {P::Failed, E::GoOffline, P::Offline}};
  int moved = 0;
  for (P p : phases)
    for (E e : events) {
      P want = p;                                        // anything not in the list changes nothing
      for (const auto& m : moves) if (m.from == p && m.on == e) { want = m.to; moved++; }
      ASSERT_PHASE(want, setup_rules::setupNext(p, e));
    }
  TEST_ASSERT_EQUAL_INT(10, moved);
}

// --- two-step-setup D3: the code in the address ---
void test_code_path(void) {
  using setup_rules::CodePath;
  const char* rest = "x";
  const auto m = [&](const char* path) { return int(setup_rules::matchCode(path, "aB3xYz", rest)); };
  TEST_ASSERT_EQUAL_INT(int(CodePath::Ok), m("/aB3xYz/"));
  TEST_ASSERT_EQUAL_STRING("/", rest);
  TEST_ASSERT_EQUAL_INT(int(CodePath::Ok), m("/aB3xYz/cfg.json"));
  TEST_ASSERT_EQUAL_STRING("/cfg.json", rest);
  TEST_ASSERT_EQUAL_INT(int(CodePath::Ok), m("/aB3xYz/a/b"));          // a longer path: the caller refuses what it doesn't know
  TEST_ASSERT_EQUAL_STRING("/a/b", rest);
  TEST_ASSERT_EQUAL_INT(int(CodePath::NoSlash), m("/aB3xYz"));
  const char* const refused[] = {"", "/", "/aB3xYq/", "/ab3xyz/", "/aB3xY/", "/aB3xYzz/", "/aB3xYzz", "aB3xYz/", "//aB3xYz/", "/cfg.json", "/save"};
  for (const char* p : refused) {
    TEST_ASSERT_EQUAL_INT_MESSAGE(int(CodePath::Refused), m(p), p);
    TEST_ASSERT_NULL(rest);
  }
  TEST_ASSERT_EQUAL_INT(int(CodePath::Refused), int(setup_rules::matchCode(nullptr, "aB3xYz", rest)));
  TEST_ASSERT_EQUAL_INT(int(CodePath::Refused), int(setup_rules::matchCode("//", "", rest)));   // no code made yet: nothing opens
}

// --- two-step-setup D7: the page counts as open for 5 min after its last request, then 5 idle minutes ---
void test_page_open_defers_sleep(void) {
  using setup_rules::pageOpenStamp;
  const uint32_t OPEN = SETUP_PAGE_OPEN_MS, last = 100000;
  TEST_ASSERT_EQUAL_UINT32(last + 1000, pageOpenStamp(last + 1000, last));
  TEST_ASSERT_EQUAL_UINT32(last + OPEN, pageOpenStamp(last + OPEN, last));
  TEST_ASSERT_EQUAL_UINT32(last + OPEN, pageOpenStamp(last + OPEN + 60000, last));
  const auto idle = [&](uint32_t now) { return setup_rules::setupIdle(now, last, pageOpenStamp(now, last), false, true); };
  ASSERT_IDLE(SetupIdle::Dim, idle(last + 7UL * 60000));               // 7 min in another app: still awake
  ASSERT_IDLE(SetupIdle::Dim, idle(last + OPEN + SETUP_SLEEP_MS - 1));
  ASSERT_IDLE(SetupIdle::Sleep, idle(last + OPEN + SETUP_SLEEP_MS));   // 10 min after the last sign of life
  TEST_ASSERT_EQUAL_UINT32(5, pageOpenStamp(5, 0xFFFFFFF0u));          // across the millis() wrap
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_dutch_name_accepted);
  RUN_TEST(test_emoji_and_long_names_refused);
  RUN_TEST(test_impossible_date_refused);
  RUN_TEST(test_school_end_before_start_falls_back_per_day);
  RUN_TEST(test_all_unset_equals_default_schedule);
  RUN_TEST(test_upgrade_v1_copies_every_field);
  RUN_TEST(test_upgrade_v1_unset_stays_unset);
  RUN_TEST(test_upgrade_v1_byte_exact_fixture);
  RUN_TEST(test_christmas_break_across_new_year);
  RUN_TEST(test_posix_tz_syntax);
  RUN_TEST(test_sky_city_lookup);
  RUN_TEST(test_save_form_errors);
  RUN_TEST(test_form_per_day_times_round_trip);
  RUN_TEST(test_form_without_days_keeps_per_day_values);
  RUN_TEST(test_form_one_bad_day_falls_back_alone);
  RUN_TEST(test_boot_button_hold);
  RUN_TEST(test_boot_short_press_is_sleep);
  RUN_TEST(test_boot_long_holds_unchanged);
  RUN_TEST(test_boot_wake_press_marked_while_down);
  RUN_TEST(test_boot_wake_press_keeps_the_holds);
  RUN_TEST(test_boot_wake_mark_before_the_press);
  RUN_TEST(test_boot_wake_grace_edge);
  RUN_TEST(test_boot_wake_mark_dropped_without_a_press);
  RUN_TEST(test_boot_wake_flag_clears_at_release);
  RUN_TEST(test_boot_wake_mark_slightly_ahead_of_now);
  RUN_TEST(test_boot_hold_wraps_with_millis);
  RUN_TEST(test_setup_idle_dims_then_sleeps);
  RUN_TEST(test_setup_idle_runtime_sleep_limit);
  RUN_TEST(test_setup_idle_never_sleeps_settings_or_busy);
  RUN_TEST(test_setup_idle_phone_defers_sleep);
  RUN_TEST(test_setup_idle_wraps_with_millis);
  RUN_TEST(test_no_stored_birthday_means_none);
  RUN_TEST(test_wifi_form_unchanged_password);
  RUN_TEST(test_wifi_form_other_network);
  RUN_TEST(test_wifi_form_errors);
  RUN_TEST(test_save_without_a_network);
  RUN_TEST(test_save_ignores_a_network);
  RUN_TEST(test_setup_start);
  RUN_TEST(test_setup_phase_table);
  RUN_TEST(test_code_path);
  RUN_TEST(test_page_open_defers_sleep);
  return UNITY_END();
}
