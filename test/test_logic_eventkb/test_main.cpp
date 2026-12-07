// Host tests: T-Keyboard events -> C64 matrix (EventKeyboard)
#include "C64Keycodes.h"
#include "EventKeyboard.h"
#include "KeyMap.h"
#include "KeyMatrix.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

namespace {
// T-Keyboard key numbers
enum : uint8_t {
  Q = 0, W = 1, SYM = 2, A = 3, ALT = 4, SPACE = 5, MIC = 6, E = 7, S = 8, D = 9,
  P = 10, X = 11, Z = 12, LSHIFT = 13, R = 14, G = 15, T = 16, RSHIFT = 17, V = 18,
  C = 19, F = 20, U = 21, H = 22, Y = 23, ENTER = 24, B = 25, N = 26, J = 27, O = 28,
  L = 29, I = 30, BACKSPACE = 31, DOLLAR = 32, M = 33, K = 34
};

EventActions press(EventKeyboard &kb, uint8_t key, uint32_t t) {
  return kb.onEvent((uint8_t)(key + 1), t);
}
EventActions release(EventKeyboard &kb, uint8_t key, uint32_t t) {
  return kb.onEvent((uint8_t)((key + 1) | 0x80), t);
}

struct Rows {
  uint8_t r[8];
};
Rows matrixAt(const EventKeyboard &kb, uint32_t t) {
  Rows m;
  kb.matrix(t, m.r);
  return m;
}
bool has(const Rows &m, uint8_t dc00, uint8_t dc01) {
  uint8_t one[8] = {0};
  matrixAddKey(one, dc00, dc01);
  for (int i = 0; i < 8; i++) {
    if (one[i] && (m.r[i] & one[i]) != one[i]) return false;
  }
  return true;
}
bool has(const Rows &m, const CodeTripleS &k) { return has(m, k.dc00, k.dc01); }
bool hasShift(const Rows &m) { return has(m, C64_KEYCODE_SHIFTLEFT); }
int count(const Rows &m) {
  int n = 0;
  for (int i = 0; i < 8; i++) {
    for (int b = 0; b < 8; b++) n += (m.r[i] >> b) & 1;
  }
  return n;
}
} // namespace

// ---- task 3: holding, shift, sym, menu characters ----

