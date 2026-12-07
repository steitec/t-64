// t-64: persistent settings in NVS (GPL-3.0)
#ifndef TDECK_SETTINGS_H
#define TDECK_SETTINGS_H
#ifdef BOARD_T_DECK
#include <cstdint>
#include <string>

struct Settings {
  uint8_t volume = 64;   // SID emulation volume 0..255
  uint16_t holdMs = 120; // trackball hold time
  uint8_t fireKey = 0;    // key that is joystick fire: 0 off, ' ', 'a'
  uint8_t sleepMin = 5;   // minutes without input until sleep, 0 = off
};

// NVS namespace: T-Boot's per-slot namespace under T-Boot, else "t64"
Settings loadSettings();
void saveSettings(const Settings &s);
// joystick port remembered per game: 0 = unknown
uint8_t loadGamePort(const std::string &file);
void saveGamePort(const std::string &file, uint8_t port);
#endif
#endif // TDECK_SETTINGS_H
