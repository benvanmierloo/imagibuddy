#include <unity.h>
#include <string.h>
#include <string>
#include "core/holidays.h"
#include "core/setup_rules.h"
#include "answers.h"

using namespace holidays;
using care::DateRange;

void setUp(void) {}
void tearDown(void) {}

static Record region(const char* cc, Kind k, const char* code) {
  Record r = {};
  strcpy(r.country, cc);
  r.kind = (uint8_t)k;
  strcpy(r.code, code);
  return r;
}
static Record found(std::initializer_list<DateRange> l) {
  Record r = region("BE", Kind::Group, "BE-NL");
  int n = 0;
  for (const DateRange& d : l) n = add(r.found, n, FOUND_MAX, d);
  r.count = (uint8_t)n;
  return r;
}
static care::Schedule typed(std::initializer_list<DateRange> l) {
  care::Schedule s = care::defaultSchedule();
  int n = 0;
  for (const DateRange& d : l) s.breaks[n++] = d;
  return s;
}
static int count(const care::Schedule& s) { int n = 0; while (n < care::MAX_BREAKS && s.breaks[n].from) n++; return n; }
static void eq(uint32_t from, uint32_t to, const DateRange& d) { TEST_ASSERT_EQUAL_UINT32(from, d.from); TEST_ASSERT_EQUAL_UINT32(to, d.to); }

// --- found and typed together ---
void test_merge(void) {
  const Record f = found({{20270208, 20270214}, {20261221, 20270103}, {20270701, 20270831}});
  care::Schedule s = typed({});
  merge(s, f);                                                   // nothing typed: all found ones, by date
  TEST_ASSERT_EQUAL(3, count(s));
  eq(20261221, 20270103, s.breaks[0]); eq(20270208, 20270214, s.breaks[1]); eq(20270701, 20270831, s.breaks[2]);

  s = typed({{20270315, 20270315}});
  merge(s, Record{});                                            // no region
  TEST_ASSERT_EQUAL(1, count(s));
  eq(20270315, 20270315, s.breaks[0]);

  merge(s, f);                                                   // beside the found ones: all count
  TEST_ASSERT_EQUAL(4, count(s));

  s = typed({{20270208, 20270212}});                             // a shorter one wins
  merge(s, f);
  TEST_ASSERT_EQUAL(3, count(s));
  TEST_ASSERT_TRUE(care::inBreak(s, 20270212));
  TEST_ASSERT_FALSE(care::inBreak(s, 20270213));
  TEST_ASSERT_TRUE(care::inBreak(s, 20270801));

  s = typed({{20270103, 20270208}});                             // over the edge of two: both are replaced
  merge(s, f);
  TEST_ASSERT_EQUAL(2, count(s));
  TEST_ASSERT_FALSE(care::inBreak(s, 20261225));
  TEST_ASSERT_FALSE(care::inBreak(s, 20270209));

  s = typed({{20270104, 20270207}});                             // it only touches them: nothing is replaced
  merge(s, f);
  TEST_ASSERT_EQUAL(4, count(s));
}

void test_a_full_schedule(void) {
  Record f = region("BE", Kind::Group, "BE-NL");
  for (uint32_t i = 0; i < 20; i++) f.count = (uint8_t)add(f.found, f.count, FOUND_MAX, {20270101 + i, 20270101 + i});
  TEST_ASSERT_EQUAL(16, f.count);                                // the first 16 by date
  eq(20270116, 20270116, f.found[15]);
  f.count = (uint8_t)add(f.found, f.count, FOUND_MAX, {20261221, 20261221});   // an earlier one pushes the last off
  TEST_ASSERT_EQUAL(16, f.count);
  eq(20261221, 20261221, f.found[0]); eq(20270115, 20270115, f.found[15]);
  care::Schedule s = typed({{20270401, 20270401}, {20270402, 20270402}, {20270403, 20270403}, {20270404, 20270404}, {20270405, 20270405}, {20270406, 20270406}});
  merge(s, f);
  TEST_ASSERT_EQUAL(care::MAX_BREAKS, count(s));
  TEST_ASSERT_TRUE(care::inBreak(s, 20270115));
}

