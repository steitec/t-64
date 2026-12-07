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
#include "CalibrateBattery.h"
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <esp32-hal-cpu.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class T_Deck : public BoardDriver, CalibrateBattery {
public:
  void init() override {
    // after a wake from deep sleep the click pin is still an RTC pin
    rtc_gpio_deinit(Config::WAKEUP_PIN);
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
    calibrateBattery();
  }
  // millivolts at the battery (ADC GPIO4 behind a 1:2 divider); 0 = unknown
  uint16_t getBatteryVoltage() override {
    if (!adc_handle) {
      return 0;
    }
    int raw = 0, mv = 0;
    adc_oneshot_read(adc_handle, Config::BAT_ADC, &raw);
    if (!adc_cali_handle ||
        adc_cali_raw_to_voltage(adc_cali_handle, raw, &mv) != ESP_OK) {
      return 0;
    }
    return (uint16_t)(mv * 2);
  }

  // display off, deep sleep; a trackball click wakes the T-Deck again
  // (wake from deep sleep restarts t-64, also under T-Boot)
  void powerOff() override {
    gpio_set_level((gpio_num_t)Config::LCD_BACKLIGHT_PIN, 0);
    while (gpio_get_level(Config::WAKEUP_PIN) == 0) {
      vTaskDelay(pdMS_TO_TICKS(10)); // wait until the click is released
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    // in deep sleep only the RTC pull-up holds the pin high; without it the
    // pin drops and the T-Deck wakes (restarts) at once
    rtc_gpio_pullup_en(Config::WAKEUP_PIN);
    rtc_gpio_pulldown_dis(Config::WAKEUP_PIN);
    esp_sleep_enable_ext0_wakeup(Config::WAKEUP_PIN, 0);
    esp_deep_sleep_start();
  }
};

#endif
#endif // T_DECK_H
