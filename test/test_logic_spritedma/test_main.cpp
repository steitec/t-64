// Host tests for the VIC sprite DMA sequencer
#include "SpriteDma.h"
#include <cstring>
#include <unity.h>

static uint8_t regs[0x40];
static SpriteDma dma;

void setUp() {
  memset(regs, 0, sizeof(regs));
  dma.reset();
}
void tearDown() {}

static void setY(uint8_t nr, uint8_t y) { regs[0x01 + nr * 2] = y; }

// run the ends of the rasterlines from..to (inclusive); afterwards the state
// describes rasterline to + 1
static void run(uint16_t from, uint16_t to) {
  for (uint16_t r = from; r <= to; r++) {
    dma.endOfLine(r, regs);
  }
}

void test_disabled_sprite_never_shown() {
  setY(0, 100);
  run(0, 311);
  TEST_ASSERT_FALSE(dma.shown(0));
}

void test_sprite_shows_21_rows_from_y_plus_1() {
  regs[0x15] = 1;
  setY(0, 100);
  run(0, 99);
  TEST_ASSERT_FALSE(dma.shown(0)); // line 100
  for (uint8_t row = 0; row < 21; row++) {
    dma.endOfLine(100 + row, regs); // state for line 101 + row
    TEST_ASSERT_TRUE(dma.shown(0));
    TEST_ASSERT_EQUAL_UINT8(row, dma.row(0));
  }
  dma.endOfLine(121, regs); // line 122
  TEST_ASSERT_FALSE(dma.shown(0));
}

void test_y_change_while_running_does_not_cut_sprite() {
  regs[0x15] = 1;
  setY(0, 100);
  run(0, 104);
  setY(0, 121); // multiplexer moves the sprite down for the next part
  run(105, 119);
  TEST_ASSERT_TRUE(dma.shown(0)); // line 120: still row 19 of the first part
  TEST_ASSERT_EQUAL_UINT8(19, dma.row(0));
}

void test_restart_directly_below() {
  regs[0x15] = 1;
  setY(0, 100);
  run(0, 104);
  setY(0, 121);
  run(105, 120); // line 121: last row of the first part
  TEST_ASSERT_EQUAL_UINT8(20, dma.row(0));
  dma.endOfLine(121, regs); // line 122: first row of the second part
  TEST_ASSERT_TRUE(dma.shown(0));
  TEST_ASSERT_EQUAL_UINT8(0, dma.row(0));
}

void test_y_set_behind_raster_shows_nothing() {
  regs[0x15] = 1;
  setY(0, 100);
  run(0, 110);
  TEST_ASSERT_TRUE(dma.shown(0));
  run(111, 130);
  TEST_ASSERT_FALSE(dma.shown(0));
  setY(0, 120); // already passed in this frame
  run(131, 255);
  TEST_ASSERT_FALSE(dma.shown(0));
}

void test_y_expanded_each_row_twice() {
  regs[0x15] = 1;
  regs[0x17] = 1;
  setY(0, 100);
  run(0, 100); // line 101
  for (uint8_t row = 0; row < 21; row++) {
    TEST_ASSERT_TRUE(dma.shown(0));
    TEST_ASSERT_EQUAL_UINT8(row, dma.row(0));
    dma.endOfLine(101 + row * 2, regs);
    TEST_ASSERT_TRUE(dma.shown(0));
    TEST_ASSERT_EQUAL_UINT8(row, dma.row(0));
    dma.endOfLine(102 + row * 2, regs);
  }
  TEST_ASSERT_FALSE(dma.shown(0)); // line 143
}

void test_disable_while_running_keeps_drawing() {
  regs[0x15] = 1;
  setY(0, 100);
  run(0, 105);
  regs[0x15] = 0; // the enable bit only starts a sprite
  run(106, 110);
  TEST_ASSERT_TRUE(dma.shown(0));
  run(111, 125);
  TEST_ASSERT_FALSE(dma.shown(0));
}

void test_sprites_independent() {
  regs[0x15] = 0x81;
  setY(0, 100);
  setY(7, 110);
  run(0, 110); // line 111
  TEST_ASSERT_EQUAL_UINT8(10, dma.row(0));
  TEST_ASSERT_EQUAL_UINT8(0, dma.row(7));
  TEST_ASSERT_TRUE(dma.shown(7));
  TEST_ASSERT_FALSE(dma.shown(3));
}

void test_y_matches_low_byte_of_raster() {
  regs[0x15] = 1;
  setY(0, 10);
  run(0, 266); // raster 266 & 0xff == 10
  TEST_ASSERT_TRUE(dma.shown(0));
  TEST_ASSERT_EQUAL_UINT8(0, dma.row(0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_disabled_sprite_never_shown);
  RUN_TEST(test_sprite_shows_21_rows_from_y_plus_1);
  RUN_TEST(test_y_change_while_running_does_not_cut_sprite);
  RUN_TEST(test_restart_directly_below);
  RUN_TEST(test_y_set_behind_raster_shows_nothing);
  RUN_TEST(test_y_expanded_each_row_twice);
  RUN_TEST(test_disable_while_running_keeps_drawing);
  RUN_TEST(test_sprites_independent);
  RUN_TEST(test_y_matches_low_byte_of_raster);
  return UNITY_END();
}