void test_letter_held_until_release() {
  EventKeyboard kb;
  press(kb, A, 0);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 10), C64_KEYCODE_A));
  TEST_ASSERT_TRUE(has(matrixAt(kb, 500), C64_KEYCODE_A));
  release(kb, A, 600);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 600)));
}
void test_min_hold_for_short_tap() {
  EventKeyboard kb;
  press(kb, A, 0);
  release(kb, A, 10);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 40), C64_KEYCODE_A));
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, EventKeyboard::MIN_HOLD_MS)));
}
void test_physical_shift_held() {
  EventKeyboard kb;
  press(kb, LSHIFT, 0);
  press(kb, A, 100);
  Rows m = matrixAt(kb, 150);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_TRUE(hasShift(m));
  release(kb, LSHIFT, 200);
  m = matrixAt(kb, 210);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_FALSE(hasShift(m));
}
void test_sym_digit() {
  EventKeyboard kb;
  press(kb, SYM, 0);
  EventActions a = press(kb, W, 10);
  TEST_ASSERT_EQUAL_UINT8('1', a.menuChar);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 20), C64_KEYCODE_1));
}
void test_sym_quote_shift_lead() {
  EventKeyboard kb;
  const C64Key quote = mapTDeckChar('"');
  press(kb, SYM, 0);
  press(kb, L, 0);
  Rows m = matrixAt(kb, 10);
  TEST_ASSERT_TRUE(hasShift(m));
  TEST_ASSERT_FALSE(has(m, quote.dc00, quote.dc01));
  m = matrixAt(kb, 50);
  TEST_ASSERT_TRUE(hasShift(m));
  TEST_ASSERT_TRUE(has(m, quote.dc00, quote.dc01));
}
void test_synth_shift_only_for_newest() {
  EventKeyboard kb;
  press(kb, SYM, 0);
  press(kb, L, 0);
  release(kb, SYM, 100);
  press(kb, A, 300);
  Rows m = matrixAt(kb, 400);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_FALSE(hasShift(m));
}
void test_release_uses_key_from_press() {
  EventKeyboard kb;
  press(kb, SYM, 0);
  press(kb, W, 0);
  release(kb, SYM, 50);
  release(kb, W, 100);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 150)));
}
void test_release_without_press_ignored() {
  EventKeyboard kb;
  release(kb, A, 0);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 10)));
}
void test_menu_chars() {
  EventKeyboard kb;
  TEST_ASSERT_EQUAL_UINT8('a', press(kb, A, 0).menuChar);
  TEST_ASSERT_EQUAL_UINT8(0, release(kb, A, 10).menuChar);
  press(kb, LSHIFT, 20);
  TEST_ASSERT_EQUAL_UINT8('A', press(kb, A, 30).menuChar);
  release(kb, A, 40);
  release(kb, LSHIFT, 50);
  TEST_ASSERT_EQUAL_UINT8(0x0D, press(kb, ENTER, 60).menuChar);
  TEST_ASSERT_EQUAL_UINT8(0x08, press(kb, BACKSPACE, 70).menuChar);
  press(kb, SYM, 80);
  TEST_ASSERT_EQUAL_UINT8('1', press(kb, W, 90).menuChar);
}
void test_modifier_keys_not_in_matrix() {
  EventKeyboard kb;
  // mic first: sym + mic is the printed '0'
  TEST_ASSERT_EQUAL_UINT8(0, press(kb, MIC, 0).menuChar);
  TEST_ASSERT_EQUAL_UINT8(0, press(kb, SYM, 0).menuChar);
  TEST_ASSERT_EQUAL_UINT8(0, press(kb, ALT, 0).menuChar);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 100)));
}
void test_sym_mic_is_zero() {
  EventKeyboard kb;
  press(kb, SYM, 0);
  TEST_ASSERT_EQUAL_UINT8('0', press(kb, MIC, 0).menuChar);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 10), C64_KEYCODE_0));
}
void test_sym_without_symbol_uses_base() {
  EventKeyboard kb;
  press(kb, SYM, 0);
  TEST_ASSERT_EQUAL_UINT8(' ', press(kb, SPACE, 0).menuChar);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 10), C64_KEYCODE_SPACE));
}

// ---- task 4: Alt layer, sticky C= / CTRL, fire key ----
namespace {
bool hasKey(const Rows &m, const C64Key &k) { return has(m, k.dc00, k.dc01); }
bool hasCbm(const Rows &m) { return has(m, C64_KEYCODE_COMMODORE); }
bool hasCtrl(const Rows &m) { return has(m, C64_KEYCODE_CTRL); }
void tap(EventKeyboard &kb, uint8_t key, uint32_t t) {
  press(kb, key, t);
  release(kb, key, t + 5);
}
} // namespace

