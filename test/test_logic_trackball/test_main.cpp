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
  t.pulse(TbDir::Left, 110); // slow: plain hold again
  TEST_ASSERT_TRUE(active(t.joyBits(220), LEFT));
  TEST_ASSERT_FALSE(active(t.joyBits(231), LEFT));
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

void test_fast_pulses_hold_longer() {
  TrackballLogic t(40);
  t.pulse(TbDir::Right, 0);
  TEST_ASSERT_FALSE(active(t.joyBits(41), RIGHT)); // single pulse: short
  t.pulse(TbDir::Right, 80);                       // fast follow-up
  TEST_ASSERT_TRUE(active(t.joyBits(80 + 150), RIGHT));
  TEST_ASSERT_FALSE(active(t.joyBits(80 + 151), RIGHT));
}
void test_slow_pulses_stay_short() {
  TrackballLogic t(40);
  t.pulse(TbDir::Right, 0);
  t.pulse(TbDir::Right, 101);
  TEST_ASSERT_FALSE(active(t.joyBits(101 + 41), RIGHT));
}
void test_fast_hold_never_shorter_than_setting() {
  TrackballLogic t(200);
  t.pulse(TbDir::Up, 0);
  t.pulse(TbDir::Up, 50);
  TEST_ASSERT_TRUE(active(t.joyBits(250), UP));
}
void test_other_direction_does_not_count_as_fast() {
  TrackballLogic t(40);
  t.pulse(TbDir::Up, 0);
  t.pulse(TbDir::Right, 50);
  TEST_ASSERT_FALSE(active(t.joyBits(50 + 41), RIGHT));
}
void test_first_pulse_after_wrap_is_short() {
  TrackballLogic t(40);
  t.pulse(TbDir::Up, 50); // no earlier pulse: never fast
  TEST_ASSERT_FALSE(active(t.joyBits(91), UP));
}

void test_key_fire_is_short_fire() {
  TrackballLogic t;
  t.keyFire(100);
  TEST_ASSERT_TRUE(active(t.joyBits(100), FIRE));
  TEST_ASSERT_TRUE(active(t.joyBits(100 + TrackballLogic::KEY_FIRE_MS), FIRE));
  TEST_ASSERT_FALSE(active(t.joyBits(101 + TrackballLogic::KEY_FIRE_MS), FIRE));
}
void test_key_fire_keeps_direction() {
  TrackballLogic t(120);
  t.pulse(TbDir::Left, 0);
  t.keyFire(10);
  TEST_ASSERT_EQUAL_HEX8(0xff & ~LEFT & ~FIRE, t.joyBits(20));
}
void test_key_fire_does_not_open_menu() {
  TrackballLogic t;
  t.keyFire(0);
  t.joyBits(5000);
  TEST_ASSERT_FALSE(t.takeMenuRequest());
}
void test_key_fire_repeat_extends() {
  TrackballLogic t;
  t.keyFire(0);
  t.keyFire(40);
  TEST_ASSERT_TRUE(active(t.joyBits(40 + TrackballLogic::KEY_FIRE_MS), FIRE));
}
void test_key_fire_after_wrap() {
  TrackballLogic t;
  t.keyFire(0xfffffff0u);
  TEST_ASSERT_TRUE(active(t.joyBits(0x10), FIRE));
  TEST_ASSERT_FALSE(active(t.joyBits(0x10 + TrackballLogic::KEY_FIRE_MS), FIRE));
}

// T-Keyboard firmware: fire held exactly as long as the key
void test_key_fire_hold_down_up() {
  TrackballLogic t;
  t.keyFireHold(true);
  TEST_ASSERT_TRUE(active(t.joyBits(0), FIRE));
  TEST_ASSERT_TRUE(active(t.joyBits(500), FIRE));
  TEST_ASSERT_TRUE(active(t.joyBits(5000), FIRE));
  t.keyFireHold(false);
  TEST_ASSERT_FALSE(active(t.joyBits(5001), FIRE));
}
void test_key_fire_hold_does_not_open_menu() {
  TrackballLogic t;
  t.keyFireHold(true);
  t.joyBits(0);
  t.joyBits(3000);
  TEST_ASSERT_FALSE(t.takeMenuRequest());
}
void test_key_fire_pulse_unchanged() {
  TrackballLogic t;
  t.keyFireHold(true);
  t.keyFireHold(false);
  t.keyFire(100);
  TEST_ASSERT_TRUE(active(t.joyBits(100 + TrackballLogic::KEY_FIRE_MS), FIRE));
  TEST_ASSERT_FALSE(active(t.joyBits(101 + TrackballLogic::KEY_FIRE_MS), FIRE));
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
  RUN_TEST(test_fast_pulses_hold_longer);
  RUN_TEST(test_slow_pulses_stay_short);
  RUN_TEST(test_fast_hold_never_shorter_than_setting);
  RUN_TEST(test_other_direction_does_not_count_as_fast);
  RUN_TEST(test_first_pulse_after_wrap_is_short);
  RUN_TEST(test_key_fire_is_short_fire);
  RUN_TEST(test_key_fire_keeps_direction);
  RUN_TEST(test_key_fire_does_not_open_menu);
  RUN_TEST(test_key_fire_repeat_extends);
  RUN_TEST(test_key_fire_after_wrap);
  RUN_TEST(test_key_fire_hold_down_up);
  RUN_TEST(test_key_fire_hold_does_not_open_menu);
  RUN_TEST(test_key_fire_pulse_unchanged);
  return UNITY_END();
}
