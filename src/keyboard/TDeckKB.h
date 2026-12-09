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
#include "../tdeck/logic/EventKeyboard.h"
#include "../tdeck/logic/KeyLatch.h"
#include "../tdeck/logic/KeyMap.h"
#include <freertos/FreeRTOS.h>
#include "KeyboardDriver.h"
#include <atomic>
#include <cstdint>
#include <functional>

// Built-in T-Deck keyboard (ESP32-C3 on I2C 0x55).
// Stock firmware: one character per key press and no release event, so each
// key is held for KEY_HOLD_SCANS keyboard scans (8 ms each).
// T-Keyboard firmware (https://github.com/steitec/t-keyboard), detected at
// start: event mode, every key is held as long as it is held on the T-Deck and
// the C64 gets the full matrix (getKeyMatrix), see EventKeyboard.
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
  bool getKeyMatrix(uint8_t rows[8]) override; // only with the T-Keyboard firmware
  bool eventMode() const { return events; }
  // millis() of the last key press or release (power save)
  uint32_t lastActivityMs() const { return lastActivity.load(); }
  // a key or the fire key is held right now (T-Keyboard firmware)
  bool anyHeld() const {
    return matrixLo.load() != 0 || matrixHi.load() != 0 || fireHeld.load();
  }

  // press a key that the T-Deck keyboard cannot produce (used by the menu)
  void injectSpecialKey(SpecialKey k);
  // drop pending and held keys (menu open/close)
  void releaseAll();
  // last typed character for the menu (0 = none); clears it
  uint8_t takeMenuChar() { return menuChar.exchange(0); }
  // a key as joystick fire: calls onFire instead of pressing the C64 key
  void setFireHandler(std::function<void()> onFire) { fireHandler = onFire; }
  void setFireKey(uint8_t key) { fireKey.store(key); } // see nextFireKey()
  // T-Keyboard firmware: fire held while the fire key is held
  void setFireHoldHandler(std::function<void(bool)> onHold) { fireHoldHandler = onHold; }
  // power save: keyboard light off while asleep, back on after
  // (T-Keyboard firmware only; applied by pollTask)
  void setSleeping(bool asleep) { sleepRequest.store(asleep); }
  // T-Keyboard firmware detected (event mode in use)
  bool tkeyboard() const { return events; }
  // automatic: the light follows T-Boot's level (duty, 0 = off) and ALT+B does
  // not switch it; otherwise ALT+B switches it as before
  void setAutoLight(bool automatic, uint8_t duty) {
    autoDuty.store(duty);
    autoLight.store(automatic);
  }
  // light off before deep sleep: waits until pollTask wrote it (T-Keyboard
  // firmware only); false without T-Keyboard or after the timeout
  bool lightOffForPowerOff(uint32_t timeoutMs);

private:
  static void pollTask(void *param);
  void press(const C64Key &key, uint8_t scans);
  void publish(); // latch -> dc00/dc01/shiftctrl (with mux held)
  bool detectEventMode();
  void pollEvents();
  void writeCmd(uint8_t cmd, int arg = -1);
  void toggleBacklight();

  std::atomic<uint8_t> dc00{0xff};
  std::atomic<uint8_t> dc01{0xff};
  std::atomic<uint8_t> shiftctrl{0};
  KeyLatch latch;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  std::atomic<uint16_t> pending{0}; // 0x100 | char, filled by pollTask
  std::atomic<uint8_t> menuChar{0};
  std::atomic<uint32_t> lastActivity{0};
  bool present = false;
  std::function<void()> fireHandler;
  std::atomic<uint8_t> fireKey{0};
  // T-Keyboard event mode
  bool events = false;     // set once in init()
  EventKeyboard evkb;      // guarded by mux
  std::atomic<uint32_t> matrixLo{0}, matrixHi{0}; // rows 0-3 / 4-7, see getKeyMatrix()
  std::function<void(bool)> fireHoldHandler;
  std::atomic<bool> fireHeld{false};
  bool backlightOn = false; // ALT+B state when not automatic (pollTask only)
  int lightWritten = -1;    // last duty sent to the keyboard (pollTask only)
  std::atomic<bool> sleepRequest{false};
  std::atomic<bool> autoLight{false};
  std::atomic<uint8_t> autoDuty{0};
  std::atomic<bool> powerOffRequest{false};
  std::atomic<bool> powerOffDone{false};
  void applyLight();
};

#endif
#endif // TDECKKB_H
