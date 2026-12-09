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
#include "KeyMatrix.h"
#include "../tdeck/logic/KbLight.h"
#include <TBootKbLight.h>
#include <Wire.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "TDeckKB";

void TDeckKB::init() {
  lastActivity.store(millis());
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
  if (present) {
    events = detectEventMode();
    PlatformManager::getInstance().log(
        LOG_INFO, TAG, "%s", events ? "T-Keyboard firmware: event mode" : "original keyboard firmware");
  }
  // I2C must not run in the esp_timer task that calls scanKeyboard()
  xTaskCreatePinnedToCore(pollTask, "tdeckkb", 3072, this, 1, nullptr, 0);
}

// writes always end with STOP: the T-Keyboard firmware needs it before a read
void TDeckKB::writeCmd(uint8_t cmd, int arg) {
  Wire.beginTransmission(Config::KB_ADDR);
  Wire.write(cmd);
  if (arg >= 0) {
    Wire.write((uint8_t)arg);
  }
  Wire.endTransmission(true);
}

// T-Keyboard firmware answers 0x08 with C3 <version>; the stock firmware
// ignores the write and answers a read with 0 (no key)
bool TDeckKB::detectEventMode() {
  writeCmd(0x08);
  if (Wire.requestFrom((uint8_t)Config::KB_ADDR, (uint8_t)2) != 2) {
    return false;
  }
  uint8_t magic = Wire.read();
  uint8_t version = Wire.read();
  if (magic != 0xC3 || version < 1) {
    return false;
  }
  writeCmd(0x07); // event mode
  return true;
}

void TDeckKB::toggleBacklight() {
  if (kbAltBToggles(autoLight.load())) {
    backlightOn = !backlightOn; // written by applyLight()
  }
}

// event mode (T-Keyboard) only: brings the light to its target, writes only changes
void TDeckKB::applyLight() {
  bool off = powerOffRequest.load();
  uint8_t duty = kbLightTarget(autoLight.load(), autoDuty.load(), backlightOn,
                               sleepRequest.load(), off);
  if (duty != lightWritten) {
    tbootKbLightWrite(Wire, duty);
    lightWritten = duty;
  }
  if (off) {
    powerOffDone.store(true);
  }
}

bool TDeckKB::lightOffForPowerOff(uint32_t timeoutMs) {
  if (!events) {
    return false;
  }
  powerOffRequest.store(true);
  uint32_t start = millis();
  while (!powerOffDone.load()) {
    if (millis() - start >= timeoutMs) {
      return false;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  return true;
}

void TDeckKB::pollEvents() {
  if (Wire.requestFrom((uint8_t)Config::KB_ADDR, (uint8_t)1) != 1) {
    return;
  }
  int ev = Wire.read();
  if (ev <= 0) {
    return;
  }
  lastActivity.store(millis());
  portENTER_CRITICAL(&mux);
  evkb.setFireKey(fireKey.load());
  EventActions a = evkb.onEvent((uint8_t)ev, (uint32_t)(esp_timer_get_time() / 1000));
  portEXIT_CRITICAL(&mux);
  if (a.menuChar) {
    menuChar.store(a.menuChar);
  }
  if (a.restore) {
    press(mapSpecialKey(SpecialKey::Restore), 0);
  }
  if (a.toggleBacklight) {
    toggleBacklight();
  }
  if (a.resync) {
    writeCmd(0x07);
  }
  if (a.fire >= 0) {
    fireHeld.store(a.fire == 1);
    if (fireHoldHandler) {
      fireHoldHandler(a.fire == 1);
    }
  }
}

void TDeckKB::pollTask(void *param) {
  TDeckKB *self = static_cast<TDeckKB *>(param);
  if (self->events) {
    while (true) {
      self->applyLight();
      self->pollEvents();
      vTaskDelay(pdMS_TO_TICKS(5));
    }
  }
  while (true) {
    if (Wire.requestFrom((uint8_t)Config::KB_ADDR, (uint8_t)1) == 1) {
      int ch = Wire.read();
      if (ch > 0) {
        self->lastActivity.store(millis());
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
  evkb.releaseAll();
  portEXIT_CRITICAL(&mux);
  matrixLo.store(0);
  matrixHi.store(0);
  if (fireHeld.exchange(false) && fireHoldHandler) {
    fireHoldHandler(false);
  }
}

bool TDeckKB::getKeyMatrix(uint8_t rows[8]) {
  if (!events) {
    return false;
  }
  uint32_t lo = matrixLo.load();
  uint32_t hi = matrixHi.load();
  for (int i = 0; i < 4; i++) {
    rows[i] = (uint8_t)(lo >> (8 * i));
    rows[i + 4] = (uint8_t)(hi >> (8 * i));
  }
  return true;
}

void TDeckKB::scanKeyboard() {
  if (events) {
    // typed keys come from EventKeyboard, keys from the menu from the latch
    uint8_t rows[8];
    portENTER_CRITICAL(&mux);
    latch.tick();
    publish();
    evkb.matrix((uint32_t)(esp_timer_get_time() / 1000), rows);
    matrixAddKey(rows, latch.dc00(), latch.dc01());
    matrixAddModifiers(rows, latch.shiftctrl());
    portEXIT_CRITICAL(&mux);
    uint32_t lo = 0, hi = 0;
    for (int i = 0; i < 4; i++) {
      lo |= (uint32_t)rows[i] << (8 * i);
      hi |= (uint32_t)rows[i + 4] << (8 * i);
    }
    matrixLo.store(lo);
    matrixHi.store(hi);
    return;
  }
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
