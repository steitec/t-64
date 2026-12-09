// t-64: in-game menu model and settings helpers (GPL-3.0)
#include "MenuModel.h"
#include <cstdio>

std::vector<MenuItem> menuItems(bool underTBoot, bool tbootSleep) {
  std::vector<MenuItem> m = {MenuItem::Continue,  MenuItem::SpecialKeys,
                             MenuItem::ChangeDisk, MenuItem::JoyPort,
                             MenuItem::Volume,     MenuItem::TrackballHold,
                             MenuItem::FireKey,    MenuItem::SleepAfter, MenuItem::Reset,
                             MenuItem::PowerOff};
  if (underTBoot && tbootSleep) {
    for (size_t i = 0; i < m.size(); i++) {
      if (m[i] == MenuItem::SleepAfter) {
        m.erase(m.begin() + i);
        break;
      }
    }
  }
  if (underTBoot) {
    m.push_back(MenuItem::BackToTBoot);
  }
  return m;
}

const char *specialKeyLabel(SpecialKey k) {
  static const char *labels[SPECIAL_KEY_COUNT] = {
      "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
      "RUN/STOP", "RESTORE", "C= (Commodore)", "CTRL",
      "CRSR up", "CRSR down", "CRSR left", "CRSR right",
      "CLR/HOME", "SHIFT+RUN/STOP (load)"};
  int i = (int)k;
  return (i >= 0 && i < SPECIAL_KEY_COUNT) ? labels[i] : "?";
}

std::string gamePortKey(const std::string &file) {
  uint32_t h = 2166136261u; // FNV-1a
  for (unsigned char c : file) {
    h = (h ^ c) * 16777619u;
  }
  char key[12];
  snprintf(key, sizeof(key), "p%08x", (unsigned)h);
  return key;
}

int adjustSetting(int value, int dir, int step, int min, int max) {
  int v = value + dir * step;
  return v < min ? min : (v > max ? max : v);
}

uint8_t togglePort(uint8_t port) { return port == 2 ? 1 : 2; }

namespace {
constexpr uint8_t FIRE_KEYS[] = {0, ' ', 'a'};
constexpr int FIRE_KEY_COUNT = sizeof(FIRE_KEYS);
} // namespace

uint8_t nextFireKey(uint8_t key, int dir) {
  int i = 0;
  while (i < FIRE_KEY_COUNT && FIRE_KEYS[i] != key) {
    i++;
  }
  if (i == FIRE_KEY_COUNT) {
    i = 0; // unknown value: start at "off"
  }
  i = (i + (dir < 0 ? FIRE_KEY_COUNT - 1 : 1)) % FIRE_KEY_COUNT;
  return FIRE_KEYS[i];
}

bool isFireKey(uint8_t ch, uint8_t key) {
  if (key == 0) {
    return false;
  }
  if (ch >= 'A' && ch <= 'Z') {
    ch = ch - 'A' + 'a';
  }
  return ch == key;
}

const char *fireKeyLabel(uint8_t key) {
  switch (key) {
  case ' ': return "Space";
  case 'a': return "A";
  default: return "off";
  }
}

uint8_t nextSleepMinutes(uint8_t m, int dir) {
  static const uint8_t steps[] = {0, 1, 5, 10};
  const int n = sizeof(steps);
  int i = 0;
  while (i < n && steps[i] != m) {
    i++;
  }
  if (i == n) {
    i = 0; // unknown value: start at off
  }
  return steps[(i + (dir < 0 ? n - 1 : 1)) % n];
}

const char *sleepLabel(uint8_t m) {
  switch (m) {
  case 0: return "off";
  case 1: return "1 min";
  case 5: return "5 min";
  case 10: return "10 min";
  default: return "?";
  }
}
