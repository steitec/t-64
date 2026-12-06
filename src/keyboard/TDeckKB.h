/*
 Copyright (C) 2026 t-64 contributors, based on T-HMI-C64 by retroelec

 This program is free software; you can redistribute it and/or modify it
 under the terms of the GNU General Public License as published by the
 Free Software Foundation; either version 3 of the License, or (at your
 option) any later version.

 This program is distributed in the hope that it will be useful, but
 WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 for more details.

 For the complete text of the GNU General Public License see
 http://www.gnu.org/licenses/.
*/
#ifndef TDECKKB_H
#define TDECKKB_H

#include "../Config.h"
#ifdef USE_TDECK_KEYBOARD
#include "../tdeck/logic/KeyLatch.h"
#include "../tdeck/logic/KeyMap.h"
#include <freertos/FreeRTOS.h>
#include "KeyboardDriver.h"
#include <atomic>
#include <cstdint>
#include <functional>

// Built-in T-Deck keyboard (ESP32-C3 with stock firmware on I2C 0x55).
// The stock firmware sends one character per key press and no release event,
// so each key is held for KEY_HOLD_SCANS keyboard scans (8 ms each).
class TDeckKB : public KeyboardDriver {
public:
  static constexpr uint8_t KEY_HOLD_SCANS = 6;
  // keys from the menu: held longer, the C64 may need a moment to resume
  static constexpr uint8_t INJECTED_HOLD_SCANS = 12;

  void init() override;
  void scanKeyboard() override;
  uint8_t getKBCodeDC01() override { return dc01.load(); }
  uint8_t getKBCodeDC00() override { return dc00.load(); }
  uint8_t getShiftctrlcode() override { return shiftctrl.load(); }

  // press a key that the T-Deck keyboard cannot produce (used by the menu)
  void injectSpecialKey(SpecialKey k);
  // drop pending and held keys (menu open/close)
  void releaseAll();
  // last typed character for the menu (0 = none); clears it
  uint8_t takeMenuChar() { return menuChar.exchange(0); }
  // a key as joystick fire: calls onFire instead of pressing the C64 key
  void setFireHandler(std::function<void()> onFire) { fireHandler = onFire; }
  void setFireKey(uint8_t key) { fireKey.store(key); } // see nextFireKey()

private:
  static void pollTask(void *param);
  void press(const C64Key &key, uint8_t scans);
  void publish(); // latch -> dc00/dc01/shiftctrl (with mux held)

  std::atomic<uint8_t> dc00{0xff};
  std::atomic<uint8_t> dc01{0xff};
  std::atomic<uint8_t> shiftctrl{0};
  KeyLatch latch;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  std::atomic<uint16_t> pending{0}; // 0x100 | char, filled by pollTask
  std::atomic<uint8_t> menuChar{0};
  bool present = false;
  std::function<void()> fireHandler;
  std::atomic<uint8_t> fireKey{0};
};

#endif
#endif // TDECKKB_H
