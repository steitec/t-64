// t-64: T-Keyboard firmware events -> C64 keyboard matrix (GPL-3.0)
#include "EventKeyboard.h"
#include "../../keyboard/KeyMatrix.h"
#include "KeyMap.h"

namespace {
// T-Keyboard key number = column * 7 + row; tables as the original keyboard
// firmware (0 = no character)
const uint8_t kBase[EventKeyboard::KEY_COUNT] = {
    'q', 'w', 0,   'a', 0,   ' ', 0,   // sym, alt, mic
    'e', 's', 'd', 'p', 'x', 'z', 0,   // left shift
    'r', 'g', 't', 0,   'v', 'c', 'f', // right shift
    'u', 'h', 'y', 0,   'b', 'n', 'j', // enter
    'o', 'l', 'i', 0,   '$', 'm', 'k', // backspace
};
const uint8_t kSymbol[EventKeyboard::KEY_COUNT] = {
    '#', '1', 0,   '*', 0,   0,   '0', //
    '2', '4', '5', '@', '8', '7', 0,   //
    '3', '/', '(', 0,   '?', '9', '6', //
    '_', ':', ')', 0,   '!', ',', ';', //
    '+', '"', '-', 0,   0,   '.', '\'',
};
enum : uint8_t {
  KEY_SYM = 2, KEY_ALT = 4, KEY_LSHIFT = 13, KEY_RSHIFT = 17,
  KEY_ENTER = 24, KEY_BACKSPACE = 31
};

bool isLetter(uint8_t c) { return c >= 'a' && c <= 'z'; }
} // namespace

bool EventKeyboard::visible(const Slot &s, uint32_t nowMs) const {
  if (!s.used || s.hidden || s.fire) {
    return false;
  }
  if (!s.released) {
    return true;
  }
  // short tap: the C64 key stays for MIN_HOLD_MS after it appeared
  uint32_t lead = s.mods ? SHIFT_LEAD_MS : 0;
  return (uint32_t)(nowMs - s.pressMs) < lead + MIN_HOLD_MS;
}

void EventKeyboard::pressKey(uint8_t key, uint32_t nowMs, EventActions &a) {
  down[key] = true;
  ignored[key] = false;
  if (key == KEY_SYM || key == KEY_ALT || key == KEY_LSHIFT || key == KEY_RSHIFT) {
    return; // layer and modifier keys never reach the C64 themselves
  }
  const bool sym = down[KEY_SYM] && !ignored[KEY_SYM];
  const bool shift = (down[KEY_LSHIFT] && !ignored[KEY_LSHIFT]) ||
                     (down[KEY_RSHIFT] && !ignored[KEY_RSHIFT]);

  uint8_t ch;
  if (key == KEY_ENTER) {
    ch = 0x0d;
  } else if (key == KEY_BACKSPACE) {
    ch = 0x08;
  } else {
    ch = (sym && kSymbol[key]) ? kSymbol[key] : kBase[key];
  }
  if (!ch) {
    return; // mic without sym
  }
  C64Key c64 = mapTDeckChar(ch);
  a.menuChar = (shift && isLetter(ch)) ? (uint8_t)(ch - 32) : ch;
  if (!c64.valid) {
    return;
  }
  Slot &s = slots[key];
  s = Slot{};
  s.used = true;
  s.dc00 = c64.dc00;
  s.dc01 = c64.dc01;
  s.mods = c64.shiftctrl & (MOD_SHIFT | MOD_CTRL | MOD_CBM);
  s.pressMs = nowMs;
  s.seq = nextSeq++;
}

void EventKeyboard::releaseKey(uint8_t key, uint32_t nowMs, EventActions &a) {
  (void)a;
  const bool wasDown = down[key];
  down[key] = false;
  if (ignored[key] || !wasDown) {
    ignored[key] = false;
    return;
  }
  Slot &s = slots[key];
  if (s.used && !s.released) {
    s.released = true;
    s.releaseMs = nowMs;
  }
}

EventActions EventKeyboard::onEvent(uint8_t ev, uint32_t nowMs) {
  EventActions a;
  const uint8_t n = ev & 0x7f;
  if (n == 0 || n > KEY_COUNT) {
    return a;
  }
  const uint8_t key = n - 1;
  if (ev & 0x80) {
    releaseKey(key, nowMs, a);
  } else {
    pressKey(key, nowMs, a);
  }
  return a;
}

void EventKeyboard::matrix(uint32_t nowMs, uint8_t rows[8]) const {
  for (int i = 0; i < 8; i++) {
    rows[i] = 0;
  }
  // the newest visible key owns its synthesised shift
  uint32_t newest = 0;
  for (const Slot &s : slots) {
    if (visible(s, nowMs) && s.seq > newest) {
      newest = s.seq;
    }
  }
  for (const Slot &s : slots) {
    if (!visible(s, nowMs)) {
      continue;
    }
    uint8_t mods = s.mods;
    if (s.seq != newest) {
      mods &= (uint8_t)~MOD_SHIFT;
    }
    matrixAddModifiers(rows, mods);
    if (mods && (uint32_t)(nowMs - s.pressMs) < SHIFT_LEAD_MS) {
      continue; // modifier alone first, some games need it
    }
    matrixAddKey(rows, s.dc00, s.dc01);
  }
  if ((down[KEY_LSHIFT] && !ignored[KEY_LSHIFT]) || (down[KEY_RSHIFT] && !ignored[KEY_RSHIFT])) {
    matrixAddModifiers(rows, MOD_SHIFT);
  }
}

void EventKeyboard::releaseAll() {
  for (uint8_t k = 0; k < KEY_COUNT; k++) {
    slots[k] = Slot{};
    if (down[k]) {
      ignored[k] = true;
    }
  }
}
