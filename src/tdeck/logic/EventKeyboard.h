// t-64: T-Keyboard firmware events -> C64 keyboard matrix (GPL-3.0)
//
// The T-Keyboard firmware (https://github.com/steitec/t-keyboard) reports
// press and release of every key (event mode). Each press is turned into one
// C64 key at the moment of the press (sym / alt layer, see the design doc
// docs/superpowers/specs/2026-12-07-tkeyboard-event-mode-design.md) and held
// until that T-Deck key is released. Pure logic, no I2C: host-tested.
#ifndef TDECK_EVENTKEYBOARD_H
#define TDECK_EVENTKEYBOARD_H
#include <cstdint>

struct EventActions {
  uint8_t menuChar = 0;   // character for takeMenuChar(), 0 = none
  bool restore = false;   // trigger RESTORE (NMI)
  bool toggleBacklight = false;
  bool resync = false;    // overflow: send 0x07 again
  int8_t fire = -1;       // -1 unchanged, 0 released, 1 pressed
};

class EventKeyboard {
public:
  static constexpr uint32_t ROLLOVER_MS = 150;  // older key pressed less than this before: typing
  static constexpr uint32_t MIN_HOLD_MS = 48;   // short taps (6 scans of 8 ms, as KeyLatch)
  static constexpr uint32_t SHIFT_LEAD_MS = 40; // modifier alone first (5 scans, as KeyLatch)
  static constexpr uint8_t KEY_COUNT = 35;

  // ev: event byte from the keyboard (key number + 1, bit 7 = released, 0x7F overflow)
  EventActions onEvent(uint8_t ev, uint32_t nowMs);
  // rows cleared, then filled (KeyMatrix.h layout)
  void matrix(uint32_t nowMs, uint8_t rows[8]) const;
  // menu open/close: release everything; keys still held stay silent until pressed again
  void releaseAll();
  void setFireKey(uint8_t key) { fireKey = key; } // 0 off, ' ' space, 'a' A

private:
  struct Slot {
    bool used = false;     // carries a C64 key
    bool released = false; // T-Deck key released (C64 key may still be in its minimum hold)
    bool hidden = false;   // hidden by typing rollover
    bool fire = false;     // pressed as joystick fire
    uint8_t dc00 = 0xff, dc01 = 0xff;
    uint8_t mods = 0;      // MOD_SHIFT / MOD_CTRL / MOD_CBM that belong to this key
    uint32_t pressMs = 0;
    uint32_t releaseMs = 0;
    uint32_t seq = 0;      // press order
  };

  bool visible(const Slot &s, uint32_t nowMs) const;
  bool altLayer(uint8_t key, EventActions &a, uint8_t &dc00, uint8_t &dc01, uint8_t &mods);
  void pressKey(uint8_t key, uint32_t nowMs, EventActions &a);
  void newSlot(uint8_t key, uint8_t dc00, uint8_t dc01, uint8_t mods, uint32_t nowMs);
  void releaseKey(uint8_t key, uint32_t nowMs, EventActions &a);

  Slot slots[KEY_COUNT];
  bool down[KEY_COUNT] = {};    // physically held (as reported)
  bool ignored[KEY_COUNT] = {}; // held across releaseAll(): silent until pressed again
  uint32_t nextSeq = 1;
  uint8_t armed = 0; // sticky MOD_CTRL / MOD_CBM for the next C64 key
  uint8_t fireKey = 0;
};

#endif // TDECK_EVENTKEYBOARD_H
