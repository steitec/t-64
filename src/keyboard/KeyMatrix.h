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
// shift is the left shift key (row 1/col 7) only: games that decode the
// whole matrix must see shift alone as one key.
inline uint8_t scanKeyMatrix(uint8_t selected, uint8_t row, uint8_t col,
                             uint8_t modifiers, bool reverse) {
  struct K {
    uint8_t row, col;
  };
  const K keys[] = {
      {row, col},
      {(modifiers & MOD_SHIFT) ? uint8_t(0xfd) : uint8_t(0xff), 0x7f},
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
// ---- full matrix: drivers that report every held key ----
// rows[r] bit c set = key (row r, column c) pressed (active high), r/c as the
// bit positions of the active-low dc00/dc01 masks used above.

inline int matrixBit(uint8_t activeLowMask) {
  for (int i = 0; i < 8; i++) {
    if (!(activeLowMask & (1 << i))) {
      return i;
    }
  }
  return -1;
}

// add one key given as active-low one-bit masks (0xff = no key)
inline void matrixAddKey(uint8_t rows[8], uint8_t dc00, uint8_t dc01) {
  int r = matrixBit(dc00);
  int c = matrixBit(dc01);
  if (r >= 0 && c >= 0) {
    rows[r] |= (uint8_t)(1 << c);
  }
}

// add shift (left shift), ctrl and C= at their matrix positions
inline void matrixAddModifiers(uint8_t rows[8], uint8_t modifiers) {
  if (modifiers & MOD_SHIFT) matrixAddKey(rows, 0xfd, 0x7f);
  if (modifiers & MOD_CTRL) matrixAddKey(rows, 0x7f, 0xfb);
  if (modifiers & MOD_CBM) matrixAddKey(rows, 0x7f, 0xdf);
}

// same semantics as scanKeyMatrix(), for any number of held keys
inline uint8_t scanFullMatrix(uint8_t selected, const uint8_t rows[8], bool reverse) {
  uint8_t result = 0xff;
  for (int r = 0; r < 8; r++) {
    if (!rows[r]) {
      continue;
    }
    if (reverse) {
      if (rows[r] & (uint8_t)~selected) {
        result &= (uint8_t) ~(1 << r);
      }
    } else if (!(selected & (1 << r))) {
      result &= (uint8_t)~rows[r];
    }
  }
  return result;
}
#endif // KEYMATRIX_H
