// Host tests for the C64 keyboard matrix scan (CIA1)
#include "KeyMatrix.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

namespace {
constexpr uint8_t F1_ROW = 0xfe, F1_COL = 0xef; // row 0, column 4
constexpr uint8_t NONE = 0xff;
} // namespace

// forward scan: rows driven on port A ($DC00), columns read on port B
void test_single_row_main_key() {
  TEST_ASSERT_EQUAL_HEX8(F1_COL, scanKeyMatrix(0xfe, F1_ROW, F1_COL, 0, false));
  TEST_ASSERT_EQUAL_HEX8(0xff, scanKeyMatrix(0xfd, F1_ROW, F1_COL, 0, false));
}
void test_no_key_all_rows() {
  TEST_ASSERT_EQUAL_HEX8(0xff, scanKeyMatrix(0x00, NONE, NONE, 0, false));
}
void test_all_rows_main_key() {
  TEST_ASSERT_EQUAL_HEX8(F1_COL, scanKeyMatrix(0x00, F1_ROW, F1_COL, 0, false));
}
void test_all_rows_shift_f1_includes_shift() {
  // shift = left shift only (row 1, column 7), like one real key
  TEST_ASSERT_EQUAL_HEX8(0x6f, scanKeyMatrix(0x00, F1_ROW, F1_COL, MOD_SHIFT, false));
}
void test_shift_row_alone() {
  TEST_ASSERT_EQUAL_HEX8(0x7f, scanKeyMatrix(0xfd, F1_ROW, F1_COL, MOD_SHIFT, false));
  TEST_ASSERT_EQUAL_HEX8(0xff, scanKeyMatrix(0xbf, NONE, NONE, MOD_SHIFT, false));
}
void test_shift_and_key_in_same_row() {
  // key in row 1 (e.g. "W": column 1) together with left shift
  TEST_ASSERT_EQUAL_HEX8(0x7d, scanKeyMatrix(0xfd, 0xfd, 0xfd, MOD_SHIFT, false));
}
void test_ctrl_and_cbm_row7() {
  TEST_ASSERT_EQUAL_HEX8(0xfb, scanKeyMatrix(0x7f, NONE, NONE, MOD_CTRL, false));
  TEST_ASSERT_EQUAL_HEX8(0xdf, scanKeyMatrix(0x7f, NONE, NONE, MOD_CBM, false));
}
void test_two_rows_selected() {
  TEST_ASSERT_EQUAL_HEX8(F1_COL, scanKeyMatrix(0xfc, F1_ROW, F1_COL, 0, false));
}
// reverse scan: columns driven on port B ($DC01), rows read on port A
void test_reverse_all_columns_shift_f1() {
  // F1 -> row 0, left shift -> row 1
  TEST_ASSERT_EQUAL_HEX8(0xfc, scanKeyMatrix(0x00, F1_ROW, F1_COL, MOD_SHIFT, true));
}
void test_reverse_single_column() {
  TEST_ASSERT_EQUAL_HEX8(F1_ROW, scanKeyMatrix(0xef, F1_ROW, F1_COL, 0, true));
  TEST_ASSERT_EQUAL_HEX8(0xff, scanKeyMatrix(0xfe, F1_ROW, F1_COL, 0, true));
  TEST_ASSERT_EQUAL_HEX8(0xfd, scanKeyMatrix(0x7f, NONE, NONE, MOD_SHIFT, true));
}

void test_shift_alone_is_one_key() {
  // all rows: only column 7; all columns: only row 1
  TEST_ASSERT_EQUAL_HEX8(0x7f, scanKeyMatrix(0x00, NONE, NONE, MOD_SHIFT, false));
  TEST_ASSERT_EQUAL_HEX8(0xfd, scanKeyMatrix(0x00, NONE, NONE, MOD_SHIFT, true));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_single_row_main_key);
  RUN_TEST(test_no_key_all_rows);
  RUN_TEST(test_all_rows_main_key);
  RUN_TEST(test_all_rows_shift_f1_includes_shift);
  RUN_TEST(test_shift_row_alone);
  RUN_TEST(test_shift_and_key_in_same_row);
  RUN_TEST(test_ctrl_and_cbm_row7);
  RUN_TEST(test_two_rows_selected);
  RUN_TEST(test_reverse_all_columns_shift_f1);
  RUN_TEST(test_reverse_single_column);
  RUN_TEST(test_shift_alone_is_one_key);
  return UNITY_END();
}
