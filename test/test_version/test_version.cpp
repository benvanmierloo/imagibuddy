#include <unity.h>
#include <string.h>
#include "core/version.h"

using version::Version;
using version::newer;

void setUp(void) {}
void tearDown(void) {}

static bool ok(const char* s, Version& v) { return version::parse(s, strlen(s), v); }
static bool refused(const char* s) {
  Version v = {7, 8, 9};
  return !ok(s, v) && v.major == 7 && v.minor == 8 && v.patch == 9;   // and `out` is left alone
}
static void expect(const char* s, int major, int minor, int patch) {
  Version v = {0, 0, 0};
  TEST_ASSERT_TRUE_MESSAGE(ok(s, v), s);
  TEST_ASSERT_EQUAL(major, v.major);
  TEST_ASSERT_EQUAL(minor, v.minor);
  TEST_ASSERT_EQUAL(patch, v.patch);
}

// --- newer ---

void test_compares_by_number_not_by_text(void) {
  TEST_ASSERT_TRUE(newer({1, 10, 0}, {1, 9, 0}));
  TEST_ASSERT_FALSE(newer({1, 9, 0}, {1, 10, 0}));
}

void test_equal_is_not_newer(void) { TEST_ASSERT_FALSE(newer({1, 1, 1}, {1, 1, 1})); }

void test_each_part_decides(void) {
  TEST_ASSERT_TRUE(newer({2, 0, 0}, {1, 9, 9}));
  TEST_ASSERT_FALSE(newer({1, 9, 9}, {2, 0, 0}));
  TEST_ASSERT_TRUE(newer({1, 2, 0}, {1, 1, 9}));
  TEST_ASSERT_FALSE(newer({1, 1, 9}, {1, 2, 0}));
  TEST_ASSERT_TRUE(newer({1, 1, 2}, {1, 1, 1}));
  TEST_ASSERT_FALSE(newer({1, 1, 0}, {1, 1, 1}));
}

void test_none_known_is_never_newer(void) { TEST_ASSERT_FALSE(newer({0, 0, 0}, version::installed())); }

// --- parse ---

void test_accepts_versions(void) {
  expect("1.2.0", 1, 2, 0);
  expect("0.0.1", 0, 0, 1);
  expect("999.999.999", 999, 999, 999);
}

void test_accepts_trailing_line_ends(void) {
  expect("1.2.0\n", 1, 2, 0);
  expect("1.2.0\r\n", 1, 2, 0);
  expect("1.2.0 \n\n", 1, 2, 0);
}

void test_refuses_anything_else(void) {
  TEST_ASSERT_TRUE(refused(""));
  TEST_ASSERT_TRUE(refused("\n"));
  TEST_ASSERT_TRUE(refused("1.2"));
  TEST_ASSERT_TRUE(refused("1.2."));
  TEST_ASSERT_TRUE(refused("1..2"));
  TEST_ASSERT_TRUE(refused("1.2.3.4"));
  TEST_ASSERT_TRUE(refused("v1.2.0"));
  TEST_ASSERT_TRUE(refused("1.2.x"));
  TEST_ASSERT_TRUE(refused("1.2.0-beta"));
  TEST_ASSERT_TRUE(refused("-1.2.0"));
  TEST_ASSERT_TRUE(refused("1.2.1000"));
  TEST_ASSERT_TRUE(refused("1000.2.0"));
  TEST_ASSERT_TRUE(refused(" 1.2.0"));
  TEST_ASSERT_TRUE(refused("1.2.0\n1.3.0"));
  TEST_ASSERT_TRUE(refused("<!doctype html><html></html>"));
}

void test_reads_only_len_bytes(void) {
  Version v = {0, 0, 0};
  TEST_ASSERT_TRUE(version::parse("1.2.34junk", 5, v));   // no terminator needed
  TEST_ASSERT_EQUAL(3, v.patch);
  TEST_ASSERT_FALSE(version::parse("1.2.0", 4, v));
}

// --- the firmware's own ---

void test_fw_version_parses(void) {
  Version v = {0, 0, 0};
  TEST_ASSERT_TRUE(ok(FW_VERSION, v));
  const Version i = version::installed();
  TEST_ASSERT_EQUAL(v.major, i.major);
  TEST_ASSERT_EQUAL(v.minor, i.minor);
  TEST_ASSERT_EQUAL(v.patch, i.patch);
  TEST_ASSERT_TRUE(newer(i, {0, 0, 0}));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_compares_by_number_not_by_text);
  RUN_TEST(test_equal_is_not_newer);
  RUN_TEST(test_each_part_decides);
  RUN_TEST(test_none_known_is_never_newer);
  RUN_TEST(test_accepts_versions);
  RUN_TEST(test_accepts_trailing_line_ends);
  RUN_TEST(test_refuses_anything_else);
  RUN_TEST(test_reads_only_len_bytes);
  RUN_TEST(test_fw_version_parses);
  return UNITY_END();
}
