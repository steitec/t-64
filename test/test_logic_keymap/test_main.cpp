// Host tests for the T-Deck -> C64 key mapping (pio test -e native)
#include "KeyMap.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

static void assertKey(C64Key k, uint8_t dc00, uint8_t dc01, uint8_t mod) {
  TEST_ASSERT_TRUE(k.valid);
  TEST_ASSERT_FALSE(k.restore);
  TEST_ASSERT_EQUAL_HEX8(dc00, k.dc00);
  TEST_ASSERT_EQUAL_HEX8(dc01, k.dc01);
  TEST_ASSERT_EQUAL_HEX8(mod, k.shiftctrl);
}

void test_letter_a_maps_to_matrix_a() { assertKey(mapTDeckChar('a'), 0xfd, 0xfb, 0x00); }
void test_uppercase_A_sets_shift() { assertKey(mapTDeckChar('A'), 0xfd, 0xfb, 0x01); }
void test_digit_1() { assertKey(mapTDeckChar('1'), 0x7f, 0xfe, 0x00); }
void test_digit_0() { assertKey(mapTDeckChar('0'), 0xef, 0xf7, 0x00); }
void test_enter_0x0d_is_return() { assertKey(mapTDeckChar(0x0d), 0xfe, 0xfd, 0x00); }
void test_backspace_0x08_is_del() { assertKey(mapTDeckChar(0x08), 0xfe, 0xfe, 0x00); }
void test_space() { assertKey(mapTDeckChar(' '), 0x7f, 0xef, 0x00); }
void test_quote_and_dollar_shifted_digits() {
  assertKey(mapTDeckChar('"'), 0x7f, 0xf7, 0x01); // Shift+2
  assertKey(mapTDeckChar('$'), 0xfd, 0xf7, 0x01); // Shift+4
}
void test_tdeck_alt_symbols() {
  assertKey(mapTDeckChar('#'), 0xfd, 0xfe, 0x01);
  assertKey(mapTDeckChar('('), 0xf7, 0xf7, 0x01);
  assertKey(mapTDeckChar(')'), 0xef, 0xfe, 0x01);
  assertKey(mapTDeckChar('+'), 0xdf, 0xfe, 0x00);
  assertKey(mapTDeckChar('-'), 0xdf, 0xf7, 0x00);
  assertKey(mapTDeckChar('@'), 0xdf, 0xbf, 0x00);
  assertKey(mapTDeckChar('*'), 0xbf, 0xfd, 0x00);
  assertKey(mapTDeckChar('/'), 0xbf, 0x7f, 0x00);
  assertKey(mapTDeckChar(':'), 0xdf, 0xdf, 0x00);
  assertKey(mapTDeckChar(';'), 0xbf, 0xfb, 0x00);
  assertKey(mapTDeckChar('\''), 0xf7, 0xfe, 0x01);
  assertKey(mapTDeckChar('?'), 0xbf, 0x7f, 0x01);
  assertKey(mapTDeckChar('!'), 0x7f, 0xfe, 0x01);
  assertKey(mapTDeckChar(','), 0xdf, 0x7f, 0x00);
  assertKey(mapTDeckChar('.'), 0xdf, 0xef, 0x00);
  assertKey(mapTDeckChar('_'), 0x7f, 0xfd, 0x00); // C64 left arrow
  assertKey(mapTDeckChar('='), 0xbf, 0xdf, 0x00);
}
void test_unknown_char_invalid() {
  TEST_ASSERT_FALSE(mapTDeckChar(0x80).valid);
  TEST_ASSERT_FALSE(mapTDeckChar(0x00).valid);
}
void test_f1() { assertKey(mapSpecialKey(SpecialKey::F1), 0xfe, 0xef, 0x00); }
void test_f2_is_shift_f1() { assertKey(mapSpecialKey(SpecialKey::F2), 0xfe, 0xef, 0x01); }
void test_f8_is_shift_f7() { assertKey(mapSpecialKey(SpecialKey::F8), 0xfe, 0xf7, 0x01); }
void test_crsr_left_is_shift_crsr_right() { assertKey(mapSpecialKey(SpecialKey::CrsrLeft), 0xfe, 0xfb, 0x01); }
void test_crsr_up_is_shift_crsr_down() { assertKey(mapSpecialKey(SpecialKey::CrsrUp), 0xfe, 0x7f, 0x01); }
void test_runstop() { assertKey(mapSpecialKey(SpecialKey::RunStop), 0x7f, 0x7f, 0x00); }
void test_shift_runstop() { assertKey(mapSpecialKey(SpecialKey::ShiftRunStop), 0x7f, 0x7f, 0x01); }
void test_cbm_and_ctrl() {
  assertKey(mapSpecialKey(SpecialKey::CBM), 0x7f, 0xdf, 0x00);
  assertKey(mapSpecialKey(SpecialKey::Ctrl), 0x7f, 0xfb, 0x00);
}
void test_clrhome() { assertKey(mapSpecialKey(SpecialKey::ClrHome), 0xbf, 0xf7, 0x00); }
void test_restore_flag() {
  C64Key k = mapSpecialKey(SpecialKey::Restore);
  TEST_ASSERT_TRUE(k.valid);
  TEST_ASSERT_TRUE(k.restore);
  TEST_ASSERT_EQUAL_HEX8(0xff, k.dc00);
  TEST_ASSERT_EQUAL_HEX8(0xff, k.dc01);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_letter_a_maps_to_matrix_a);
  RUN_TEST(test_uppercase_A_sets_shift);
  RUN_TEST(test_digit_1);
  RUN_TEST(test_digit_0);
  RUN_TEST(test_enter_0x0d_is_return);
  RUN_TEST(test_backspace_0x08_is_del);
  RUN_TEST(test_space);
  RUN_TEST(test_quote_and_dollar_shifted_digits);
  RUN_TEST(test_tdeck_alt_symbols);
  RUN_TEST(test_unknown_char_invalid);
  RUN_TEST(test_f1);
  RUN_TEST(test_f2_is_shift_f1);
  RUN_TEST(test_f8_is_shift_f7);
  RUN_TEST(test_crsr_left_is_shift_crsr_right);
  RUN_TEST(test_crsr_up_is_shift_crsr_down);
  RUN_TEST(test_runstop);
  RUN_TEST(test_shift_runstop);
  RUN_TEST(test_cbm_and_ctrl);
  RUN_TEST(test_clrhome);
  RUN_TEST(test_restore_flag);
  return UNITY_END();
}
