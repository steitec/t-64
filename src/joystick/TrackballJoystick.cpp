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
#include "TrackballJoystick.h"
#ifdef USE_TRACKBALLJOYSTICK
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {
std::atomic<int> pulses[4]; // up, down, left, right (TbDir order)
void IRAM_ATTR isrUp() { pulses[0]++; }
void IRAM_ATTR isrDown() { pulses[1]++; }
void IRAM_ATTR isrLeft() { pulses[2]++; }
void IRAM_ATTR isrRight() { pulses[3]++; }
} // namespace

void TrackballJoystick::init() {
  for (auto &p : navPulses) {
    p.store(0);
  }
  lastActivity.store(millis());
  pinMode(Config::TB_PRESS, INPUT_PULLUP);
  pinMode(Config::TB_UP, INPUT_PULLUP);
  pinMode(Config::TB_DOWN, INPUT_PULLUP);
  pinMode(Config::TB_LEFT, INPUT_PULLUP);
  pinMode(Config::TB_RIGHT, INPUT_PULLUP);
  attachInterrupt(Config::TB_UP, isrUp, FALLING);
  attachInterrupt(Config::TB_DOWN, isrDown, FALLING);
  attachInterrupt(Config::TB_LEFT, isrLeft, FALLING);
  attachInterrupt(Config::TB_RIGHT, isrRight, FALLING);
  xTaskCreatePinnedToCore(pollTask, "trackball", 3072, this, 2, nullptr, 0);
}

bool TrackballJoystick::buttonDown() const {
  return digitalRead(Config::TB_PRESS) == LOW;
}

void TrackballJoystick::takePulses(int &up, int &down, int &left, int &right) {
  up = navPulses[0].exchange(0);
  down = navPulses[1].exchange(0);
  left = navPulses[2].exchange(0);
  right = navPulses[3].exchange(0);
}

void TrackballJoystick::pollTask(void *param) {
  TrackballJoystick *self = static_cast<TrackballJoystick *>(param);
  bool lastDown = false;
  uint32_t debounceUntil = 0;
  while (true) {
    uint32_t now = millis();
    self->logic.setHoldMs(self->holdMs.load());
    for (int i = 0; i < 4; i++) {
      int n = pulses[i].exchange(0);
      if (n > 0) {
        self->logic.pulse((TbDir)i, now);
        self->navPulses[i] += n;
        self->lastActivity.store(now);
      }
    }
    bool down = self->buttonDown();
    if (down != lastDown && (int32_t)(now - debounceUntil) >= 0) {
      lastDown = down;
      debounceUntil = now + 20;
      self->lastActivity.store(now);
      self->logic.button(down, now);
    }
    if (self->keyFirePending.exchange(false)) {
      self->logic.keyFire(now);
    }
    self->logic.keyFireHold(self->keyFireDown.load());
    self->joyValue.store(self->logic.joyBits(now));
    if (self->logic.takeMenuRequest()) {
      self->menuRequest.store(true);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

#endif