void test_alt_f1_to_f8() {
  const uint8_t keys[8] = {W, E, R, S, D, F, Z, X};
  for (int i = 0; i < 8; i++) {
    EventKeyboard kb;
    press(kb, ALT, 0);
    press(kb, keys[i], 0);
    const C64Key f = mapSpecialKey((SpecialKey)((int)SpecialKey::F1 + i));
    Rows m = matrixAt(kb, 100);
    TEST_ASSERT_TRUE(hasKey(m, f));
    TEST_ASSERT_EQUAL(i % 2 == 1, hasShift(m));
    TEST_ASSERT_EQUAL(1 + (i % 2), count(m));
  }
}
void test_alt_q_run_stop() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  press(kb, Q, 0);
  const C64Key rs = mapSpecialKey(SpecialKey::RunStop);
  TEST_ASSERT_TRUE(hasKey(matrixAt(kb, 500), rs));
  release(kb, Q, 600);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 700)));
}
void test_alt_shift_q_shift_run_stop() {
  EventKeyboard kb;
  press(kb, LSHIFT, 0);
  press(kb, ALT, 0);
  press(kb, Q, 10);
  Rows m = matrixAt(kb, 100);
  TEST_ASSERT_TRUE(hasKey(m, mapSpecialKey(SpecialKey::RunStop)));
  TEST_ASSERT_TRUE(hasShift(m));
}
void test_alt_backspace_restore() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  EventActions a = press(kb, BACKSPACE, 0);
  TEST_ASSERT_TRUE(a.restore);
  TEST_ASSERT_EQUAL_UINT8(0, a.menuChar);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 10)));
}
void test_sticky_cbm_applies_to_next_key() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  tap(kb, C, 0);
  release(kb, ALT, 20);
  press(kb, A, 100);
  Rows m = matrixAt(kb, 200);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_TRUE(hasCbm(m));
  release(kb, A, 300);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 300)));
  press(kb, A, 400);
  m = matrixAt(kb, 500);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_FALSE(hasCbm(m));
}
void test_sticky_ctrl_with_sym_digit() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  tap(kb, K, 0);
  release(kb, ALT, 20);
  press(kb, SYM, 100);
  press(kb, W, 100);
  Rows m = matrixAt(kb, 200);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_1));
  TEST_ASSERT_TRUE(hasCtrl(m));
}
void test_sticky_twice_disarms() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  tap(kb, C, 0);
  tap(kb, C, 20);
  release(kb, ALT, 30);
  press(kb, A, 100);
  TEST_ASSERT_FALSE(hasCbm(matrixAt(kb, 200)));
}
void test_sticky_both() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  tap(kb, C, 0);
  tap(kb, K, 20);
  release(kb, ALT, 30);
  press(kb, A, 100);
  Rows m = matrixAt(kb, 200);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_TRUE(hasCbm(m));
  TEST_ASSERT_TRUE(hasCtrl(m));
}
void test_alt_b_backlight() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  EventActions a = press(kb, B, 0);
  TEST_ASSERT_TRUE(a.toggleBacklight);
  TEST_ASSERT_EQUAL_UINT8(0, a.menuChar);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 10)));
}
void test_alt_other_key_nothing() {
  EventKeyboard kb;
  press(kb, ALT, 0);
  EventActions a = press(kb, A, 0);
  TEST_ASSERT_EQUAL_UINT8(0, a.menuChar);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 10)));
}
void test_fire_key_space() {
  EventKeyboard kb;
  kb.setFireKey(' ');
  EventActions a = press(kb, SPACE, 0);
  TEST_ASSERT_EQUAL_INT8(1, a.fire);
  TEST_ASSERT_EQUAL_UINT8(' ', a.menuChar); // the menu still gets the character
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 10)));
  TEST_ASSERT_EQUAL_INT8(0, release(kb, SPACE, 500).fire);
}
void test_fire_key_not_in_matrix() {
  EventKeyboard kb;
  kb.setFireKey(' ');
  TEST_ASSERT_EQUAL_INT8(1, press(kb, SPACE, 0).fire);
  TEST_ASSERT_EQUAL_INT8(-1, press(kb, A, 10).fire);
  Rows m = matrixAt(kb, 100);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_FALSE(has(m, C64_KEYCODE_SPACE));
}
void test_fire_key_a_matches_shifted() {
  EventKeyboard kb;
  kb.setFireKey('a');
  press(kb, LSHIFT, 0);
  TEST_ASSERT_EQUAL_INT8(1, press(kb, A, 0).fire);
  TEST_ASSERT_FALSE(has(matrixAt(kb, 10), C64_KEYCODE_A));
}
void test_fire_key_off_space_types() {
  EventKeyboard kb;
  kb.setFireKey(0);
  EventActions a = press(kb, SPACE, 0);
  TEST_ASSERT_EQUAL_INT8(-1, a.fire);
  TEST_ASSERT_EQUAL_UINT8(' ', a.menuChar);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 10), C64_KEYCODE_SPACE));
}

