// t-64: T-Keyboard firmware events -> C64 keyboard matrix (GPL-3.0)
#include "EventKeyboard.h"
#include "../../keyboard/KeyMatrix.h"
#include "KeyMap.h"
#include "MenuModel.h"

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
  KEY_Q = 0, KEY_W = 1, KEY_SYM = 2, KEY_ALT = 4, KEY_E = 7, KEY_S = 8, KEY_D = 9,
  KEY_X = 11, KEY_Z = 12, KEY_LSHIFT = 13, KEY_R = 14, KEY_RSHIFT = 17, KEY_C = 19,
  KEY_F = 20, KEY_ENTER = 24, KEY_B = 25, KEY_BACKSPACE = 31, KEY_K = 34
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

// Alt held at press time. Returns true if the press gives a C64 key (dc00/dc01/mods).
bool EventKeyboard::altLayer(uint8_t key, EventActions &a, uint8_t &dc00, uint8_t &dc01,
                             uint8_t &mods) {
  static const uint8_t fKeys[8] = {KEY_W, KEY_E, KEY_R, KEY_S, KEY_D, KEY_F, KEY_Z, KEY_X};
  C64Key c64{0xff, 0xff, 0, false, false};
  for (int i = 0; i < 8; i++) {
    if (key == fKeys[i]) {
      c64 = mapSpecialKey((SpecialKey)((int)SpecialKey::F1 + i)); // printed 1..8
    }
  }
  switch (key) {
  case KEY_Q:
    c64 = mapSpecialKey(SpecialKey::RunStop); // physical shift makes it Shift+RUN/STOP
    break;
  case KEY_BACKSPACE:
    a.restore = true;
    return false;
  case KEY_C:
    armed ^= MOD_CBM;
    return false;
  case KEY_K:
    armed ^= MOD_CTRL;
    return false;
  case KEY_B:
    a.toggleBacklight = true;
    return false;
  default:
    break;
  }
  if (!c64.valid) {
    return false;
  }
  dc00 = c64.dc00;
  dc01 = c64.dc01;
  mods = c64.shiftctrl & (MOD_SHIFT | MOD_CTRL | MOD_CBM);
  return true;
}

void EventKeyboard::pressKey(uint8_t key, uint32_t nowMs, EventActions &a) {
  down[key] = true;
  ignored[key] = false;
  if (key == KEY_SYM || key == KEY_ALT || key == KEY_LSHIFT || key == KEY_RSHIFT) {
    return; // layer and modifier keys never reach the C64 themselves
  }
  const bool sym = down[KEY_SYM] && !ignored[KEY_SYM];
  const bool alt = down[KEY_ALT] && !ignored[KEY_ALT];
  const bool shift = (down[KEY_LSHIFT] && !ignored[KEY_LSHIFT]) ||
                     (down[KEY_RSHIFT] && !ignored[KEY_RSHIFT]);

  uint8_t dc00, dc01, mods;
  if (alt) {
    if (!altLayer(key, a, dc00, dc01, mods)) {
      return;
    }
    newSlot(key, dc00, dc01, mods, nowMs);
    return;
  }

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
  if (!sym && isFireKey(a.menuChar, fireKey)) {
    Slot &s = slots[key];
    s = Slot{};
    s.used = true;
    s.fire = true;
    a.fire = 1;
    return;
  }
  if (!c64.valid) {
    return;
  }
  newSlot(key, c64.dc00, c64.dc01, c64.shiftctrl & (MOD_SHIFT | MOD_CTRL | MOD_CBM), nowMs);
}

void EventKeyboard::newSlot(uint8_t key, uint8_t dc00, uint8_t dc01, uint8_t mods,
                            uint32_t nowMs) {
  // typing rollover: older keys pressed only a moment ago are hidden from now on,
  // keys held longer are deliberate holding and stay (several keys at once)
  for (Slot &o : slots) {
    if (o.used && !o.fire && !o.hidden && (uint32_t)(nowMs - o.pressMs) < ROLLOVER_MS) {
      o.hidden = true;
    }
  }
  Slot &s = slots[key];
  s = Slot{};
  s.used = true;
  s.dc00 = dc00;
  s.dc01 = dc01;
  s.mods = mods | armed; // sticky C= / CTRL go with this key and are released with it
  armed = 0;
  s.pressMs = nowMs;
  s.seq = nextSeq++;
}

void EventKeyboard::releaseKey(uint8_t key, uint32_t nowMs, EventActions &a) {
  const bool wasDown = down[key];
  down[key] = false;
  if (ignored[key] || !wasDown) {
    ignored[key] = false;
    return;
  }
  Slot &s = slots[key];
  if (s.fire) {
    s = Slot{};
    a.fire = 0;
    return;
  }
  if (s.used && !s.released) {
    s.released = true;
    s.releaseMs = nowMs;
  }
}

EventActions EventKeyboard::onEvent(uint8_t ev, uint32_t nowMs) {
  EventActions a;
  if (ev == 0x7f) {
    // overflow: events were lost. Start over; after 0x07 the keyboard reports
    // every key still held as a fresh press.
    for (const Slot &s : slots) {
      if (s.fire) {
        a.fire = 0;
      }
    }
    releaseAll();
    for (uint8_t k = 0; k < KEY_COUNT; k++) {
      down[k] = false;
      ignored[k] = false;
    }
    a.resync = true;
    return a;
  }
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
  armed = 0;
  for (uint8_t k = 0; k < KEY_COUNT; k++) {
    slots[k] = Slot{};
    if (down[k]) {
      ignored[k] = true;
    }
  }
}
