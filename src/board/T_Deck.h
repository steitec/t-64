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
#ifndef T_DECK_H
#define T_DECK_H

#include "../Config.h"
#ifdef BOARD_T_DECK
#include "BoardDriver.h"
#include <driver/gpio.h>
#include <esp32-hal-cpu.h>

class T_Deck : public BoardDriver {
public:
  void init() override {
    setCpuFrequencyMhz(240);
    // power for keyboard and other peripherals
    gpio_reset_pin((gpio_num_t)Config::PWR_ON);
    gpio_set_direction((gpio_num_t)Config::PWR_ON, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)Config::PWR_ON, 1);
    // keep the other devices on the shared SPI bus deselected
    const gpio_num_t csPins[] = {(gpio_num_t)Config::LORA_CS,
                                 (gpio_num_t)Config::SD_CS_PIN,
                                 (gpio_num_t)Config::LCD_CS};
    for (gpio_num_t pin : csPins) {
      gpio_reset_pin(pin);
      gpio_set_direction(pin, GPIO_MODE_OUTPUT);
      gpio_set_level(pin, 1);
    }
  }
  uint16_t getBatteryVoltage() override { return 0; }
  void powerOff() override {}
};

#endif
#endif // T_DECK_H
