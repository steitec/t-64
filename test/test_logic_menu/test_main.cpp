// Host tests for the in-game menu model and settings helpers
#include "MenuModel.h"
#include <cstring>
#include <unity.h>

void setUp() {}
void tearDown() {}

static bool hasItem(const std::vector<MenuItem> &items, MenuItem id) {
  for (auto i : items) {
    if (i == id) return true;
  }
  return false;
}

void test_tboot_item_only_under_tboot() {
  TEST_ASSERT_TRUE(hasItem(menuItems(true), MenuItem::BackToTBoot));
  TEST_ASSERT_FALSE(hasItem(menuItems(false), MenuItem::BackToTBoot));
}
void test_first_item_is_continue() {
  TEST_ASSERT_TRUE(menuItems(false)[0] == MenuItem::Continue);
}
void test_all_required_items_present() {
  auto m = menuItems(false);
  for (MenuItem id : {MenuItem::SpecialKeys, MenuItem::ChangeDisk, MenuItem::JoyPort,
                      MenuItem::Volume, MenuItem::TrackballHold, MenuItem::FireKey,
                      MenuItem::Reset,
                      MenuItem::PowerOff}) {
    TEST_ASSERT_TRUE(hasItem(m, id));
  }
}
void test_game_port_key_fits_nvs_and_is_stable() {
  std::string k = gamePortKey("BoulderDash_UX1_Trilogy_2023");
  TEST_ASSERT_TRUE(k.size() <= 15);
  TEST_ASSERT_EQUAL_STRING(k.c_str(), gamePortKey("BoulderDash_UX1_Trilogy_2023").c_str());
  TEST_ASSERT_TRUE(k != gamePortKey("B.C._II_-_Grog's_Revenge"));
  TEST_ASSERT_EQUAL('p', k[0]);
}
void test_adjust_clamps() {
  TEST_ASSERT_EQUAL(250, adjustSetting(240, +1, 10, 60, 250));
  TEST_ASSERT_EQUAL(250, adjustSetting(250, +1, 10, 60, 250));
  TEST_ASSERT_EQUAL(60, adjustSetting(60, -1, 10, 60, 250));
  TEST_ASSERT_EQUAL(110, adjustSetting(120, -1, 10, 60, 250));
}
void test_toggle_port() {
  TEST_ASSERT_EQUAL(1, togglePort(2));
  TEST_ASSERT_EQUAL(2, togglePort(1));
  TEST_ASSERT_EQUAL(2, togglePort(0));
}
void test_special_key_labels_cover_all_keys() {
  TEST_ASSERT_EQUAL(18, SPECIAL_KEY_COUNT);
  for (int i = 0; i < SPECIAL_KEY_COUNT; i++) {
    TEST_ASSERT_TRUE(strlen(specialKeyLabel((SpecialKey)i)) > 0);
  }
  TEST_ASSERT_EQUAL_STRING("RUN/STOP", specialKeyLabel(SpecialKey::RunStop));
}

void test_fire_key_cycles_off_space_a() {
  TEST_ASSERT_EQUAL_UINT8(' ', nextFireKey(0, 1));
  TEST_ASSERT_EQUAL_UINT8('a', nextFireKey(' ', 1));
  TEST_ASSERT_EQUAL_UINT8(0, nextFireKey('a', 1));
  TEST_ASSERT_EQUAL_UINT8('a', nextFireKey(0, -1));
  TEST_ASSERT_EQUAL_UINT8(0, nextFireKey(' ', -1));
}
void test_fire_key_unknown_value_restarts_at_off() {
  TEST_ASSERT_EQUAL_UINT8(' ', nextFireKey('x', 1));
}
void test_fire_key_matches_case_insensitive() {
  TEST_ASSERT_TRUE(isFireKey('a', 'a'));
  TEST_ASSERT_TRUE(isFireKey('A', 'a'));
  TEST_ASSERT_TRUE(isFireKey(' ', ' '));
  TEST_ASSERT_FALSE(isFireKey(' ', 'a'));
  TEST_ASSERT_FALSE(isFireKey('b', 'a'));
  TEST_ASSERT_FALSE(isFireKey(0, 0)); // off never fires
  TEST_ASSERT_FALSE(isFireKey(' ', 0));
}
void test_fire_key_labels() {
  TEST_ASSERT_EQUAL_STRING("off", fireKeyLabel(0));
  TEST_ASSERT_EQUAL_STRING("Space", fireKeyLabel(' '));
  TEST_ASSERT_EQUAL_STRING("A", fireKeyLabel('a'));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_tboot_item_only_under_tboot);
  RUN_TEST(test_first_item_is_continue);
  RUN_TEST(test_all_required_items_present);
  RUN_TEST(test_game_port_key_fits_nvs_and_is_stable);
  RUN_TEST(test_adjust_clamps);
  RUN_TEST(test_toggle_port);
  RUN_TEST(test_special_key_labels_cover_all_keys);
  RUN_TEST(test_fire_key_cycles_off_space_a);
  RUN_TEST(test_fire_key_unknown_value_restarts_at_off);
  RUN_TEST(test_fire_key_matches_case_insensitive);
  RUN_TEST(test_fire_key_labels);
  return UNITY_END();
}
