// t-64: C64 keyboard matrix as seen through CIA1 (GPL-3.0)
#ifndef KEYMATRIX_H
#define KEYMATRIX_H
#include <cstdint>

// modifier bits as returned by KeyboardDriver::getShiftctrlcode()
constexpr uint8_t MOD_SHIFT = 1, MOD_CTRL = 2, MOD_CBM = 4;

// Value read on the other port when `selected` drives the matrix.
// Forward (reverse == false): selected = rows on port A ($DC00), result =
// columns on port B. Reverse: selected = columns on port B, result = rows.
// The main key is (row, col) as active-low one-bit masks (0xff = no key);
// shift appears as left (row 1/col 7) and right shift (row 6/col 4).
inline uint8_t scanKeyMatrix(uint8_t selected, uint8_t row, uint8_t col,
                             uint8_t modifiers, bool reverse) {
  struct K {
    uint8_t row, col;
  };
  const K keys[] = {
      {row, col},
      {(modifiers & MOD_SHIFT) ? uint8_t(0xfd) : uint8_t(0xff), 0x7f},
      {(modifiers & MOD_SHIFT) ? uint8_t(0xbf) : uint8_t(0xff), 0xef},
      {(modifiers & MOD_CTRL) ? uint8_t(0x7f) : uint8_t(0xff), 0xfb},
      {(modifiers & MOD_CBM) ? uint8_t(0x7f) : uint8_t(0xff), 0xdf},
  };
  uint8_t result = 0xff;
  for (const K &k : keys) {
    if (k.row == 0xff || k.col == 0xff) {
      continue; // not pressed
    }
    uint8_t driven = reverse ? k.col : k.row;
    uint8_t sensed = reverse ? k.row : k.col;
    if ((uint8_t)~selected & (uint8_t)~driven) {
      result &= sensed;
    }
  }
  return result;
}
#endif // KEYMATRIX_H
