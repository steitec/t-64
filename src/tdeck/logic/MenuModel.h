// t-64: in-game menu model and settings helpers (GPL-3.0)
#ifndef TDECK_MENUMODEL_H
#define TDECK_MENUMODEL_H
#include "KeyMap.h"
#include <cstdint>
#include <string>
#include <vector>

enum class MenuItem : uint8_t {
  Continue, SpecialKeys, ChangeDisk, JoyPort, Volume, TrackballHold,
  SpaceFire, Reset, PowerOff, BackToTBoot
};

std::vector<MenuItem> menuItems(bool underTBoot);

constexpr int SPECIAL_KEY_COUNT = 18;
const char *specialKeyLabel(SpecialKey k);

// NVS key (max. 15 chars) for the joystick port of one game
std::string gamePortKey(const std::string &file);

int adjustSetting(int value, int dir, int step, int min, int max);
uint8_t togglePort(uint8_t port); // 1 <-> 2

#endif // TDECK_MENUMODEL_H
