#include <unity.h>
#include "core/rest.h"

void setUp(void) {}
void tearDown(void) {}

static const uint8_t STEPS = 24;   // actionbar::REST_STEPS (15 degrees each)

void test_rest_ready_before_any_start(void) {
  Rest r;
  TEST_ASSERT_TRUE(r.ready(0));
  TEST_ASSERT_TRUE(r.ready(123456));
  TEST_ASSERT_EQUAL_UINT8(STEPS, r.progress(123456, STEPS));
}

void test_rest_not_ready_at_10_s(void) {
  Rest r;
  r.start(5000, FEED_REST_MS);
  TEST_ASSERT_FALSE(r.ready(5000));
  TEST_ASSERT_FALSE(r.ready(5000 + 10000));
}

void test_rest_ready_at_exactly_the_length(void) {
  Rest feed, drink;
  feed.start(1000, FEED_REST_MS);
  drink.start(1000, DRINK_REST_MS);
  TEST_ASSERT_FALSE(feed.ready(1000 + FEED_REST_MS - 1));
  TEST_ASSERT_TRUE(feed.ready(1000 + FEED_REST_MS));
  TEST_ASSERT_FALSE(drink.ready(1000 + DRINK_REST_MS - 1));
  TEST_ASSERT_TRUE(drink.ready(1000 + DRINK_REST_MS));
}

void test_rest_lengths(void) {
  TEST_ASSERT_EQUAL_UINT32(5u * 60u * 1000u, FEED_REST_MS);
  TEST_ASSERT_EQUAL_UINT32(3u * 60u * 1000u, DRINK_REST_MS);
}

void test_rest_progress_0_to_24(void) {
  Rest r;
  r.start(0, FEED_REST_MS);
  TEST_ASSERT_EQUAL_UINT8(0, r.progress(0, STEPS));
  TEST_ASSERT_EQUAL_UINT8(0, r.progress(FEED_REST_MS / 24 - 1, STEPS));   // rounded down
  TEST_ASSERT_EQUAL_UINT8(1, r.progress(FEED_REST_MS / 24, STEPS));
  TEST_ASSERT_EQUAL_UINT8(12, r.progress(FEED_REST_MS / 2, STEPS));
  TEST_ASSERT_EQUAL_UINT8(23, r.progress(FEED_REST_MS - 1, STEPS));
  TEST_ASSERT_EQUAL_UINT8(24, r.progress(FEED_REST_MS, STEPS));
  TEST_ASSERT_EQUAL_UINT8(24, r.progress(FEED_REST_MS + 99999, STEPS));
  uint8_t prev = 0;   // never goes backwards
  for (uint32_t t = 0; t <= FEED_REST_MS; t += 1000) {
    const uint8_t p = r.progress(t, STEPS);
    TEST_ASSERT_TRUE(p >= prev);
    TEST_ASSERT_TRUE(p <= STEPS);
    prev = p;
  }
}

void test_rest_millis_wraparound(void) {
  Rest r;
  const uint32_t start = UINT32_MAX - 60000;   // 1 min before millis() wraps
  r.start(start, DRINK_REST_MS);
  TEST_ASSERT_FALSE(r.ready(start + 10000));
  TEST_ASSERT_FALSE(r.ready(100));                          // past the wrap, ~1 min in
  TEST_ASSERT_EQUAL_UINT8(8, r.progress(start + DRINK_REST_MS / 3, STEPS));   // wraps: 60 s in, 1/3
  TEST_ASSERT_FALSE(r.ready(start + DRINK_REST_MS - 1));
  TEST_ASSERT_TRUE(r.ready(start + DRINK_REST_MS));          // = 119999 after the wrap
  TEST_ASSERT_EQUAL_UINT8(24, r.progress(start + DRINK_REST_MS, STEPS));
}

void test_rest_clear_if_ready(void) {
  Rest r;
  r.start(0, DRINK_REST_MS);
  r.clearIfReady(1000);
  TEST_ASSERT_FALSE(r.ready(1000));   // still resting: kept
  r.clearIfReady(DRINK_REST_MS);
  TEST_ASSERT_EQUAL_UINT32(0, r.lenMs);
  TEST_ASSERT_TRUE(r.ready(DRINK_REST_MS + UINT32_MAX / 2));   // cleared: no wrap back into resting
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_rest_ready_before_any_start);
  RUN_TEST(test_rest_not_ready_at_10_s);
  RUN_TEST(test_rest_ready_at_exactly_the_length);
  RUN_TEST(test_rest_lengths);
  RUN_TEST(test_rest_progress_0_to_24);
  RUN_TEST(test_rest_millis_wraparound);
  RUN_TEST(test_rest_clear_if_ready);
  return UNITY_END();
}
