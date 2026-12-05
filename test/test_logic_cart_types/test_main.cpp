// Host tests for the simple cartridge types and the factory
#include "CartFactory.h"
#include "CrtBuilder.h"
#include "CrtFile.h"
#include <memory>
#include <unity.h>

void setUp() {}
void tearDown() {}

namespace {
std::vector<uint8_t> file; // keeps the image alive while the cart is built

std::unique_ptr<Cartridge> build(uint16_t type, uint8_t exromByte,
                                 uint8_t gameByte,
                                 const std::vector<TestChip> &chips) {
  file = makeCrt(type, exromByte, gameByte, chips);
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(file.data(), file.size(), img, err));
  auto c = createCartridge(img, err);
  TEST_ASSERT_NOT_NULL_MESSAGE(c.get(), err.c_str());
  c->reset();
  return c;
}
} // namespace

void test_normal_8k_lines_and_roml() {
  auto c = build(0, 0, 1, {{0, 0x8000, 0x2000, 0x11}});
  TEST_ASSERT_TRUE(c->exromActive());
  TEST_ASSERT_FALSE(c->gameActive());
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0));
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0x1FFF));
}

void test_normal_16k_romh_second_half() {
  file = makeCrt(0, 0, 0, {{0, 0x8000, 0x4000, 0x11}});
  for (int i = 0; i < 0x2000; i++) {
    file[0x40 + 0x10 + 0x2000 + i] = 0x22;
  }
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(file.data(), file.size(), img, err));
  auto c = createCartridge(img, err);
  c->reset();
  TEST_ASSERT_TRUE(c->exromActive());
  TEST_ASSERT_TRUE(c->gameActive());
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0));
  TEST_ASSERT_EQUAL_HEX8(0x22, c->readRomh(0));
}

void test_normal_16k_two_chips() {
  auto c = build(0, 0, 0, {{0, 0x8000, 0x2000, 0x11}, {0, 0xA000, 0x2000, 0x22}});
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(5));
  TEST_ASSERT_EQUAL_HEX8(0x22, c->readRomh(5));
}

void test_normal_ultimax_romh_at_e000() {
  file = makeCrt(0, 1, 0, {{0, 0xE000, 0x2000, 0x33}});
  file[0x40 + 0x10 + 0x1FFC] = 0x34;
  file[0x40 + 0x10 + 0x1FFD] = 0x12;
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(file.data(), file.size(), img, err));
  auto c = createCartridge(img, err);
  c->reset();
  TEST_ASSERT_FALSE(c->exromActive());
  TEST_ASSERT_TRUE(c->gameActive());
  TEST_ASSERT_EQUAL_HEX8(0x34, c->readRomh(0x1FFC));
  TEST_ASSERT_EQUAL_HEX8(0x12, c->readRomh(0x1FFD));
}

void test_normal_4k_romh_mirrored() {
  auto c = build(0, 1, 0, {{0, 0xF000, 0x1000, 0x44}});
  TEST_ASSERT_EQUAL_HEX8(0x44, c->readRomh(0x0000));
  TEST_ASSERT_EQUAL_HEX8(0x44, c->readRomh(0x1FFF));
}

void test_ocean_bank_switch() {
  auto c = build(5, 0, 1, {{0, 0x8000, 0x2000, 0x10}, {1, 0x8000, 0x2000, 0x11},
                           {2, 0x8000, 0x2000, 0x12}, {3, 0x8000, 0x2000, 0x13}});
  TEST_ASSERT_EQUAL_HEX8(0x10, c->readRoml(0));
  c->writeIO1(0, 3);
  TEST_ASSERT_EQUAL_HEX8(0x13, c->readRoml(0));
  TEST_ASSERT_EQUAL_HEX8(3, c->readRoml(1)); // byte 1 = bank number
}

void test_ocean_romh_mirrors_bank() {
  auto c = build(5, 0, 0, {{0, 0x8000, 0x2000, 0x10}, {1, 0xA000, 0x2000, 0x11}});
  c->writeIO1(0, 1);
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRomh(0));
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0));
}

void test_magicdesk_bank_and_disable() {
  auto c = build(19, 0, 1, {{0, 0x8000, 0x2000, 0x10}, {1, 0x8000, 0x2000, 0x11}});
  TEST_ASSERT_TRUE(c->exromActive());
  TEST_ASSERT_FALSE(c->gameActive());
  c->writeIO1(0, 1);
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0));
  c->writeIO1(0, 0x80);
  TEST_ASSERT_FALSE(c->exromActive());
}

void test_reset_restores_bank0_and_lines() {
  auto c = build(19, 0, 1, {{0, 0x8000, 0x2000, 0x10}, {1, 0x8000, 0x2000, 0x11}});
  c->writeIO1(0, 0x81);
  c->reset();
  TEST_ASSERT_TRUE(c->exromActive());
  TEST_ASSERT_EQUAL_HEX8(0x10, c->readRoml(0));
}

void test_unknown_type_error() {
  file = makeCrt(1, 0, 1, {{0, 0x8000, 0x2000, 0}});
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(file.data(), file.size(), img, err));
  auto c = createCartridge(img, err);
  TEST_ASSERT_NULL(c.get());
  TEST_ASSERT_NOT_EQUAL(std::string::npos, err.find("1"));
}

void test_missing_bank_reads_ff() {
  auto c = build(5, 0, 1, {{0, 0x8000, 0x2000, 0x10}, {2, 0x8000, 0x2000, 0x12}});
  c->writeIO1(0, 1);
  TEST_ASSERT_EQUAL_HEX8(0xFF, c->readRoml(0));
  c->writeIO1(0, 40);
  TEST_ASSERT_EQUAL_HEX8(0xFF, c->readRoml(0));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_normal_8k_lines_and_roml);
  RUN_TEST(test_normal_16k_romh_second_half);
  RUN_TEST(test_normal_16k_two_chips);
  RUN_TEST(test_normal_ultimax_romh_at_e000);
  RUN_TEST(test_normal_4k_romh_mirrored);
  RUN_TEST(test_ocean_bank_switch);
  RUN_TEST(test_ocean_romh_mirrors_bank);
  RUN_TEST(test_magicdesk_bank_and_disable);
  RUN_TEST(test_reset_restores_bank0_and_lines);
  RUN_TEST(test_unknown_type_error);
  RUN_TEST(test_missing_bank_reads_ff);
  return UNITY_END();
}
