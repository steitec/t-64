// Host tests for the trackball -> joystick logic
#include "TrackballLogic.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

static const uint8_t UP = 1 << 0, DOWN = 1 << 1, LEFT = 1 << 2, RIGHT = 1 << 3,
                     FIRE = 1 << 4;
static bool active(uint8_t bits, uint8_t mask) { return (bits & mask) == 0; }

void test_idle_is_ff() {
  TrackballLogic t;
  TEST_ASSERT_EQUAL_HEX8(0xff, t.joyBits(0));
}
void test_pulse_up_active_within_hold() {
  TrackballLogic t(120);
  t.pulse(TbDir::Up, 0);
  TEST_ASSERT_EQUAL_HEX8(0xff & ~UP, t.joyBits(100));
}
void test_released_after_hold() {
  TrackballLogic t(120);
  t.pulse(TbDir::Up, 0);
  TEST_ASSERT_EQUAL_HEX8(0xff, t.joyBits(121));
}
void test_repeat_pulse_extends() {
  TrackballLogic t(120);
  t.pulse(TbDir::Left, 0);
  t.pulse(TbDir::Left, 100);
  TEST_ASSERT_TRUE(active(t.joyBits(200), LEFT));
  TEST_ASSERT_FALSE(active(t.joyBits(221), LEFT));
}
void test_opposite_cancels_immediately() {
  TrackballLogic t(120);
  t.pulse(TbDir::Up, 0);
  t.pulse(TbDir::Down, 10);
  uint8_t b = t.joyBits(11);
  TEST_ASSERT_TRUE(active(b, DOWN));
  TEST_ASSERT_FALSE(active(b, UP));
}
void test_diagonal_up_right() {
  TrackballLogic t(120);
  t.pulse(TbDir::Up, 0);
  t.pulse(TbDir::Right, 5);
  TEST_ASSERT_EQUAL_HEX8(0xff & ~UP & ~RIGHT, t.joyBits(50));
}
void test_short_click_is_fire() {
  TrackballLogic t(120, 1000);
  t.button(true, 0);
  TEST_ASSERT_TRUE(active(t.joyBits(10), FIRE));
  t.button(false, 200);
  TEST_ASSERT_FALSE(active(t.joyBits(201), FIRE));
  TEST_ASSERT_FALSE(t.takeMenuRequest());
}
void test_long_click_requests_menu_once_and_releases_fire() {
  TrackballLogic t(120, 1000);
  t.button(true, 0);
  TEST_ASSERT_TRUE(active(t.joyBits(999), FIRE));
  TEST_ASSERT_FALSE(active(t.joyBits(1000), FIRE));
  TEST_ASSERT_TRUE(t.takeMenuRequest());
  TEST_ASSERT_FALSE(t.takeMenuRequest());
  t.button(false, 1500);
  TEST_ASSERT_FALSE(t.takeMenuRequest());
  TEST_ASSERT_EQUAL_HEX8(0xff, t.joyBits(1501));
}
void test_fire_stays_released_until_button_up_after_menu() {
  TrackballLogic t(120, 1000);
  t.button(true, 0);
  t.joyBits(1000);
  t.takeMenuRequest();
  TEST_ASSERT_FALSE(active(t.joyBits(1200), FIRE));
}
void test_rapid_alternation_never_both_opposites() {
  TrackballLogic t(120);
  for (uint32_t ms = 0; ms < 200; ms += 3) {
    t.pulse((ms / 3) % 2 ? TbDir::Left : TbDir::Right, ms);
    uint8_t b = t.joyBits(ms + 1);
    TEST_ASSERT_FALSE(active(b, LEFT) && active(b, RIGHT));
  }
}
void test_set_hold_ms() {
  TrackballLogic t(120);
  t.setHoldMs(60);
  t.pulse(TbDir::Up, 0);
  TEST_ASSERT_TRUE(active(t.joyBits(59), UP));
  TEST_ASSERT_FALSE(active(t.joyBits(61), UP));
}
void test_millis_wraparound() {
  TrackballLogic t(120);
  t.pulse(TbDir::Up, 0xffffffe0u);
  TEST_ASSERT_TRUE(active(t.joyBits(10), UP)); // 42 ms later after wrap
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_idle_is_ff);
  RUN_TEST(test_pulse_up_active_within_hold);
  RUN_TEST(test_released_after_hold);
  RUN_TEST(test_repeat_pulse_extends);
  RUN_TEST(test_opposite_cancels_immediately);
  RUN_TEST(test_diagonal_up_right);
  RUN_TEST(test_short_click_is_fire);
  RUN_TEST(test_long_click_requests_menu_once_and_releases_fire);
  RUN_TEST(test_fire_stays_released_until_button_up_after_menu);
  RUN_TEST(test_rapid_alternation_never_both_opposites);
  RUN_TEST(test_set_hold_ms);
  RUN_TEST(test_millis_wraparound);
  return UNITY_END();
}
