// t-64: in-game menu model and settings helpers (GPL-3.0)
#ifndef TDECK_MENUMODEL_H
#define TDECK_MENUMODEL_H
#include "KeyMap.h"
#include <cstdint>
#include <string>
#include <vector>

enum class MenuItem : uint8_t {
  Continue, SpecialKeys, ChangeDisk, JoyPort, Volume, TrackballHold,
  FireKey, SleepAfter, Reset, PowerOff, BackToTBoot
};

// tbootSleep: the sleep time comes from T-Boot (T-Keyboard firmware), no own item
std::vector<MenuItem> menuItems(bool underTBoot, bool tbootSleep);

constexpr int SPECIAL_KEY_COUNT = 18;
const char *specialKeyLabel(SpecialKey k);

// NVS key (max. 15 chars) for the joystick port of one game
std::string gamePortKey(const std::string &file);

int adjustSetting(int value, int dir, int step, int min, int max);
uint8_t togglePort(uint8_t port); // 1 <-> 2

// keyboard key that is joystick fire: 0 = off, ' ' = space, 'a' = A
uint8_t nextFireKey(uint8_t key, int dir); // off -> Space -> A -> off
bool isFireKey(uint8_t ch, uint8_t key);   // A matches a and A
const char *fireKeyLabel(uint8_t key);

// minutes without input until the T-Deck sleeps: 0 = off, 1, 5, 10
uint8_t nextSleepMinutes(uint8_t m, int dir); // off -> 1 -> 5 -> 10 -> off
const char *sleepLabel(uint8_t m);

#endif // TDECK_MENUMODEL_H
