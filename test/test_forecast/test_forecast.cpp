#include <unity.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include "core/forecast.h"

using namespace forecast;

void setUp(void) {}
void tearDown(void) {}

// 2026-12-23 13:00 UTC, the first hour of the answer below (a real one's shape: position, empty line, hours).
static const int64_t T0 = 1798030800;
static const char HEAD[] =
    "latitude,longitude,elevation,utc_offset_seconds,timezone,timezone_abbreviation\n51.106,3.712,4.0,0,GMT,GMT\n\n"
    "time,weather_code (wmo code),temperature_2m (\xC2\xB0""C),wind_gusts_10m (km/h)\n";

static std::string row(int64_t t, int code, float temp, float gust) {
  char b[64];
  snprintf(b, sizeof(b), "%lld,%d,%.1f,%.1f\n", (long long)t, code, (double)temp, (double)gust);
  return b;
}
static std::string answer(int hours) {
  std::string s = HEAD;
  for (int i = 0; i < hours; i++) s += row(T0 + i * 3600, i % 4, 7.4f - i * 0.3f, i == 5 ? 45.0f : 44.9f);
  return s;
}
static bool parse(const std::string& s, Forecast& f) {
  Parser p;
  for (char c : s) if (!p.feed(c)) return false;
  return p.finish(511, 37, f);
}
static void refused(const std::string& s) {
  Forecast f = {};
  f.count = 77;
  TEST_ASSERT_FALSE_MESSAGE(parse(s, f), s.substr(0, 60).c_str());
  TEST_ASSERT_EQUAL(77, f.count);          // untouched
}

void test_reads_an_answer(void) {
  Forecast f;
  TEST_ASSERT_TRUE(parse(answer(54), f));
  TEST_ASSERT_EQUAL(54, f.count);
  TEST_ASSERT_EQUAL_UINT32(T0 / 3600, f.firstHour);
  TEST_ASSERT_EQUAL(511, f.lat10); TEST_ASSERT_EQUAL(37, f.lon10);
  TEST_ASSERT_EQUAL((int)Sky::Clear, f.sky[0]); TEST_ASSERT_EQUAL((int)Sky::Clear, f.sky[1]);
  TEST_ASSERT_EQUAL((int)Sky::Few, f.sky[2]);   TEST_ASSERT_EQUAL((int)Sky::Overcast, f.sky[3]);
  TEST_ASSERT_EQUAL((int)Sky::Clear | WINDY, f.sky[5]);
  TEST_ASSERT_EQUAL(7, f.temp[0]);         // 7.4
  TEST_ASSERT_EQUAL(-8, f.temp[53]);       // 7.4 - 15.9 = -8.5 -> -8 (half up)
  TEST_ASSERT_TRUE(valid(f));
}

void test_the_end_of_the_answer(void) {
  Forecast f;
  std::string s = answer(24);
  TEST_ASSERT_TRUE(parse(s, f));                          // 24 is enough
  s.pop_back();
  TEST_ASSERT_TRUE(parse(s, f));                          // no line end after the last hour
  TEST_ASSERT_EQUAL(24, f.count);
  std::string crlf;
  for (char c : answer(30)) { if (c == '\n') crlf += '\r'; crlf += c; }
  TEST_ASSERT_TRUE(parse(crlf, f));
  refused(answer(30) + "17980");                          // cut off inside a line
  refused(answer(23));
}

