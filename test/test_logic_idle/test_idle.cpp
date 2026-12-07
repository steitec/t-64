// Host tests: when the T-Deck falls asleep after inactivity
#include "IdleTimer.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_off_never_sleeps() {
  TEST_ASSERT_FALSE(sleepDue(10000000u, 0, 0));
}
void test_due_at_timeout() {
  TEST_ASSERT_TRUE(sleepDue(60000, 0, 1));
  TEST_ASSERT_FALSE(sleepDue(59999, 0, 1));
  TEST_ASSERT_TRUE(sleepDue(300000, 0, 5));
}
void test_wraparound() {
  TEST_ASSERT_FALSE(sleepDue(1000, 0xFFFFFFFFu - 58000, 1));
  TEST_ASSERT_TRUE(sleepDue(2000, 0xFFFFFFFFu - 58000, 1));
}
void test_latest_activity() {
  TEST_ASSERT_EQUAL_UINT32(900, latestActivity(1000, 100, 900, 500));
  TEST_ASSERT_EQUAL_UINT32(5, latestActivity(10, 0xFFFFFFF0u, 5, 0));
}

void test_activity_just_after_now_counts_as_now() {
  // a task stored millis() = now + 1 after now was read
  TEST_ASSERT_EQUAL_UINT32(1001, latestActivity(1000, 0, 1001, 0));
  TEST_ASSERT_FALSE(sleepDue(70000, latestActivity(70000, 0, 70001, 0), 1));
}
void test_busy_never_sleeps() {
  TEST_ASSERT_FALSE(shouldSleep(600000, 0, 1, true));
  TEST_ASSERT_TRUE(shouldSleep(600000, 0, 1, false));
  TEST_ASSERT_FALSE(shouldSleep(600000, 0, 0, false));
}
void test_future_timestamp_is_not_idle() {
  TEST_ASSERT_FALSE(sleepDue(70000, 70001, 1));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_off_never_sleeps);
  RUN_TEST(test_due_at_timeout);
  RUN_TEST(test_wraparound);
  RUN_TEST(test_latest_activity);
  RUN_TEST(test_activity_just_after_now_counts_as_now);
  RUN_TEST(test_busy_never_sleeps);
  RUN_TEST(test_future_timestamp_is_not_idle);
  return UNITY_END();
}