void test_overlapping_found_ones_are_joined(void) {
  Record f = found({{20270601, 20270831}, {20270815, 20271031}, {20270110, 20270112}});
  TEST_ASSERT_EQUAL(2, f.count);
  eq(20270601, 20271031, f.found[1]);                            // 153 days once joined: fine
  TEST_ASSERT_TRUE(valid(f));
  f = found({{20270101, 20270102}, {20270105, 20270106}, {20270102, 20270105}});   // the third one bridges them
  TEST_ASSERT_EQUAL(1, f.count);
  eq(20270101, 20270106, f.found[0]);
  f = found({{20270101, 20270102}, {20270103, 20270104}});       // neighbours that only touch stay two
  TEST_ASSERT_EQUAL(2, f.count);
}

void test_home_on_a_found_day_and_at_school_the_day_after(void) {
  care::Schedule s = care::defaultSchedule();
  s.schoolDays = 0x3E;
  merge(s, found({{20270208, 20270210}}));
  TEST_ASSERT_FALSE(care::inSchool(s, 20270210, 3, 600));       // Wednesday 10:00
  TEST_ASSERT_TRUE(care::inSchool(s, 20270211, 4, 600));        // Thursday
}

void test_the_saved_settings_keep_their_size(void) {
  TEST_ASSERT_EQUAL(6, setup_rules::MAX_BREAKS);
  TEST_ASSERT_EQUAL(304, sizeof(setup_rules::SetupValues));
  TEST_ASSERT_EQUAL(280, sizeof(setup_rules::SetupValuesV1));
}

// --- the answer ---
static bool read(const std::string& s, Record& r, bool* refused = nullptr) {
  Parser p;
  for (char c : s) if (!p.feed(c)) break;
  const bool ok = p.finish(r);
  if (refused) *refused = p.refused();
  return ok;
}

void test_real_answers(void) {
  Record r = {};
  TEST_ASSERT_TRUE(read(BE_NL, r));
  TEST_ASSERT_EQUAL(6, r.count);
  eq(20261221, 20270103, r.found[0]); eq(20270701, 20270831, r.found[3]); eq(20271227, 20280109, r.found[5]);
  TEST_ASSERT_TRUE(read(BE_FR, r));
  TEST_ASSERT_EQUAL(4, r.count);
  eq(20270703, 20270703, r.found[3]);                            // only the start of the summer
  TEST_ASSERT_TRUE(read(NL_NO, r));                              // lines of up to 1,253 characters
  TEST_ASSERT_EQUAL(6, r.count);
  eq(20270710, 20270822, r.found[3]);
  TEST_ASSERT_TRUE(read(FR_BT, r));
  TEST_ASSERT_EQUAL(5, r.count);

  bool refused = true;
  TEST_ASSERT_FALSE(read(BE_DE, r, &refused));                   // a header only: no holidays, not a bad answer
  TEST_ASSERT_FALSE(refused);
  TEST_ASSERT_EQUAL(5, r.count);                                 // what was there stays
}

static const char HEAD[] = "Id,StartDate,EndDate,Type,Name,Comment\n";
static bool row(const char* rows) { Record r = {}; return read(std::string(HEAD) + rows, r); }

