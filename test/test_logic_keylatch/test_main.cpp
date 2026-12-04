// Host tests: holding a C64 key for a number of keyboard scans
#include "KeyLatch.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

static const C64Key A{0xfd, 0xfb, 0x00, true, false};
static const C64Key F1{0xfe, 0xef, 0x01, true, false};

void test_idle_released() {
  KeyLatch l;
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc00());
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc01());
  TEST_ASSERT_EQUAL_HEX8(0, l.shiftctrl());
}
void test_held_for_given_scans() {
  KeyLatch l;
  l.press(A, 3);
  l.tick();
  l.tick();
  TEST_ASSERT_EQUAL_HEX8(0xfd, l.dc00());
  l.tick();
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc00());
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc01());
}
void test_shift_released_with_key() {
  KeyLatch l;
  l.press(F1, 1);
  TEST_ASSERT_EQUAL_HEX8(1, l.shiftctrl());
  l.tick();
  TEST_ASSERT_EQUAL_HEX8(0, l.shiftctrl());
}
void test_release_all_clears_immediately() {
  KeyLatch l;
  l.press(A, 100);
  l.releaseAll();
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc00());
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc01());
  TEST_ASSERT_EQUAL_HEX8(0, l.shiftctrl());
  l.tick();
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc00());
}
void test_invalid_key_ignored() {
  KeyLatch l;
  l.press(C64Key{0, 0, 0, false, false}, 5);
  TEST_ASSERT_EQUAL_HEX8(0xff, l.dc00());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_idle_released);
  RUN_TEST(test_held_for_given_scans);
  RUN_TEST(test_shift_released_with_key);
  RUN_TEST(test_release_all_clears_immediately);
  RUN_TEST(test_invalid_key_ignored);
  return UNITY_END();
}