void test_strange_answers_are_refused(void) {
  refused("");
  refused("<!doctype html>\n<html><body>Sign in to the hotel Wi-Fi</body></html>\n");
  refused("{\"error\":true,\"reason\":\"Latitude must be in range of -90 to 90\"}");
  refused(HEAD);
  refused(answer(55));                                    // more hours than asked for
  refused(answer(10) + row(T0 + 11 * 3600, 0, 5, 10) + "");              // a gap
  refused(answer(30) + row(T0 + 29 * 3600, 0, 5, 10));    // the same hour twice
  refused(answer(30) + "\nNot a number,3,4.0,5.0\n");
  refused(std::string(400, 'x') + "\n" + answer(30));     // a line longer than any of the real ones
  const std::string H = answer(24);
  const std::string t = std::to_string(T0 + 24 * 3600);
  for (const char* tail : {",,4.0,5.0\n", ",nan,4.0,5.0\n", ",3,,5.0\n", ",3,4.0\n", ",3,4.0,5.0,6\n", ",3,4.0,\n", ",3.5,4.0,5.0\n", ",3,4.,5.0\n",
                           ",3,1e3,5.0\n", ",3,99.0,5.0\n", ",100,4.0,5.0\n", ",-1,4.0,5.0\n", ", 3,4.0,5.0\n", ",3,4.0,-1.0\n", ",999999999999999999999,4.0,5.0\n"})
    refused(H + t + tail);
  refused(H + std::to_string(T0 + 24 * 3600 + 60) + ",3,4.0,5.0\n");   // not on the hour
}

void test_every_group_of_weather_codes(void) {
  struct { int code; Sky sky; } C[] = {{0, Sky::Clear}, {1, Sky::Clear}, {2, Sky::Few}, {3, Sky::Overcast}, {45, Sky::Overcast}, {48, Sky::Overcast},
    {51, Sky::Rain}, {57, Sky::Rain}, {61, Sky::Rain}, {67, Sky::Rain}, {71, Sky::Snow}, {77, Sky::Snow}, {80, Sky::Rain}, {82, Sky::Rain},
    {85, Sky::Snow}, {86, Sky::Snow}, {95, Sky::Rain}, {96, Sky::Rain}, {99, Sky::Rain}, {4, Sky::Overcast}, {68, Sky::Overcast}, {90, Sky::Overcast}};
  for (auto& c : C) TEST_ASSERT_EQUAL_MESSAGE((int)c.sky, (int)skyOf(c.code), std::to_string(c.code).c_str());
}

static Forecast of(const char* letters, int8_t temp = 12) {
  Forecast f;
  TEST_ASSERT_TRUE(fromLetters(letters, T0, temp, 511, 37, f));
  return f;
}
static const int DAY = 3 * 60, TZ = 60;    // Belgian winter: T0 is 14:00
static Look at(const Forecast& f, int hour, int min = 0, bool night = false, bool sunUp = true) {
  return look(f, T0 + hour * 3600 + min * 60, TZ, DAY, night, sunUp);
}

void test_the_edges_of_the_covered_time(void) {
  const Forecast f = of("C");
  TEST_ASSERT_FALSE(look(f, T0 - 1, TZ, DAY, false, true).covered);
  TEST_ASSERT_TRUE(at(f, 0).covered);
  TEST_ASSERT_TRUE(at(f, 53, 59).covered);
  TEST_ASSERT_FALSE(at(f, 54).covered);
  TEST_ASSERT_FALSE(look(Forecast{}, T0, TZ, DAY, false, true).covered);
  TEST_ASSERT_FALSE(look(f, 0, TZ, DAY, false, true).covered);          // no clock
  TEST_ASSERT_TRUE(covers(f, T0)); TEST_ASSERT_FALSE(covers(f, T0 + 54 * 3600));
}

void test_the_hour_changes_the_grove(void) {
  const Forecast f = of("CRO");
  TEST_ASSERT_FALSE(at(f, 0, 59).falling);
  const Look r = at(f, 1);
  TEST_ASSERT_TRUE(r.falling && r.puddle && !r.pile && !r.rainbow && !r.blowing);
  TEST_ASSERT_EQUAL((int)Sky::Rain, (int)r.sky);
  TEST_ASSERT_EQUAL((int)Sky::Overcast, (int)at(f, 2).sky);
}

void test_the_puddle_stays_one_hour(void) {
  const Forecast f = of("RCCC");
  TEST_ASSERT_TRUE(at(f, 1, 20).puddle);
  TEST_ASSERT_FALSE(at(f, 1, 20).falling);
  TEST_ASSERT_FALSE(at(f, 2).puddle);
}

