// Host tests for the .sav format and the save timer
#include "SavFile.h"
#include "SaveTimer.h"
#include <unity.h>
#include <vector>

void setUp() {}
void tearDown() {}

namespace {
std::vector<uint8_t> a(0x2000, 0xAA), b(0x2000, 0xBB);
std::vector<SavBank> twoBanks() { return {{0, 3, a.data()}, {1, 63, b.data()}}; }
} // namespace

void test_roundtrip() {
  auto s = buildSav(32, 0x12345678, twoBanks());
  std::vector<SavBank> out;
  TEST_ASSERT_TRUE(parseSav(s.data(), s.size(), 32, 0x12345678, out));
  TEST_ASSERT_EQUAL(2, out.size());
  TEST_ASSERT_EQUAL(0, out[0].chip);
  TEST_ASSERT_EQUAL(3, out[0].bank);
  TEST_ASSERT_EQUAL_HEX8(0xAA, out[0].data[0x1FFF]);
  TEST_ASSERT_EQUAL(1, out[1].chip);
  TEST_ASSERT_EQUAL(63, out[1].bank);
  TEST_ASSERT_EQUAL_HEX8(0xBB, out[1].data[0]);
}

void test_rejects_other_crc() {
  auto s = buildSav(32, 0x12345678, twoBanks());
  std::vector<SavBank> out;
  TEST_ASSERT_FALSE(parseSav(s.data(), s.size(), 32, 0x12345679, out));
}

void test_rejects_other_hwtype() {
  auto s = buildSav(32, 1, twoBanks());
  std::vector<SavBank> out;
  TEST_ASSERT_FALSE(parseSav(s.data(), s.size(), 5, 1, out));
}

void test_rejects_truncated() {
  auto s = buildSav(32, 1, twoBanks());
  std::vector<SavBank> out;
  TEST_ASSERT_FALSE(parseSav(s.data(), s.size() - 1, 32, 1, out));
  TEST_ASSERT_FALSE(parseSav(s.data(), 10, 32, 1, out));
}

void test_rejects_trailing_garbage() {
  auto s = buildSav(32, 1, twoBanks());
  s.push_back(0);
  std::vector<SavBank> out;
  TEST_ASSERT_FALSE(parseSav(s.data(), s.size(), 32, 1, out));
}

void test_rejects_bad_magic_and_version() {
  auto s = buildSav(32, 1, twoBanks());
  std::vector<SavBank> out;
  s[0] = 'X';
  TEST_ASSERT_FALSE(parseSav(s.data(), s.size(), 32, 1, out));
  s = buildSav(32, 1, twoBanks());
  s[6] = 2;
  TEST_ASSERT_FALSE(parseSav(s.data(), s.size(), 32, 1, out));
}

void test_empty_bank_list_ok() {
  auto s = buildSav(32, 1, {});
  std::vector<SavBank> out;
  TEST_ASSERT_TRUE(parseSav(s.data(), s.size(), 32, 1, out));
  TEST_ASSERT_EQUAL(0, out.size());
}

void test_timer_not_due_before_delay() {
  SaveTimer t;
  t.reset(0);
  TEST_ASSERT_FALSE(t.due(1, 1000)); // change seen at 1000 ms
  TEST_ASSERT_FALSE(t.due(1, 3000));
  TEST_ASSERT_TRUE(t.due(1, 3600));
}

void test_timer_restarts_on_new_writes() {
  SaveTimer t;
  t.reset(0);
  t.due(1, 1000);
  t.due(2, 3000);
  TEST_ASSERT_FALSE(t.due(2, 3600));
  TEST_ASSERT_TRUE(t.due(2, 5600));
}

void test_timer_pending_until_saved() {
  SaveTimer t;
  t.reset(5);
  TEST_ASSERT_FALSE(t.pending(5));
  TEST_ASSERT_TRUE(t.pending(6));
  t.saved(6);
  TEST_ASSERT_FALSE(t.pending(6));
  TEST_ASSERT_FALSE(t.due(6, 100000));
}

void test_timer_not_due_without_changes() {
  SaveTimer t;
  t.reset(3);
  TEST_ASSERT_FALSE(t.due(3, 0));
  TEST_ASSERT_FALSE(t.due(3, 100000));
}

void test_timer_failed_retries_after_delay() {
  SaveTimer t;
  t.reset(0);
  t.due(1, 1000);
  TEST_ASSERT_TRUE(t.due(1, 3600));
  t.failed(3600);
  TEST_ASSERT_FALSE(t.due(1, 4000));
  TEST_ASSERT_TRUE(t.due(1, 6100));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_roundtrip);
  RUN_TEST(test_rejects_other_crc);
  RUN_TEST(test_rejects_other_hwtype);
  RUN_TEST(test_rejects_truncated);
  RUN_TEST(test_rejects_trailing_garbage);
  RUN_TEST(test_rejects_bad_magic_and_version);
  RUN_TEST(test_empty_bank_list_ok);
  RUN_TEST(test_timer_not_due_before_delay);
  RUN_TEST(test_timer_restarts_on_new_writes);
  RUN_TEST(test_timer_pending_until_saved);
  RUN_TEST(test_timer_not_due_without_changes);
  RUN_TEST(test_timer_failed_retries_after_delay);
  return UNITY_END();
}
