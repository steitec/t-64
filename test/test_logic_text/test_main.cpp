// Host tests for menu text and autostart helpers
#include "TextLogic.h"
#include <cstring>
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_screencode_lowercase_letters() {
  TEST_ASSERT_EQUAL_UINT8(1, asciiToScreencode('a'));
  TEST_ASSERT_EQUAL_UINT8(26, asciiToScreencode('z'));
}
void test_screencode_uppercase_letters() {
  TEST_ASSERT_EQUAL_UINT8(65, asciiToScreencode('A'));
  TEST_ASSERT_EQUAL_UINT8(90, asciiToScreencode('Z'));
}
void test_screencode_digits_and_punctuation_unchanged() {
  TEST_ASSERT_EQUAL_UINT8('0', asciiToScreencode('0'));
  TEST_ASSERT_EQUAL_UINT8(' ', asciiToScreencode(' '));
  TEST_ASSERT_EQUAL_UINT8('(', asciiToScreencode('('));
  TEST_ASSERT_EQUAL_UINT8('\'', asciiToScreencode('\''));
}
void test_screencode_at_and_brackets() {
  TEST_ASSERT_EQUAL_UINT8(0, asciiToScreencode('@'));
  TEST_ASSERT_EQUAL_UINT8(27, asciiToScreencode('['));
  TEST_ASSERT_EQUAL_UINT8(29, asciiToScreencode(']'));
}
void test_screencode_unknown_is_question_mark() {
  TEST_ASSERT_EQUAL_UINT8('?', asciiToScreencode((char)0xe4));
}
void test_autostart_keys_fit_keyboard_buffer() {
  const uint8_t *k = autostartLoadKeys();
  TEST_ASSERT_EQUAL(10, AUTOSTART_LOAD_KEYS_LEN);
  const uint8_t expect[10] = {'L', 0xCF, '"', '*', '"', ',', '8', ',', '1', 13};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expect, k, 10);
}

static void putLine(uint8_t *screen, int row, const char *codes, int n) {
  memcpy(screen + row * 40, codes, n);
}
void test_find_ready_row() {
  uint8_t screen[1000];
  memset(screen, 32, sizeof(screen));
  const char ready[] = {18, 5, 1, 4, 25, 46};
  putLine(screen, 2, ready, 6);
  putLine(screen, 7, ready, 6);
  TEST_ASSERT_EQUAL(2, findReadyRow(screen, 0));
  TEST_ASSERT_EQUAL(7, findReadyRow(screen, 3));
  TEST_ASSERT_EQUAL(-1, findReadyRow(screen, 8));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_screencode_lowercase_letters);
  RUN_TEST(test_screencode_uppercase_letters);
  RUN_TEST(test_screencode_digits_and_punctuation_unchanged);
  RUN_TEST(test_screencode_at_and_brackets);
  RUN_TEST(test_screencode_unknown_is_question_mark);
  RUN_TEST(test_autostart_keys_fit_keyboard_buffer);
  RUN_TEST(test_find_ready_row);
  return UNITY_END();
}
