// t-64: helpers for the menu text and the game autostart (GPL-3.0)
#include "TextLogic.h"

uint8_t asciiToScreencode(char ch) {
  unsigned char c = (unsigned char)ch;
  if (c >= 'a' && c <= 'z') {
    return (uint8_t)(c - 'a' + 1);
  }
  if (c >= 'A' && c <= 'Z') {
    return (uint8_t)(c - 'A' + 65);
  }
  if (c >= 32 && c <= 63) {
    return c;
  }
  switch (c) {
  case '@': return 0;
  case '[': return 27;
  case ']': return 29;
  case '_': return 100;
  default: return '?';
  }
}

const uint8_t *autostartLoadKeys() {
  static const uint8_t keys[AUTOSTART_LOAD_KEYS_LEN] = {
      'L', 0xCF, '"', '*', '"', ',', '8', ',', '1', 13};
  return keys;
}

int findReadyRow(const uint8_t *screen, int fromRow) {
  static const uint8_t ready[6] = {18, 5, 1, 4, 25, 46};
  for (int row = fromRow < 0 ? 0 : fromRow; row < 25; row++) {
    const uint8_t *l = screen + row * 40;
    bool match = true;
    for (int i = 0; i < 6 && match; i++) {
      match = (l[i] & 0x7f) == ready[i];
    }
    if (match) {
      return row;
    }
  }
  return -1;
}
