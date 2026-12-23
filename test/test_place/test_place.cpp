#include <unity.h>
#include <string.h>
#include <string>
#include "core/place.h"

using namespace place;

void setUp(void) {}
void tearDown(void) {}

static const char GENT[] = "BE|Gent|Oost-Vlaanderen|9000|51.05|3.72";
static const Place NONE = {};
static Action go(const std::string& s, Place& p, const Place& stored = NONE) { return parse(s.c_str(), stored, p); }
static void bad(const std::string& s) {
  Place p = NONE;
  TEST_ASSERT_EQUAL_MESSAGE((int)Action::Bad, (int)go(s, p), s.c_str());
  TEST_ASSERT_EQUAL(0, p.country[0]);
}

void test_absent_empty_new_same(void) {
  Place p = NONE, q = NONE;
  TEST_ASSERT_EQUAL((int)Action::Keep, (int)parse(nullptr, NONE, p));
  TEST_ASSERT_EQUAL((int)Action::Clear, (int)go("", p));
  TEST_ASSERT_EQUAL((int)Action::New, (int)go(GENT, p));
  TEST_ASSERT_EQUAL_STRING("BE", p.country);  TEST_ASSERT_EQUAL_STRING("Gent", p.name);
  TEST_ASSERT_EQUAL_STRING("Oost-Vlaanderen", p.region); TEST_ASSERT_EQUAL_STRING("9000", p.postcode);
  TEST_ASSERT_EQUAL(5105, p.lat100); TEST_ASSERT_EQUAL(372, p.lon100);
  TEST_ASSERT_EQUAL((int)Action::Same, (int)go(GENT, q, p));
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("BE|Namur|Namen|5000|50.47|4.87", q, p));
}

void test_ranges(void) {
  Place p;
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("KE|Nairobi|||-1.28|36.82", p));
  TEST_ASSERT_EQUAL(-128, p.lat100); TEST_ASSERT_EQUAL(3682, p.lon100);
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("XX|A|||-90|-180", p));
  TEST_ASSERT_EQUAL(-9000, p.lat100); TEST_ASSERT_EQUAL(-18000, p.lon100);
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("XX|A|||0.5|-0.5", p));
  TEST_ASSERT_EQUAL(50, p.lat100); TEST_ASSERT_EQUAL(-50, p.lon100);
  bad("BE|Gent|||90.01|3.72"); bad("BE|Gent|||51.05|180.01"); bad("BE|Gent|||-90.01|3"); bad("BE|Gent|||51.05|-181");
  bad("BE|Gent||||3.72"); bad("BE|Gent|||51.05|"); bad("BE|Gent|||nan|3"); bad("BE|Gent|||51.056|3"); bad("BE|Gent|||51.|3"); bad("BE|Gent|||1e1|3");
  bad("BE|Gent|||51 |3"); bad("BE|Gent|||+51|3"); bad("BE|Gent|||9999999999|3");
}

void test_lengths_and_parts(void) {
  Place p;
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("BE|" + std::string(40, 'a') + "|||1|1", p));
  bad("BE|" + std::string(41, 'a') + "|||1|1");
  std::string e;
  for (int i = 0; i < 40; i++) e += "\xC3\xA9";                 // 40 times é = 80 bytes
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("BE|" + e + "|||1|1", p));
  bad("BE|" + e + "\xC3\xA9|||1|1");
  bad("BE|Gent|" + std::string(49, 'r') + "||1|1");
  bad("BE|Gent||" + std::string(13, '9') + "|1|1");
  bad("BE||||1|1");                                             // no name
  bad("BEL|Gent|||1|1"); bad("B|Gent|||1|1"); bad("be|Gent|||1|1"); bad("|Gent|||1|1"); bad("B1|Gent|||1|1");
  bad("BE|Gent"); bad("BE|Gent|||1"); bad("BE|Gent|||1|1|1"); bad(std::string(4000, '|')); bad(std::string(4000, 'x'));
}

void test_broken_text(void) {
  bad("BE|G\xC3|||1|1"); bad("BE|\xC3(|||1|1"); bad("BE|\x80|||1|1"); bad("BE|\xC0\x80|||1|1"); bad("BE|\xE0\x80\x80|||1|1");
  bad("BE|\xED\xA0\x80|||1|1"); bad("BE|\xF5\x80\x80\x80|||1|1"); bad("BE|\xF0\x9F\x98|||1|1"); bad("BE|\xFF|||1|1");
  bad("BE|Ge\nnt|||1|1"); bad("BE|Gent|\x01||1|1"); bad("BE|Gent||\xC2\x85|1|1");
  Place p;
  TEST_ASSERT_EQUAL((int)Action::New, (int)go("GR|\xCE\x91\xCE\xB8\xCE\xAE\xCE\xBD\xCE\xB1|||37.98|23.73", p));   // Αθήνα
}

void test_rounding_to_a_tenth(void) {
  TEST_ASSERT_EQUAL(511, tenths(5105)); TEST_ASSERT_EQUAL(510, tenths(5104)); TEST_ASSERT_EQUAL(37, tenths(372)); TEST_ASSERT_EQUAL(38, tenths(375));
  TEST_ASSERT_EQUAL(-13, tenths(-128)); TEST_ASSERT_EQUAL(-12, tenths(-125)); TEST_ASSERT_EQUAL(-13, tenths(-126)); TEST_ASSERT_EQUAL(0, tenths(-5));
  TEST_ASSERT_EQUAL(-1, tenths(-6)); TEST_ASSERT_EQUAL(0, tenths(0)); TEST_ASSERT_EQUAL(-1800, tenths(-18000));
}

void test_what_the_screen_can_draw(void) {
  TEST_ASSERT_TRUE(drawable("Li\xC3\xA8ge")); TEST_ASSERT_TRUE(drawable("'s-Hertogenbosch"));
  TEST_ASSERT_TRUE(drawable("Lomm\xE2\x80\x99s"));                               // a curly quote
  TEST_ASSERT_FALSE(drawable("\xC5\x81\xC3\xB3""d\xC5\xBA"));                    // Łódź
  TEST_ASSERT_FALSE(drawable("\xCE\x91")); TEST_ASSERT_FALSE(drawable("a\xC3"));
}

void test_a_loaded_record(void) {
  Place p;
  TEST_ASSERT_FALSE(valid(NONE));
  go(GENT, p);
  TEST_ASSERT_TRUE(valid(p));
  Place q = p; q.lat100 = 9001; TEST_ASSERT_FALSE(valid(q));
  q = p; memset(q.name, 'a', sizeof(q.name)); TEST_ASSERT_FALSE(valid(q));
  q = p; q.region[0] = '\x80'; TEST_ASSERT_FALSE(valid(q));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_absent_empty_new_same);
  RUN_TEST(test_ranges);
  RUN_TEST(test_lengths_and_parts);
  RUN_TEST(test_broken_text);
  RUN_TEST(test_rounding_to_a_tenth);
  RUN_TEST(test_what_the_screen_can_draw);
  RUN_TEST(test_a_loaded_record);
  return UNITY_END();
}
