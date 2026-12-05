// Host tests for what happens when a game from the list is chosen
#include "GameAttach.h"
#include <initializer_list>
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_crt_resets_without_autostart() {
  for (bool cartIn : {false, true}) {
    for (bool startup : {false, true}) {
      AttachPlan p = planAttach(cartIn, true, startup);
      TEST_ASSERT_TRUE(p.detachCart);
      TEST_ASSERT_TRUE(p.reset);
      TEST_ASSERT_FALSE(p.autostart);
    }
  }
}
void test_d64_with_cart_detaches_resets_autostarts() {
  AttachPlan p = planAttach(true, false, false);
  TEST_ASSERT_TRUE(p.detachCart);
  TEST_ASSERT_TRUE(p.reset);
  TEST_ASSERT_TRUE(p.autostart);
}
void test_disk_change_without_cart_no_reset() {
  AttachPlan p = planAttach(false, false, false);
  TEST_ASSERT_FALSE(p.detachCart);
  TEST_ASSERT_FALSE(p.reset);
  TEST_ASSERT_FALSE(p.autostart);
}
void test_startup_d64_autostarts() {
  AttachPlan p = planAttach(false, false, true);
  TEST_ASSERT_FALSE(p.detachCart);
  TEST_ASSERT_FALSE(p.reset);
  TEST_ASSERT_TRUE(p.autostart);
}

// pending flash changes go to the .sav before anything is loaded: picking
// the same cartridge again must read the newest save
void test_inserted_cart_saved_before_loading() {
  TEST_ASSERT_TRUE(planAttach(true, true, false).saveFirst);
  TEST_ASSERT_TRUE(planAttach(true, false, false).saveFirst);
  TEST_ASSERT_FALSE(planAttach(false, true, false).saveFirst);
  TEST_ASSERT_FALSE(planAttach(false, false, true).saveFirst);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_crt_resets_without_autostart);
  RUN_TEST(test_d64_with_cart_detaches_resets_autostarts);
  RUN_TEST(test_disk_change_without_cart_no_reset);
  RUN_TEST(test_startup_d64_autostarts);
  RUN_TEST(test_inserted_cart_saved_before_loading);
  return UNITY_END();
}
