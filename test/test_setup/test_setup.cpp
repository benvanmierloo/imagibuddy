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

void test_save_form_errors_and_unchanged_password(void) {
  setup_rules::SetupValues cur = setup_rules::emptyValues();
  strcpy(cur.ssid, "home");
  strcpy(cur.pass, "secret123");
  const Kv bad[] = {{"name", "Chlo\xF0\x9F\x98\x80"}, {"birth", "2015-02-31"}, {"ssid", "home"}, {"tz", "XST-1XDT,M3.5.0/2,M10.5.0/3"}, {nullptr, nullptr}};
  setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)bad}, cur, true);
  TEST_ASSERT_FALSE(r.ok);
  TEST_ASSERT_EQUAL_STRING("letters", r.err[setup_rules::F_NAME]);
  TEST_ASSERT_EQUAL_STRING("date", r.err[setup_rules::F_BIRTH]);
  const Kv good[] = {{"name", "Chlo\xC3\xAB"}, {"birth", "2015-06-21"}, {"ssid", "home"}, {"pass", ""}, {"tz", "XST-1XDT,M3.5.0/2,M10.5.0/3"}, {"tzIana", "Europe/Brussels"}, {"holiday", "1"}, {nullptr, nullptr}};
  r = setup_rules::parseForm({kvGet, (void*)good}, cur, true);
  TEST_ASSERT_TRUE(r.ok);
  TEST_ASSERT_EQUAL_STRING("secret123", r.v.pass);                               // empty = unchanged
  TEST_ASSERT_FALSE(r.netChanged);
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
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur, true);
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
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur, true);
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
  const setup_rules::FormResult r = setup_rules::parseForm({kvGet, (void*)form}, cur, true);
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

// D13: a short press does nothing, 4 s opens settings on release, 10 s opens the erase screen at once.
void test_boot_button_hold(void) {
  using setup_rules::BootAct;
  setup_rules::BootHold h;
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, true, 1000)));
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, false, 3500)));    // 2.5 s: nothing
  setup_rules::bootHoldStep(h, true, 10000);
  TEST_ASSERT_EQUAL(int(BootAct::Hint), int(setup_rules::bootHoldStep(h, true, 13000)));
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, true, 13050)));     // hint only once
  TEST_ASSERT_EQUAL(int(BootAct::Settings), int(setup_rules::bootHoldStep(h, false, 14000)));
  setup_rules::bootHoldStep(h, true, 20000);
  setup_rules::bootHoldStep(h, true, 23000);
  TEST_ASSERT_EQUAL(int(BootAct::Erase), int(setup_rules::bootHoldStep(h, true, 30000)));
  TEST_ASSERT_EQUAL(int(BootAct::None), int(setup_rules::bootHoldStep(h, false, 31000)));   // no settings after erase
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
  RUN_TEST(test_save_form_errors_and_unchanged_password);
  RUN_TEST(test_form_per_day_times_round_trip);
  RUN_TEST(test_form_without_days_keeps_per_day_values);
  RUN_TEST(test_form_one_bad_day_falls_back_alone);
  RUN_TEST(test_boot_button_hold);
  RUN_TEST(test_no_stored_birthday_means_none);
  return UNITY_END();
}
