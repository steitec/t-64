// Host tests for the .t64 tape image reader
#include "T64File.h"
#include <string>
#include <unity.h>
#include <vector>

void setUp() {}
void tearDown() {}

namespace {
struct Entry {
  uint8_t type;
  uint16_t start, end;
  uint32_t offset;
};

void put16(std::vector<uint8_t> &v, size_t at, uint16_t x) {
  v[at] = x & 0xff;
  v[at + 1] = x >> 8;
}

// header, maxEntries directory slots, then payload
std::vector<uint8_t> makeT64(uint16_t maxEntries, const std::vector<Entry> &entries,
                             const std::vector<uint8_t> &payload) {
  std::vector<uint8_t> v(0x40 + 32 * maxEntries, 0);
  const char sig[] = "C64S tape image file";
  std::copy(sig, sig + sizeof(sig) - 1, v.begin());
  put16(v, 0x20, 0x0101);
  put16(v, 0x22, maxEntries);
  put16(v, 0x24, (uint16_t)entries.size());
  for (size_t i = 0; i < entries.size(); i++) {
    size_t e = 0x40 + 32 * i;
    v[e] = entries[i].type;
    v[e + 1] = 0x82;
    put16(v, e + 2, entries[i].start);
    put16(v, e + 4, entries[i].end);
    put16(v, e + 8, entries[i].offset & 0xffff);
    put16(v, e + 10, entries[i].offset >> 16);
  }
  v.insert(v.end(), payload.begin(), payload.end());
  return v;
}

std::vector<uint8_t> bytes(size_t n, uint8_t first = 1) {
  std::vector<uint8_t> b(n);
  for (size_t i = 0; i < n; i++) {
    b[i] = (uint8_t)(first + i);
  }
  return b;
}
} // namespace

void test_reads_first_program() {
  auto img = makeT64(1, {{1, 0x0801, 0x0806, 0x60}}, bytes(5));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL_HEX16(0x0801, p.loadAddr);
  TEST_ASSERT_EQUAL(5, p.data.size());
  TEST_ASSERT_EQUAL(1, p.data[0]);
  TEST_ASSERT_EQUAL(5, p.data[4]);
}
void test_bad_end_address_uses_file_size() {
  auto img = makeT64(1, {{1, 0x0801, 0xC3C6, 0x60}}, bytes(300));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(300, p.data.size());
}
void test_end_beyond_file_clamped() {
  auto img = makeT64(1, {{1, 0x0801, 0x2000, 0x60}}, bytes(10));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(10, p.data.size());
}
void test_padding_after_program_ignored() {
  auto img = makeT64(1, {{1, 0x0801, 0x0804, 0x60}}, bytes(64));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(3, p.data.size());
}
void test_bad_end_stops_at_next_program() {
  // second entry listed first in the file data: offsets decide
  auto img = makeT64(2, {{1, 0x0801, 0xC3C6, 0x80}, {1, 0xc000, 0xC3C6, 0x80 + 20}},
                     bytes(40));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(20, p.data.size());
}
void test_skips_free_slots() {
  auto img = makeT64(3, {{0, 0, 0, 0}, {1, 0x1000, 0x1002, 0xa0}}, bytes(2, 7));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL_HEX16(0x1000, p.loadAddr);
  TEST_ASSERT_EQUAL(7, p.data[0]);
}
void test_max_entries_zero_reads_one_slot() {
  auto img = makeT64(1, {{1, 0x0801, 0x0803, 0x60}}, bytes(2));
  img[0x22] = 0;
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(2, p.data.size());
}
void test_does_not_wrap_past_64k() {
  auto img = makeT64(1, {{1, 0xfff0, 0xC3C6, 0x60}}, bytes(40));
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(16, p.data.size());
}
void test_rejects_wrong_signature() {
  auto img = makeT64(1, {{1, 0x0801, 0x0806, 0x60}}, bytes(5));
  img[0] = 'X';
  T64Prg p;
  std::string err;
  TEST_ASSERT_FALSE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_FALSE(err.empty());
}
void test_rejects_short_file() {
  std::vector<uint8_t> img(0x20, 'C');
  T64Prg p;
  std::string err;
  TEST_ASSERT_FALSE(parseT64(img.data(), img.size(), p, err));
}
void test_rejects_empty_directory() {
  auto img = makeT64(2, {}, bytes(5));
  T64Prg p;
  std::string err;
  TEST_ASSERT_FALSE(parseT64(img.data(), img.size(), p, err));
}
void test_rejects_offset_outside_file() {
  auto img = makeT64(1, {{1, 0x0801, 0x0806, 0x5000}}, bytes(5));
  T64Prg p;
  std::string err;
  TEST_ASSERT_FALSE(parseT64(img.data(), img.size(), p, err));
}
void test_directory_larger_than_file_is_cut() {
  auto img = makeT64(1, {{1, 0x0801, 0x0806, 0x60}}, bytes(5));
  img[0x22] = 0xff; // claims 255 slots
  T64Prg p;
  std::string err;
  TEST_ASSERT_TRUE(parseT64(img.data(), img.size(), p, err));
  TEST_ASSERT_EQUAL(5, p.data.size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_reads_first_program);
  RUN_TEST(test_bad_end_address_uses_file_size);
  RUN_TEST(test_end_beyond_file_clamped);
  RUN_TEST(test_padding_after_program_ignored);
  RUN_TEST(test_bad_end_stops_at_next_program);
  RUN_TEST(test_skips_free_slots);
  RUN_TEST(test_max_entries_zero_reads_one_slot);
  RUN_TEST(test_does_not_wrap_past_64k);
  RUN_TEST(test_rejects_wrong_signature);
  RUN_TEST(test_rejects_short_file);
  RUN_TEST(test_rejects_empty_directory);
  RUN_TEST(test_rejects_offset_outside_file);
  RUN_TEST(test_directory_larger_than_file_is_cut);
  return UNITY_END();
}
