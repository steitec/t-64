// Host tests: argument check for 1541 memory commands (crash fix)
#include "FloppyCmd.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_mr_needs_address() {
  TEST_ASSERT_FALSE(memoryCmdArgsOk("M-R", 0));
  TEST_ASSERT_FALSE(memoryCmdArgsOk("M-R", 1));
  TEST_ASSERT_TRUE(memoryCmdArgsOk("M-R", 2));
  TEST_ASSERT_TRUE(memoryCmdArgsOk("M-R", 3));
}
void test_me_needs_address() {
  TEST_ASSERT_FALSE(memoryCmdArgsOk("M-E", 1));
  TEST_ASSERT_TRUE(memoryCmdArgsOk("M-E", 2));
}
void test_mw_needs_address_and_count() {
  TEST_ASSERT_FALSE(memoryCmdArgsOk("M-W", 2));
  TEST_ASSERT_TRUE(memoryCmdArgsOk("M-W", 3));
}
void test_unknown_memory_cmd_ok_with_address() {
  TEST_ASSERT_TRUE(memoryCmdArgsOk("M-X", 2));
  TEST_ASSERT_FALSE(memoryCmdArgsOk("M-X", 0));
}

void test_mr_length_defaults_to_one() {
  TEST_ASSERT_EQUAL(1, memoryReadLength(std::vector<uint8_t>{0x00, 0x05}));
}
void test_mr_length_zero_means_256() {
  TEST_ASSERT_EQUAL(256, memoryReadLength(std::vector<uint8_t>{0, 5, 0}));
}
void test_mr_length_given() {
  TEST_ASSERT_EQUAL(6, memoryReadLength(std::vector<uint8_t>{0, 5, 6}));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_mr_needs_address);
  RUN_TEST(test_me_needs_address);
  RUN_TEST(test_mw_needs_address_and_count);
  RUN_TEST(test_unknown_memory_cmd_ok_with_address);
  RUN_TEST(test_mr_length_defaults_to_one);
  RUN_TEST(test_mr_length_zero_means_256);
  RUN_TEST(test_mr_length_given);
  return UNITY_END();
}
