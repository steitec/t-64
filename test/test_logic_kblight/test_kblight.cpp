// Host tests: keyboard light target (T-Keyboard firmware)
#include "KbLight.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_automatic_uses_level() {
  TEST_ASSERT_EQUAL_UINT8(127, kbLightTarget(true, 127, false, false, false));
}
void test_asleep_is_dark() {
  TEST_ASSERT_EQUAL_UINT8(0, kbLightTarget(true, 255, false, true, false));
  TEST_ASSERT_EQUAL_UINT8(0, kbLightTarget(false, 0, true, true, false));
}
void test_power_off_is_dark() {
  TEST_ASSERT_EQUAL_UINT8(0, kbLightTarget(true, 50, true, false, true));
}
void test_manual_follows_alt_b() {
  TEST_ASSERT_EQUAL_UINT8(127, kbLightTarget(false, 0, true, false, false));
  TEST_ASSERT_EQUAL_UINT8(0, kbLightTarget(false, 0, false, false, false));
}
void test_alt_b_only_manual() {
  TEST_ASSERT_FALSE(kbAltBToggles(true));
  TEST_ASSERT_TRUE(kbAltBToggles(false));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_automatic_uses_level);
  RUN_TEST(test_asleep_is_dark);
  RUN_TEST(test_power_off_is_dark);
  RUN_TEST(test_manual_follows_alt_b);
  RUN_TEST(test_alt_b_only_manual);
  return UNITY_END();
}