// ---- task 5: typing rollover, overflow, releaseAll ----
void test_typing_rollover_hides_older() {
  EventKeyboard kb;
  press(kb, A, 0);
  press(kb, B, 60); // a still held: typing overlap
  Rows m = matrixAt(kb, 100);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_B));
  TEST_ASSERT_FALSE(has(m, C64_KEYCODE_A));
  release(kb, B, 120);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 200))); // a stays hidden although held
}
void test_long_holds_accumulate() {
  EventKeyboard kb;
  press(kb, A, 0);
  press(kb, B, 200);
  press(kb, C, 400);
  Rows m = matrixAt(kb, 500);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_B));
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_C));
}
void test_mixed_hold_then_tap() {
  EventKeyboard kb;
  press(kb, A, 0);
  press(kb, B, 300);
  press(kb, C, 350);
  Rows m = matrixAt(kb, 400);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_C));
  TEST_ASSERT_FALSE(has(m, C64_KEYCODE_B));
}
void test_rollover_keeps_physical_shift() {
  EventKeyboard kb;
  press(kb, LSHIFT, 0);
  press(kb, A, 10);
  Rows m = matrixAt(kb, 100);
  TEST_ASSERT_TRUE(hasShift(m));
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_A));
}
void test_rollover_hidden_key_back_when_pressed_again() {
  EventKeyboard kb;
  press(kb, A, 0);
  press(kb, B, 60);
  release(kb, A, 80);
  press(kb, A, 300);
  TEST_ASSERT_TRUE(has(matrixAt(kb, 350), C64_KEYCODE_A));
}
void test_overflow_resync() {
  EventKeyboard kb;
  press(kb, A, 0);
  EventActions a = kb.onEvent(0x7f, 100);
  TEST_ASSERT_TRUE(a.resync);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 110)));
  press(kb, A, 120); // the keyboard reports held keys again after 0x07
  TEST_ASSERT_TRUE(has(matrixAt(kb, 130), C64_KEYCODE_A));
}
void test_release_all_clears_and_ignores_held() {
  EventKeyboard kb;
  press(kb, A, 0);
  press(kb, ALT, 10);
  tap(kb, C, 10);
  release(kb, ALT, 20);
  kb.releaseAll();
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 30)));
  release(kb, A, 40);
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 50)));
  press(kb, B, 60);
  Rows m = matrixAt(kb, 100);
  TEST_ASSERT_TRUE(has(m, C64_KEYCODE_B));
  TEST_ASSERT_FALSE(hasCbm(m));
}
void test_release_all_ignores_held_shift() {
  EventKeyboard kb;
  press(kb, LSHIFT, 0);
  kb.releaseAll();
  TEST_ASSERT_EQUAL(0, count(matrixAt(kb, 10)));
}
void test_overflow_releases_fire() {
  EventKeyboard kb;
  kb.setFireKey(' ');
  press(kb, SPACE, 0);
  TEST_ASSERT_EQUAL_INT8(0, kb.onEvent(0x7f, 10).fire);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_letter_held_until_release);
  RUN_TEST(test_min_hold_for_short_tap);
  RUN_TEST(test_physical_shift_held);
  RUN_TEST(test_sym_digit);
  RUN_TEST(test_sym_quote_shift_lead);
  RUN_TEST(test_synth_shift_only_for_newest);
  RUN_TEST(test_release_uses_key_from_press);
  RUN_TEST(test_release_without_press_ignored);
  RUN_TEST(test_menu_chars);
  RUN_TEST(test_modifier_keys_not_in_matrix);
  RUN_TEST(test_sym_mic_is_zero);
  RUN_TEST(test_sym_without_symbol_uses_base);
  RUN_TEST(test_alt_f1_to_f8);
  RUN_TEST(test_alt_q_run_stop);
  RUN_TEST(test_alt_shift_q_shift_run_stop);
  RUN_TEST(test_alt_backspace_restore);
  RUN_TEST(test_sticky_cbm_applies_to_next_key);
  RUN_TEST(test_sticky_ctrl_with_sym_digit);
  RUN_TEST(test_sticky_twice_disarms);
  RUN_TEST(test_sticky_both);
  RUN_TEST(test_alt_b_backlight);
  RUN_TEST(test_alt_other_key_nothing);
  RUN_TEST(test_fire_key_space);
  RUN_TEST(test_fire_key_not_in_matrix);
  RUN_TEST(test_fire_key_a_matches_shifted);
  RUN_TEST(test_fire_key_off_space_types);
  RUN_TEST(test_typing_rollover_hides_older);
  RUN_TEST(test_long_holds_accumulate);
  RUN_TEST(test_mixed_hold_then_tap);
  RUN_TEST(test_rollover_keeps_physical_shift);
  RUN_TEST(test_rollover_hidden_key_back_when_pressed_again);
  RUN_TEST(test_overflow_resync);
  RUN_TEST(test_release_all_clears_and_ignores_held);
  RUN_TEST(test_release_all_ignores_held_shift);
  RUN_TEST(test_overflow_releases_fire);
  return UNITY_END();
}