void test_answers_that_are_not_used(void) {
  bool refused = false;
  Record r = found({{20270101, 20270102}});
  TEST_ASSERT_FALSE(read("<!doctype html>\n<html><body>Hello, you</body></html>\n", r, &refused));
  TEST_ASSERT_TRUE(refused);
  TEST_ASSERT_FALSE(read("", r, &refused));
  TEST_ASSERT_TRUE(refused);
  TEST_ASSERT_EQUAL(1, r.count);

  TEST_ASSERT_TRUE(row("a,2027-02-08,2027-02-14,School,Carnival,"));
  TEST_ASSERT_TRUE(row("a,2027-02-08,2027-02-14,School,Carnival,\r\n\r\n"));
  TEST_ASSERT_FALSE(row("a,2027-02-31,2027-03-04,School,x,"));   // 31 February
  TEST_ASSERT_FALSE(row("a,2027-02-14,2027-02-08,School,x,"));   // reversed
  TEST_ASSERT_FALSE(row("a,2027-2-8,2027-02-14,School,x,"));
  TEST_ASSERT_FALSE(row("a,,2027-02-14,School,x,"));
  TEST_ASSERT_FALSE(row("a,2027-02-08T00:00:00,2027-02-14,School,x,"));
  TEST_ASSERT_TRUE(row("a,2027-05-01,2027-08-28,School,x,"));    // 120 days
  TEST_ASSERT_FALSE(row("a,2027-05-01,2027-08-29,School,x,"));   // 121
  TEST_ASSERT_FALSE(row("a,2027-02-08,2027-02-14,School,x,\nb,2027-05-01,2027-08-29,School,x,"));   // one bad line refuses all
}

void test_cut_off_answers(void) {
  const std::string all = BE_NL;
  Record r = {};
  const size_t last = all.rfind('\n');
  for (size_t n = last + 2; n < all.size() - 1; n++) {           // (all but the last comma: every column is there)
    if (read(all.substr(0, n), r)) { TEST_ASSERT_EQUAL_MESSAGE(0, n, "a cut line was used"); }
  }
  TEST_ASSERT_FALSE(row("a,2027-02-08,2027-02-14,School,\"x,"));  // cut inside quotes
}

void test_quotes(void) {
  Record r = {};
  TEST_ASSERT_TRUE(read(std::string(HEAD) + "a,2027-02-08,2027-02-14,School,\"x, \"\"y\"\"\",\"line one\nb,2027-13-01,line two\"\nc,2027-03-01,2027-03-02,School,z,", r));
  TEST_ASSERT_EQUAL(2, r.count);
}

void test_too_large(void) {
  Parser p;
  for (const char* c = HEAD; *c; c++) p.feed(*c);
  for (const char* c = "a,2027-02-08,2027-02-14,School,x,"; *c; c++) p.feed(*c);
  int n = 0;
  while (p.feed('x') && n < 100000) n++;
  TEST_ASSERT_LESS_THAN(65536, n);
  Record r = {};
  TEST_ASSERT_FALSE(p.finish(r));
}

// --- the address ---
void test_address(void) {
  char u[240];
  TEST_ASSERT_TRUE(address(region("BE", Kind::Group, "BE-NL"), "https://x/S", 20261223, u, sizeof(u)));
  TEST_ASSERT_EQUAL_STRING("https://x/S?countryIsoCode=BE&groupCode=BE-NL&validFrom=2026-12-23&validTo=2028-01-27&languageIsoCode=EN", u);
  TEST_ASSERT_TRUE(address(region("AT", Kind::Subdivision, "AT-K\xC3\x84"), "b", 20270101, u, sizeof(u)));
  TEST_ASSERT_EQUAL_STRING("b?countryIsoCode=AT&subdivisionCode=AT-K%C3%84&validFrom=2027-01-01&validTo=2028-02-05&languageIsoCode=EN", u);
  TEST_ASSERT_TRUE(address(region("LU", Kind::Country, "LU"), "b", 20270101, u, sizeof(u)));
  TEST_ASSERT_EQUAL_STRING("b?countryIsoCode=LU&validFrom=2027-01-01&validTo=2028-02-05&languageIsoCode=EN", u);
  TEST_ASSERT_FALSE(address(region("LU", Kind::Country, "LU"), "b", 20270101, u, 40));
}

