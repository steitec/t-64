// Host tests for the AM29F040 flash emulation
#include "Flash040.h"
#include <unity.h>
#include <vector>

namespace {
std::vector<uint8_t> mem;

void cmd(Flash040 &f, uint8_t c) {
  f.write(0x555, 0xAA);
  f.write(0x2AA, 0x55);
  f.write(0x555, c);
}
} // namespace

void setUp() { mem.assign(Flash040::SIZE, 0xFF); }
void tearDown() {}

void test_read_returns_memory() {
  mem[0x12345] = 0x42;
  Flash040 f(mem.data());
  TEST_ASSERT_EQUAL_HEX8(0x42, f.read(0x12345));
}

void test_program_byte_clears_bits_only() {
  Flash040 f(mem.data());
  cmd(f, 0xA0);
  f.write(0x100, 0xF0);
  cmd(f, 0xA0);
  f.write(0x100, 0x0F);
  TEST_ASSERT_EQUAL_HEX8(0x00, f.read(0x100));
}

void test_program_marks_bank_dirty_and_counts() {
  Flash040 f(mem.data());
  TEST_ASSERT_FALSE(f.bankDirty(7));
  cmd(f, 0xA0);
  f.write(7 * 0x2000 + 5, 0x12);
  TEST_ASSERT_EQUAL_HEX8(0x12, mem[7 * 0x2000 + 5]);
  TEST_ASSERT_TRUE(f.bankDirty(7));
  TEST_ASSERT_FALSE(f.bankDirty(6));
  TEST_ASSERT_EQUAL(1, f.writeCount());
}

void test_autoselect_ids() {
  mem[0] = 0x77;
  Flash040 f(mem.data());
  cmd(f, 0x90);
  TEST_ASSERT_EQUAL_HEX8(0x01, f.read(0));
  TEST_ASSERT_EQUAL_HEX8(0xA4, f.read(1));
  TEST_ASSERT_EQUAL_HEX8(0x00, f.read(2));
  f.write(0, 0xF0);
  TEST_ASSERT_EQUAL_HEX8(0x77, f.read(0));
}

void test_sector_erase_sets_ff_and_dirty_8_banks() {
  mem.assign(Flash040::SIZE, 0x00);
  Flash040 f(mem.data());
  cmd(f, 0x80);
  f.write(0x555, 0xAA);
  f.write(0x2AA, 0x55);
  f.write(2 * 0x10000 + 0x1234, 0x30);
  TEST_ASSERT_EQUAL_HEX8(0xFF, f.read(2 * 0x10000));
  TEST_ASSERT_EQUAL_HEX8(0xFF, f.read(3 * 0x10000 - 1));
  TEST_ASSERT_EQUAL_HEX8(0x00, f.read(3 * 0x10000));
  TEST_ASSERT_EQUAL_HEX8(0x00, f.read(2 * 0x10000 - 1));
  for (int b = 0; b < 64; b++) {
    TEST_ASSERT_EQUAL(b >= 16 && b <= 23, f.bankDirty(b));
  }
  TEST_ASSERT_EQUAL(1, f.writeCount());
}

void test_chip_erase_all_ff() {
  mem.assign(Flash040::SIZE, 0x00);
  Flash040 f(mem.data());
  cmd(f, 0x80);
  cmd(f, 0x10);
  TEST_ASSERT_EQUAL_HEX8(0xFF, f.read(0));
  TEST_ASSERT_EQUAL_HEX8(0xFF, f.read(Flash040::SIZE - 1));
  TEST_ASSERT_TRUE(f.bankDirty(0));
  TEST_ASSERT_TRUE(f.bankDirty(63));
}

void test_wrong_sequence_ignored() {
  Flash040 f(mem.data());
  f.write(0x555, 0xAA);
  f.write(0x2AA, 0x54);
  f.write(0x1234, 0x00);
  TEST_ASSERT_EQUAL_HEX8(0xFF, f.read(0x1234));
  TEST_ASSERT_EQUAL(0, f.writeCount());
}

void test_plain_write_without_sequence_ignored() {
  Flash040 f(mem.data());
  f.write(0x1234, 0x00);
  TEST_ASSERT_EQUAL_HEX8(0xFF, f.read(0x1234));
  TEST_ASSERT_FALSE(f.bankDirty(0));
}

void test_command_address_uses_low_11_bits() {
  Flash040 f(mem.data());
  // EasyFlash: EAPI sends commands with bank and $8000 offset in the address
  f.write(0x3 * 0x2000 + 0x555, 0xAA);
  f.write(0x3 * 0x2000 + 0x2AA, 0x55);
  f.write(0x3 * 0x2000 + 0x555, 0xA0);
  f.write(0x40, 0x00);
  TEST_ASSERT_EQUAL_HEX8(0x00, f.read(0x40));
}

void test_reset_state_returns_to_read() {
  mem[0] = 0x77;
  Flash040 f(mem.data());
  cmd(f, 0x90);
  f.resetState();
  TEST_ASSERT_EQUAL_HEX8(0x77, f.read(0));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_read_returns_memory);
  RUN_TEST(test_program_byte_clears_bits_only);
  RUN_TEST(test_program_marks_bank_dirty_and_counts);
  RUN_TEST(test_autoselect_ids);
  RUN_TEST(test_sector_erase_sets_ff_and_dirty_8_banks);
  RUN_TEST(test_chip_erase_all_ff);
  RUN_TEST(test_wrong_sequence_ignored);
  RUN_TEST(test_plain_write_without_sequence_ignored);
  RUN_TEST(test_command_address_uses_low_11_bits);
  RUN_TEST(test_reset_state_returns_to_read);
  return UNITY_END();
}