void test_the_pile_stays_until_the_next_grove_day(void) {
  const Forecast f = of("SCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC");   // snow at 14:00 local
  TEST_ASSERT_TRUE(at(f, 0).pile && at(f, 0).falling);
  TEST_ASSERT_TRUE(at(f, 7).pile);                        // 21:00
  TEST_ASSERT_TRUE(at(f, 12, 59).pile);                   // 02:59, still the same grove day
  TEST_ASSERT_FALSE(at(f, 13).pile);                      // 03:00
  const Look rain = at(of("SR"), 1);                      // one place: the pile stays under the rain
  TEST_ASSERT_TRUE(rain.pile && !rain.puddle && rain.falling);
}

void test_rainbow_after_rain_by_day(void) {
  TEST_ASSERT_TRUE(at(of("RF"), 1).rainbow);
  TEST_ASSERT_TRUE(at(of("RF"), 1).puddle);
  TEST_ASSERT_TRUE(at(of("RC"), 1).rainbow);
  TEST_ASSERT_FALSE(at(of("RC"), 1, 0, false, false).rainbow);   // the sun is down
  TEST_ASSERT_FALSE(at(of("RO"), 1).rainbow);
  TEST_ASSERT_FALSE(at(of("SC"), 1).rainbow);
  TEST_ASSERT_FALSE(at(of("RCC"), 2).rainbow);
  TEST_ASSERT_TRUE(at(of("RC"), 1, 0, true, true).rainbow);      // a summer evening: bedtime, but the sun is up
}

void test_wind_with_and_without_rain(void) {
  const Look dry = at(of("W"), 0);
  TEST_ASSERT_TRUE(dry.windy && dry.blowing && !dry.falling);
  Forecast f = of("R");
  f.sky[0] |= WINDY;
  const Look wet = at(f, 0);
  TEST_ASSERT_TRUE(wet.windy && wet.falling && !wet.blowing);
}

void test_nothing_falls_or_lies_at_night(void) {
  for (const char* w : {"R", "S", "W"}) {
    const Look l = at(of(w), 0, 0, true, false);
    TEST_ASSERT_TRUE(l.covered && !l.falling && !l.blowing && !l.puddle && !l.pile);
  }
  TEST_ASSERT_EQUAL((int)Sky::Rain, (int)at(of("R"), 0, 0, true, false).sky);     // but the sky stays grey
}

void test_the_day_maximum_is_kept(void) {
  Forecast f = of("C");
  for (int i = 0; i < f.count; i++) f.temp[i] = (int8_t)(i < 3 ? 26 - i : 10);
  f.temp[10] = 30;                                        // 00:00, tomorrow's
  int c = 0; bool changed = false;
  TEST_ASSERT_TRUE(dayMax(f, T0, TZ, 500, c, changed));
  TEST_ASSERT_TRUE(changed); TEST_ASSERT_EQUAL(26, c);
  TEST_ASSERT_TRUE(dayMax(f, T0 + 6 * 3600, TZ, 500, c, changed));                // an evening restart
  TEST_ASSERT_FALSE(changed); TEST_ASSERT_EQUAL(26, c);
  TEST_ASSERT_TRUE(dayMax(f, T0 + 20 * 3600, TZ, 501, c, changed));               // the next grove day
  TEST_ASSERT_TRUE(changed); TEST_ASSERT_EQUAL(10, c);
  TEST_ASSERT_FALSE(dayMax(f, T0 + 60 * 3600, TZ, 502, c, changed));
}

void test_snow_tomorrow_between_wake_and_bed(void) {
  const int WAKE = 7 * 60, BED = 20 * 60;
  Forecast f = of("C");
  auto snowAt = [&](int i) { Forecast g = f; g.sky[i] = (uint8_t)Sky::Snow; return snowTomorrow(g, T0 + 4 * 3600 + 1800, TZ, WAKE, BED); };   // 18:30
  TEST_ASSERT_TRUE(snowAt(20));                           // 10:00
  TEST_ASSERT_FALSE(snowAt(5));                           // 19:00 today
  TEST_ASSERT_FALSE(snowAt(16));                          // 06:00
  TEST_ASSERT_TRUE(snowAt(17));                           // 07:00
  TEST_ASSERT_TRUE(snowAt(29));                           // 19:00
  TEST_ASSERT_FALSE(snowAt(30));                          // 20:00
  TEST_ASSERT_FALSE(snowAt(44));                          // the day after
}

