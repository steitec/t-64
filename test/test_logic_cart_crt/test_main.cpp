// Host tests for the .crt parser and CRC32
#include "CrtBuilder.h"
#include "Crc32.h"
#include "CrtFile.h"
#include <cstring>
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_crc32_known_value() {
  const char *s = "123456789";
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926, crc32((const uint8_t *)s, 9));
}

void test_parses_8k_normal() {
  auto f = makeCrt(0, 0, 1, {{0, 0x8000, 0x2000, 0x11}});
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(f.data(), f.size(), img, err));
  TEST_ASSERT_EQUAL(0, img.hwType);
  TEST_ASSERT_TRUE(img.exromActive);
  TEST_ASSERT_FALSE(img.gameActive);
  TEST_ASSERT_EQUAL(1, img.chips.size());
  TEST_ASSERT_EQUAL_HEX16(0x8000, img.chips[0].loadAddr);
  TEST_ASSERT_EQUAL(0x2000, img.chips[0].size);
  TEST_ASSERT_EQUAL_HEX8(0x11, img.chips[0].data[0]);
  TEST_ASSERT_EQUAL_HEX8(0x11, img.chips[0].data[0x1FFF]);
}

void test_parses_easyflash_many_chips() {
  auto f = makeCrt(32, 1, 0,
                   {{0, 0x8000, 0x2000, 1}, {0, 0xA000, 0x2000, 2},
                    {5, 0x8000, 0x2000, 3}});
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(f.data(), f.size(), img, err));
  TEST_ASSERT_EQUAL(32, img.hwType);
  TEST_ASSERT_EQUAL(3, img.chips.size());
  TEST_ASSERT_EQUAL(0, img.chips[1].bank);
  TEST_ASSERT_EQUAL_HEX16(0xA000, img.chips[1].loadAddr);
  TEST_ASSERT_EQUAL(5, img.chips[2].bank);
  TEST_ASSERT_EQUAL_HEX8(3, img.chips[2].data[0]);
}

void test_rejects_bad_signature() {
  auto f = makeCrt(0, 0, 1, {{0, 0x8000, 0x2000, 0}});
  f[0] = 'X';
  CrtImage img;
  std::string err;
  TEST_ASSERT_FALSE(parseCrt(f.data(), f.size(), img, err));
  TEST_ASSERT_FALSE(err.empty());
}

void test_rejects_truncated_header() {
  auto f = makeCrt(0, 0, 1, {});
  CrtImage img;
  std::string err;
  TEST_ASSERT_FALSE(parseCrt(f.data(), 0x30, img, err));
  TEST_ASSERT_FALSE(err.empty());
}

void test_rejects_chip_past_end() {
  auto f = makeCrt(0, 0, 1, {{0, 0x8000, 0x2000, 0}});
  f.resize(0x40 + 0x10 + 100);
  CrtImage img;
  std::string err;
  TEST_ASSERT_FALSE(parseCrt(f.data(), f.size(), img, err));
  TEST_ASSERT_FALSE(err.empty());
}

void test_rejects_zero_size_chip() {
  auto f = makeCrt(0, 0, 1, {{0, 0x8000, 0, 0}});
  CrtImage img;
  std::string err;
  TEST_ASSERT_FALSE(parseCrt(f.data(), f.size(), img, err));
}

void test_rejects_bank_over_255() {
  auto f = makeCrt(0, 0, 1, {{256, 0x8000, 0x2000, 0}});
  CrtImage img;
  std::string err;
  TEST_ASSERT_FALSE(parseCrt(f.data(), f.size(), img, err));
}

void test_header_length_honoured() {
  auto f = makeCrt(0, 0, 1, {{0, 0x8000, 0x2000, 0x22}}, 0x50);
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(f.data(), f.size(), img, err));
  TEST_ASSERT_EQUAL(1, img.chips.size());
  TEST_ASSERT_EQUAL_HEX8(0x22, img.chips[0].data[0]);
}

void test_name_trimmed() {
  auto f = makeCrt(0, 0, 1, {{0, 0x8000, 0x2000, 0}}, 0x40, "MANIAC");
  CrtImage img;
  std::string err;
  TEST_ASSERT_TRUE(parseCrt(f.data(), f.size(), img, err));
  TEST_ASSERT_EQUAL_STRING("MANIAC", img.name.c_str());
}

// largest supported image: 1 MB EasyFlash/Magic Desk plus headers
void test_file_size_limit() {
  TEST_ASSERT_TRUE(crtFileSizeOk(902944));
  TEST_ASSERT_TRUE(crtFileSizeOk(CRT_MAX_FILE_SIZE));
  TEST_ASSERT_FALSE(crtFileSizeOk(CRT_MAX_FILE_SIZE + 1));
  TEST_ASSERT_FALSE(crtFileSizeOk(8u * 1024 * 1024));
  TEST_ASSERT_TRUE(CRT_MAX_FILE_SIZE >= 0x40 + 128 * (0x10 + 0x2000));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_crc32_known_value);
  RUN_TEST(test_parses_8k_normal);
  RUN_TEST(test_parses_easyflash_many_chips);
  RUN_TEST(test_rejects_bad_signature);
  RUN_TEST(test_rejects_truncated_header);
  RUN_TEST(test_rejects_chip_past_end);
  RUN_TEST(test_rejects_zero_size_chip);
  RUN_TEST(test_rejects_bank_over_255);
  RUN_TEST(test_header_length_honoured);
  RUN_TEST(test_name_trimmed);
  RUN_TEST(test_file_size_limit);
  return UNITY_END();
}
