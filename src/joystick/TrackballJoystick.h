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
#ifndef TRACKBALLJOYSTICK_H
#define TRACKBALLJOYSTICK_H

#include "../Config.h"
#ifdef USE_TRACKBALLJOYSTICK
#include "../tdeck/logic/TrackballLogic.h"
#include "JoystickDriver.h"
#include <atomic>
#include <cstdint>

// T-Deck trackball as C64 joystick. Interrupts count the pulses, a small task
// (every 5 ms) feeds them into TrackballLogic and publishes the joystick bits.
class TrackballJoystick : public JoystickDriver {
public:
  void init() override;
  uint8_t getValue() override { return joyValue.load(); }
  // true once per long click (>= 1 s): open the menu
  bool takeMenuRequest() { return menuRequest.exchange(false); }
  void setHoldMs(uint32_t ms) { holdMs.store(ms); }
  uint32_t getHoldMs() const { return holdMs.load(); }
  // raw pulses since the last call (for menu navigation); also clears them
  void takePulses(int &up, int &down, int &left, int &right);
  bool buttonDown() const;
  // millis() of the last movement or button change (power save)
  uint32_t lastActivityMs() const { return lastActivity.load(); }
  // short fire from a keyboard key (any task)
  void keyFire() { keyFirePending.store(true); }
  // fire held while a key is held (T-Keyboard firmware, any task)
  void keyFireHold(bool down) { keyFireDown.store(down); }

private:
  static void pollTask(void *param);
  TrackballLogic logic;
  std::atomic<uint8_t> joyValue{0xff};
  std::atomic<bool> menuRequest{false};
  std::atomic<bool> keyFirePending{false};
  std::atomic<bool> keyFireDown{false};
  std::atomic<uint32_t> holdMs{120};
  std::atomic<int> navPulses[4];
  std::atomic<uint32_t> lastActivity{0};
};

#endif
#endif // TRACKBALLJOYSTICK_H
