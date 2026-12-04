// t-64: T-Deck keyboard characters -> C64 keyboard matrix (GPL-3.0)
#ifndef TDECK_KEYMAP_H
#define TDECK_KEYMAP_H
#include <cstdint>

// dc00/dc01: active-low matrix column/row like src/keyboard/C64Keycodes_inc.h,
// shiftctrl: bit0 shift, bit1 ctrl, bit2 commodore (KeyboardDriver).
// restore: not a matrix key, the driver triggers an NMI instead.
struct C64Key {
  uint8_t dc00;
  uint8_t dc01;
  uint8_t shiftctrl;
  bool valid;
  bool restore;
};

enum class SpecialKey : uint8_t {
  F1, F2, F3, F4, F5, F6, F7, F8,
  RunStop, Restore, CBM, Ctrl,
  CrsrUp, CrsrDown, CrsrLeft, CrsrRight,
  ClrHome, ShiftRunStop
};

// one byte as delivered by the stock T-Deck keyboard firmware (I2C 0x55)
C64Key mapTDeckChar(uint8_t ch);
C64Key mapSpecialKey(SpecialKey k);

#endif // TDECK_KEYMAP_H
