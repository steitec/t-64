// Host tests: click detection in menus (release of the opening press is ignored)
#include "ClickDetector.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_release_is_click() {
  ClickDetector c;
  c.reset(false);
  TEST_ASSERT_FALSE(c.update(true));
  TEST_ASSERT_TRUE(c.update(false));
}
void test_release_of_press_held_at_reset_is_ignored() {
  ClickDetector c;
  c.reset(true); // menu opened by a long press that is still held
  TEST_ASSERT_FALSE(c.update(true));
  TEST_ASSERT_FALSE(c.update(false));
  TEST_ASSERT_FALSE(c.update(true));
  TEST_ASSERT_TRUE(c.update(false)); // the next real click counts
}
void test_no_click_without_press() {
  ClickDetector c;
  c.reset(false);
  TEST_ASSERT_FALSE(c.update(false));
  TEST_ASSERT_FALSE(c.update(false));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_release_is_click);
  RUN_TEST(test_release_of_press_held_at_reset_is_ignored);
  RUN_TEST(test_no_click_without_press);
  return UNITY_END();
}
