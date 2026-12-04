// t-64: T-Deck keyboard characters -> C64 keyboard matrix (GPL-3.0)
#include "KeyMap.h"
#include "../../keyboard/C64Keycodes.h"

namespace {
constexpr C64Key k(const CodeTripleS &c, uint8_t extraShift = 0) {
  return C64Key{c.dc00, c.dc01, (uint8_t)(c.modifier | extraShift), true, false};
}
constexpr C64Key NONE{0xff, 0xff, 0, false, false};
} // namespace

C64Key mapTDeckChar(uint8_t ch) {
  switch (ch) {
  case 'a': return k(C64_KEYCODE_A); case 'b': return k(C64_KEYCODE_B);
  case 'c': return k(C64_KEYCODE_C); case 'd': return k(C64_KEYCODE_D);
  case 'e': return k(C64_KEYCODE_E); case 'f': return k(C64_KEYCODE_F);
  case 'g': return k(C64_KEYCODE_G); case 'h': return k(C64_KEYCODE_H);
  case 'i': return k(C64_KEYCODE_I); case 'j': return k(C64_KEYCODE_J);
  case 'k': return k(C64_KEYCODE_K); case 'l': return k(C64_KEYCODE_L);
  case 'm': return k(C64_KEYCODE_M); case 'n': return k(C64_KEYCODE_N);
  case 'o': return k(C64_KEYCODE_O); case 'p': return k(C64_KEYCODE_P);
  case 'q': return k(C64_KEYCODE_Q); case 'r': return k(C64_KEYCODE_R);
  case 's': return k(C64_KEYCODE_S); case 't': return k(C64_KEYCODE_T);
  case 'u': return k(C64_KEYCODE_U); case 'v': return k(C64_KEYCODE_V);
  case 'w': return k(C64_KEYCODE_W); case 'x': return k(C64_KEYCODE_X);
  case 'y': return k(C64_KEYCODE_Y); case 'z': return k(C64_KEYCODE_Z);
  case '0': return k(C64_KEYCODE_0); case '1': return k(C64_KEYCODE_1);
  case '2': return k(C64_KEYCODE_2); case '3': return k(C64_KEYCODE_3);
  case '4': return k(C64_KEYCODE_4); case '5': return k(C64_KEYCODE_5);
  case '6': return k(C64_KEYCODE_6); case '7': return k(C64_KEYCODE_7);
  case '8': return k(C64_KEYCODE_8); case '9': return k(C64_KEYCODE_9);
  case 0x0d: return k(C64_KEYCODE_RETURN);
  case 0x08: return k(C64_KEYCODE_DEL);
  case ' ': return k(C64_KEYCODE_SPACE);
  case '"': return k(C64_KEYCODE_QUOTEDBL);
  case '$': return k(C64_KEYCODE_DOLLAR);
  case '#': return k(C64_KEYCODE_HASH);
  case '(': return k(C64_KEYCODE_LEFTPAREN);
  case ')': return k(C64_KEYCODE_RIGHTPAREN);
  case '+': return k(C64_KEYCODE_PLUS);
  case '-': return k(C64_KEYCODE_MINUS);
  case '@': return k(C64_KEYCODE_AT);
  case '*': return k(C64_KEYCODE_ASTERISK);
  case '/': return k(C64_KEYCODE_SLASH);
  case ':': return k(C64_KEYCODE_COLON);
  case ';': return k(C64_KEYCODE_SEMICOLON);
  case '\'': return k(C64_KEYCODE_QUOTE);
  case '?': return k(C64_KEYCODE_QUESTION);
  case '!': return k(C64_KEYCODE_EXCLAIM);
  case ',': return k(C64_KEYCODE_COMMA);
  case '.': return k(C64_KEYCODE_PERIOD);
  case '_': return k(C64_KEYCODE_LEFTARROW);
  case '=': return k(C64_KEYCODE_EQUALS);
  case '%': return k(C64_KEYCODE_PERCENT);
  case '&': return k(C64_KEYCODE_AMPERSAND);
  case '<': return k(C64_KEYCODE_LESS);
  case '>': return k(C64_KEYCODE_GREATER);
  default:
    break;
  }
  if (ch >= 'A' && ch <= 'Z') {
    C64Key key = mapTDeckChar((uint8_t)(ch - 'A' + 'a'));
    key.shiftctrl |= 0x01;
    return key;
  }
  return NONE;
}

C64Key mapSpecialKey(SpecialKey s) {
  switch (s) {
  case SpecialKey::F1: return k(C64_KEYCODE_F1);
  case SpecialKey::F2: return k(C64_KEYCODE_F1, 0x01);
  case SpecialKey::F3: return k(C64_KEYCODE_F3);
  case SpecialKey::F4: return k(C64_KEYCODE_F3, 0x01);
  case SpecialKey::F5: return k(C64_KEYCODE_F5);
  case SpecialKey::F6: return k(C64_KEYCODE_F5, 0x01);
  case SpecialKey::F7: return k(C64_KEYCODE_F7);
  case SpecialKey::F8: return k(C64_KEYCODE_F7, 0x01);
  case SpecialKey::RunStop: return C64Key{0x7f, 0x7f, 0x00, true, false};
  case SpecialKey::ShiftRunStop: return C64Key{0x7f, 0x7f, 0x01, true, false};
  case SpecialKey::Restore: return C64Key{0xff, 0xff, 0x00, true, true};
  case SpecialKey::CBM: return k(C64_KEYCODE_COMMODORE);
  case SpecialKey::Ctrl: return k(C64_KEYCODE_CTRL);
  case SpecialKey::CrsrUp: return k(C64_KEYCODE_UP);
  case SpecialKey::CrsrDown: return k(C64_KEYCODE_DOWN);
  case SpecialKey::CrsrLeft: return k(C64_KEYCODE_LEFT);
  case SpecialKey::CrsrRight: return k(C64_KEYCODE_RIGHT);
  case SpecialKey::ClrHome: return k(C64_KEYCODE_HOME);
  }
  return NONE;
}
