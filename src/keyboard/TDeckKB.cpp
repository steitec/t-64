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
#include "TDeckKB.h"
#ifdef USE_TDECK_KEYBOARD
#include "../ExtCmdQueue.h"
#include "../tdeck/logic/MenuModel.h"
#include "../platform/PlatformManager.h"
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "TDeckKB";

void TDeckKB::init() {
  Wire.begin(Config::I2C_SDA, Config::I2C_SCL);
  // the keyboard controller needs a moment after power-on
  for (int i = 0; i < 10 && !present; i++) {
    Wire.beginTransmission(Config::KB_ADDR);
    present = (Wire.endTransmission() == 0);
    if (!present) {
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
  PlatformManager::getInstance().log(LOG_INFO, TAG, "keyboard %s",
                                     present ? "found" : "NOT found");
  // I2C must not run in the esp_timer task that calls scanKeyboard()
  xTaskCreatePinnedToCore(pollTask, "tdeckkb", 3072, this, 1, nullptr, 0);
}

void TDeckKB::pollTask(void *param) {
  TDeckKB *self = static_cast<TDeckKB *>(param);
  while (true) {
    if (Wire.requestFrom((uint8_t)Config::KB_ADDR, (uint8_t)1) == 1) {
      int ch = Wire.read();
      if (ch > 0) {
        self->pending.store(0x100 | (uint8_t)ch);
        self->menuChar.store((uint8_t)ch);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void TDeckKB::publish() {
  dc00.store(latch.dc00());
  dc01.store(latch.dc01());
  shiftctrl.store(latch.shiftctrl());
}

void TDeckKB::press(const C64Key &key, uint8_t scans) {
  if (!key.valid) {
    return;
  }
  if (key.restore) {
    ExtCmdQueue::ExternalCmd cmd{};
    cmd.cmd = ExtCmd::RESTORE;
    cmd.param[0] = 0;
    ExtCmdQueue::getInstance().push(cmd);
    return;
  }
  portENTER_CRITICAL(&mux);
  latch.press(key, scans);
  publish();
  portEXIT_CRITICAL(&mux);
}

void TDeckKB::injectSpecialKey(SpecialKey k) {
  press(mapSpecialKey(k), INJECTED_HOLD_SCANS);
}

void TDeckKB::releaseAll() {
  pending.store(0);
  menuChar.store(0);
  portENTER_CRITICAL(&mux);
  latch.releaseAll();
  publish();
  portEXIT_CRITICAL(&mux);
}

void TDeckKB::scanKeyboard() {
  uint16_t p = pending.exchange(0);
  if (p != 0) {
    uint8_t ch = (uint8_t)(p & 0xff);
    if (isFireKey(ch, fireKey.load()) && fireHandler) {
      fireHandler();
    } else {
      press(mapTDeckChar(ch), KEY_HOLD_SCANS);
      return;
    }
  }
  portENTER_CRITICAL(&mux);
  latch.tick();
  publish();
  portEXIT_CRITICAL(&mux);
}

#endif
