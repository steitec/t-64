// Host tests for the EasyFlash cartridge
#include "CartFactory.h"
#include "CrtBuilder.h"
#include "CrtFile.h"
#include "EasyFlashCart.h"
#include <algorithm>
#include <memory>
#include <unity.h>

void setUp() {}
void tearDown() {}

namespace {
std::vector<uint8_t> file;

std::unique_ptr<Cartridge> buildEF() {
  // bank 0: ROML fill 0x10, ROMH ($E000) fill 0x20 with reset vector $1234
  file = makeCrt(32, 1, 0,
                 {{0, 0x8000, 0x2000, 0x10}, {0, 0xE000, 0x2000, 0x20},
                  {1, 0x8000, 0x2000, 0x11}, {1, 0xA000, 0x2000, 0x21}});
  size_t romh0 = 0x40 + (0x10 + 0x2000) + 0x10;
  file[romh0 + 0x1FFC] = 0x34;
  file[romh0 + 0x1FFD] = 0x12;
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(file.data(), file.size(), img, err));
  auto c = createCartridge(img, err);
  TEST_ASSERT_NOT_NULL_MESSAGE(c.get(), err.c_str());
  c->reset();
  return c;
}

void flashCmd(Cartridge &c, uint8_t cmd) {
  c.writeIO1(0, 0); // command addresses in bank 0
  c.writeRomh(0x555, 0xAA);
  c.writeRomh(0x2AA, 0x55);
  c.writeRomh(0x555, cmd);
}

bool hasBank(const std::vector<SavBank> &v, uint8_t chip, uint8_t bank) {
  return std::any_of(v.begin(), v.end(), [&](const SavBank &b) {
    return b.chip == chip && b.bank == bank;
  });
}
} // namespace

void test_boots_in_ultimax() {
  auto c = buildEF();
  TEST_ASSERT_TRUE(c->gameActive());
  TEST_ASSERT_FALSE(c->exromActive());
  TEST_ASSERT_EQUAL_HEX8(0x34, c->readRomh(0x1FFC));
  TEST_ASSERT_EQUAL_HEX8(0x12, c->readRomh(0x1FFD));
}

void test_de02_16k_mode() {
  auto c = buildEF();
  c->writeIO1(2, 0x07);
  TEST_ASSERT_TRUE(c->exromActive());
  TEST_ASSERT_TRUE(c->gameActive());
}

void test_de02_off() {
  auto c = buildEF();
  c->writeIO1(2, 0x04);
  TEST_ASSERT_FALSE(c->exromActive());
  TEST_ASSERT_FALSE(c->gameActive());
}

void test_bank_register() {
  auto c = buildEF();
  c->writeIO1(0, 1);
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0));
  TEST_ASSERT_EQUAL_HEX8(0x21, c->readRomh(0));
  c->writeIO1(0, 0x41); // only 6 bits
  TEST_ASSERT_EQUAL_HEX8(0x11, c->readRoml(0));
}

void test_io2_ram() {
  auto c = buildEF();
  c->writeIO2(0x80, 0x5A);
  TEST_ASSERT_EQUAL_HEX8(0x5A, c->readIO2(0x80));
  TEST_ASSERT_EQUAL_HEX8(0xFF, c->readIO1(0));
}

void test_eapi_program_via_romh() {
  auto c = buildEF();
  TEST_ASSERT_EQUAL(0, c->flashWriteCount());
  flashCmd(*c, 0xA0);
  c->writeIO1(0, 7);
  c->writeRomh(0x100, 0x42);
  TEST_ASSERT_EQUAL_HEX8(0x42, c->readRomh(0x100));
  c->writeIO1(0, 0);
  TEST_ASSERT_EQUAL_HEX8(0x20, c->readRomh(0x100));
  auto d = c->dirtyFlashBanks();
  TEST_ASSERT_EQUAL(1, d.size());
  TEST_ASSERT_TRUE(hasBank(d, 1, 7));
  TEST_ASSERT_EQUAL_HEX8(0x42, d[0].data[0x100]);
  TEST_ASSERT_EQUAL(1, c->flashWriteCount());
}

void test_autoselect_both_chips() {
  auto c = buildEF();
  c->writeRoml(0x555, 0xAA);
  c->writeRoml(0x2AA, 0x55);
  c->writeRoml(0x555, 0x90);
  flashCmd(*c, 0x90);
  TEST_ASSERT_EQUAL_HEX8(0x01, c->readRoml(0));
  TEST_ASSERT_EQUAL_HEX8(0xA4, c->readRoml(1));
  TEST_ASSERT_EQUAL_HEX8(0x01, c->readRomh(0));
  TEST_ASSERT_EQUAL_HEX8(0xA4, c->readRomh(1));
}

void test_missing_banks_are_ff() {
  auto c = buildEF();
  c->writeIO1(0, 40);
  TEST_ASSERT_EQUAL_HEX8(0xFF, c->readRoml(0));
  TEST_ASSERT_EQUAL_HEX8(0xFF, c->readRomh(0x1FFF));
}

void test_apply_flash_bank_overlays_and_marks_dirty() {
  auto c = buildEF();
  std::vector<uint8_t> data(0x2000, 0x77);
  c->applyFlashBank(0, 3, data.data());
  c->writeIO1(0, 3);
  TEST_ASSERT_EQUAL_HEX8(0x77, c->readRoml(0));
  TEST_ASSERT_TRUE(hasBank(c->dirtyFlashBanks(), 0, 3));
}

void test_reset_back_to_ultimax_bank0() {
  auto c = buildEF();
  c->writeIO1(2, 0x07);
  c->writeIO1(0, 1);
  c->reset();
  TEST_ASSERT_TRUE(c->gameActive());
  TEST_ASSERT_FALSE(c->exromActive());
  TEST_ASSERT_EQUAL_HEX8(0x10, c->readRoml(0));
}

void test_factory_creates_easyflash() {
  auto c = buildEF();
  TEST_ASSERT_NOT_NULL(dynamic_cast<EasyFlashCart *>(c.get()));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_boots_in_ultimax);
  RUN_TEST(test_de02_16k_mode);
  RUN_TEST(test_de02_off);
  RUN_TEST(test_bank_register);
  RUN_TEST(test_io2_ram);
  RUN_TEST(test_eapi_program_via_romh);
  RUN_TEST(test_autoselect_both_chips);
  RUN_TEST(test_missing_banks_are_ff);
  RUN_TEST(test_apply_flash_bank_overlays_and_marks_dirty);
  RUN_TEST(test_reset_back_to_ultimax_bank0);
  RUN_TEST(test_factory_creates_easyflash);
  return UNITY_END();
}