// --- the setup page's fields ---
void test_form(void) {
  const Record none = {}, stored = found({{20261221, 20270103}});
  Record o = {};
  TEST_ASSERT_EQUAL((int)Action::Keep, (int)parse(nullptr, "2027-01-01/2027-01-02", stored, o));
  TEST_ASSERT_EQUAL((int)Action::Clear, (int)parse("", nullptr, stored, o));
  TEST_ASSERT_EQUAL((int)Action::New, (int)parse("BE|G|BE-NL", "2027-02-08/2027-02-14,2026-12-21/2027-01-03", none, o));
  TEST_ASSERT_EQUAL(2, o.count);
  eq(20261221, 20270103, o.found[0]);
  TEST_ASSERT_TRUE(valid(o));

  TEST_ASSERT_EQUAL((int)Action::Same, (int)parse("BE|G|BE-NL", "2027-02-08/2027-02-14", stored, o));
  TEST_ASSERT_EQUAL(1, o.count);
  eq(20270208, 20270214, o.found[0]);
  const char* const bad[] = {nullptr, "", "x", "2027-02-08/2027-02-14;", "2027-02-30/2027-03-01", "2027-02-14/2027-02-08", "2027-02-08/2027-02-14,2027-01-01/2027-12-31"};
  for (const char* d : bad) {
    TEST_ASSERT_EQUAL((int)Action::Same, (int)parse("BE|G|BE-NL", d, stored, o));   // the same region: its dates stay
    eq(20261221, 20270103, o.found[0]);
    TEST_ASSERT_EQUAL((int)Action::New, (int)parse("BE|G|BE-FR", d, stored, o));    // another: the old ones are gone
    TEST_ASSERT_EQUAL(0, o.count);
    TEST_ASSERT_EQUAL_UINT32(0, o.found[0].from);
    TEST_ASSERT_TRUE(valid(o));
  }
  TEST_ASSERT_EQUAL((int)Action::New, (int)parse("AT|S|AT-K\xC3\x84", nullptr, none, o));
  TEST_ASSERT_EQUAL((int)Action::New, (int)parse("LU|C|LU", nullptr, none, o));
  for (const char* r : {"BE", "BE|G", "BE|G|", "be|G|be-nl", "BE|X|BE-NL", "BE|G|NL-NO", "BE|C|BE-NL", "BE|G|BE", "BE|G|BE-123456789",
                        "BE|G|BE-N&x=1", "BE|G|BE-N L", "BEL|G|BE-NL", "BE|G|BE-NL|x"})
    TEST_ASSERT_EQUAL_MESSAGE((int)Action::Bad, (int)parse(r, nullptr, stored, o), r);
}

void test_a_loaded_record(void) {
  Record r = found({{20261221, 20270103}, {20270208, 20270214}});
  TEST_ASSERT_TRUE(valid(r));
  TEST_ASSERT_FALSE(valid(Record{}));
  Record x = r; x.count = 17; TEST_ASSERT_FALSE(valid(x));
  x = r; x.found[1].from = 20270103; TEST_ASSERT_FALSE(valid(x));
  x = r; x.found[0].to = 20270231; TEST_ASSERT_FALSE(valid(x));
  x = r; memset(x.code, 'A', sizeof(x.code)); TEST_ASSERT_FALSE(valid(x));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_merge);
  RUN_TEST(test_a_full_schedule);
  RUN_TEST(test_overlapping_found_ones_are_joined);
  RUN_TEST(test_home_on_a_found_day_and_at_school_the_day_after);
  RUN_TEST(test_the_saved_settings_keep_their_size);
  RUN_TEST(test_real_answers);
  RUN_TEST(test_answers_that_are_not_used);
  RUN_TEST(test_cut_off_answers);
  RUN_TEST(test_quotes);
  RUN_TEST(test_too_large);
  RUN_TEST(test_address);
  RUN_TEST(test_form);
  RUN_TEST(test_a_loaded_record);
  return UNITY_END();
}
