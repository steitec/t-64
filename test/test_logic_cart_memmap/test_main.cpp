// Host tests for the PLA memory map (cartridge modes)
#include "MemMap.h"
#include <cstdio>
#include <unity.h>

void setUp() {}
void tearDown() {}

namespace {
constexpr Area R = Area::RAM, BAS = Area::BASIC, KER = Area::KERNAL,
               CH = Area::CHAR, IO = Area::IO, L = Area::ROML, H = Area::ROMH;

// columns: $8000-$9FFF, $A000-$BFFF, $D000-$DFFF, $E000-$FFFF; index = port
struct Row {
  Area c8, ca, cd, ce;
};

void checkRows(const Row rows[8], bool exrom, bool game) {
  for (int port = 0; port < 8; port++) {
    Area m[16];
    computeMemMap(port, exrom, game, m);
    const Row &r = rows[port];
    for (int b = 0; b < 16; b++) {
      Area want;
      if (b < 8 || b == 0xC) {
        want = R;
      } else if (b <= 9) {
        want = r.c8;
      } else if (b <= 0xB) {
        want = r.ca;
      } else if (b == 0xD) {
        want = r.cd;
      } else {
        want = r.ce;
      }
      char msg[40];
      snprintf(msg, sizeof(msg), "port %d block %X", port, b);
      TEST_ASSERT_EQUAL_MESSAGE((int)want, (int)m[b], msg);
    }
  }
}
} // namespace

void test_standard_modes_match_table() {
  const Row rows[8] = {{R, R, R, R},     {R, R, CH, R},   {R, R, CH, KER},
                       {R, BAS, CH, KER}, {R, R, R, R},    {R, R, IO, R},
                       {R, R, IO, KER},   {R, BAS, IO, KER}};
  checkRows(rows, false, false);
}

void test_8k_modes_match_table() {
  const Row rows[8] = {{R, R, R, R},     {R, R, CH, R},   {R, R, CH, KER},
                       {L, BAS, CH, KER}, {R, R, R, R},    {R, R, IO, R},
                       {R, R, IO, KER},   {L, BAS, IO, KER}};
  checkRows(rows, true, false);
}

void test_16k_modes_match_table() {
  const Row rows[8] = {{R, R, R, R},    {R, R, R, R},    {R, H, CH, KER},
                       {L, H, CH, KER}, {R, R, R, R},    {R, R, IO, R},
                       {R, H, IO, KER}, {L, H, IO, KER}};
  checkRows(rows, true, true);
}

void test_ultimax_all_ports() {
  for (int port = 0; port < 8; port++) {
    Area m[16];
    computeMemMap(port, false, true, m);
    TEST_ASSERT_EQUAL((int)R, (int)m[0]);
    for (int b = 1; b <= 7; b++) {
      TEST_ASSERT_EQUAL((int)Area::OPEN, (int)m[b]);
    }
    TEST_ASSERT_EQUAL((int)L, (int)m[8]);
    TEST_ASSERT_EQUAL((int)L, (int)m[9]);
    for (int b = 0xA; b <= 0xC; b++) {
      TEST_ASSERT_EQUAL((int)Area::OPEN, (int)m[b]);
    }
    TEST_ASSERT_EQUAL((int)IO, (int)m[0xD]);
    TEST_ASSERT_EQUAL((int)H, (int)m[0xE]);
    TEST_ASSERT_EQUAL((int)H, (int)m[0xF]);
  }
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_standard_modes_match_table);
  RUN_TEST(test_8k_modes_match_table);
  RUN_TEST(test_16k_modes_match_table);
  RUN_TEST(test_ultimax_all_ports);
  return UNITY_END();
}
