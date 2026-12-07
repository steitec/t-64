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

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_off_never_sleeps);
  RUN_TEST(test_due_at_timeout);
  RUN_TEST(test_wraparound);
  RUN_TEST(test_latest_activity);
  return UNITY_END();
}