void test_records_and_letters(void) {
  Forecast f = of("CFORSW");
  TEST_ASSERT_TRUE(valid(f));
  TEST_ASSERT_EQUAL((int)Sky::Few | WINDY, f.sky[5]); TEST_ASSERT_EQUAL((int)Sky::Clear, f.sky[6]);
  f.sky[3] = 5;    TEST_ASSERT_FALSE(valid(f));
  f.sky[3] = 0; f.count = 23; TEST_ASSERT_FALSE(valid(f));
  f.count = 55;    TEST_ASSERT_FALSE(valid(f));
  TEST_ASSERT_FALSE(valid(Forecast{}));
  TEST_ASSERT_FALSE(fromLetters("CX", T0, 0, 0, 0, f));
  TEST_ASSERT_FALSE(fromLetters("", T0, 0, 0, 0, f));
}

void test_weather_thoughts(void) {
  const ThoughtIn none = {true, 12, true, true, false, false, true, 12 * 60, 20 * 60};
  ThoughtIn t = none;
  TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
  t.maxC = 5; TEST_ASSERT_EQUAL((int)Thought::Beanie, (int)thought(t));
  t.beanie = false; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));     // not owned, or worn now
  t = none; t.maxC = 6; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
  t.maxC = 24; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
  t.maxC = 25; TEST_ASSERT_EQUAL((int)Thought::SunHat, (int)thought(t));
  t.hatTurn = false; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));    // the idea's turn
  t.hatTurn = true; t.sunHat = false; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
  t = none; t.maxC = -3; t.hasMax = false; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
}

void test_the_snow_cloud_once_before_bedtime(void) {
  ThoughtIn t = {true, 2, true, false, true, false, false, 18 * 60, 20 * 60};
  TEST_ASSERT_EQUAL((int)Thought::Snow, (int)thought(t));                       // ahead of the hat's turn
  t.nowMin = 18 * 60 - 1; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
  t.nowMin = 20 * 60 - 1; TEST_ASSERT_EQUAL((int)Thought::Snow, (int)thought(t));
  t.nowMin = 20 * 60; TEST_ASSERT_EQUAL((int)Thought::None, (int)thought(t));
  t.nowMin = 19 * 60; t.snowTold = true; t.hatTurn = true;
  TEST_ASSERT_EQUAL((int)Thought::Beanie, (int)thought(t));                     // told: the hat again
  t.snowTold = false; t.snowTomorrow = false; TEST_ASSERT_EQUAL((int)Thought::Beanie, (int)thought(t));
  t.snowTomorrow = true; t.nowMin = 23 * 60 + 30; t.bedMin = 30;                 // bedtime after midnight
  TEST_ASSERT_EQUAL((int)Thought::Snow, (int)thought(t));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_weather_thoughts);
  RUN_TEST(test_the_snow_cloud_once_before_bedtime);
  RUN_TEST(test_reads_an_answer);
  RUN_TEST(test_the_end_of_the_answer);
  RUN_TEST(test_strange_answers_are_refused);
  RUN_TEST(test_every_group_of_weather_codes);
  RUN_TEST(test_the_edges_of_the_covered_time);
  RUN_TEST(test_the_hour_changes_the_grove);
  RUN_TEST(test_the_puddle_stays_one_hour);
  RUN_TEST(test_the_pile_stays_until_the_next_grove_day);
  RUN_TEST(test_rainbow_after_rain_by_day);
  RUN_TEST(test_wind_with_and_without_rain);
  RUN_TEST(test_nothing_falls_or_lies_at_night);
  RUN_TEST(test_the_day_maximum_is_kept);
  RUN_TEST(test_snow_tomorrow_between_wake_and_bed);
  RUN_TEST(test_records_and_letters);
  return UNITY_END();
}
