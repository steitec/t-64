// t-64: persistent settings in NVS (GPL-3.0)
#include "../Config.h"
#ifdef BOARD_T_DECK
#include "Settings.h"
#include <TBootApi.h>
#include "TBootMode.h"
#include "logic/MenuModel.h"
#include <Preferences.h>

namespace {
const char *ns() { return tdeckUnderTBoot() ? tbootNvsNamespace() : "t64"; }
} // namespace

Settings loadSettings() {
  Settings s;
  Preferences p;
  if (p.begin(ns(), true)) {
    s.volume = p.getUChar("vol", s.volume);
    s.holdMs = p.getUShort("hold", s.holdMs);
    s.spaceFire = p.getBool("spcfire", s.spaceFire);
    p.end();
  }
  return s;
}

void saveSettings(const Settings &s) {
  Preferences p;
  if (p.begin(ns(), false)) {
    p.putUChar("vol", s.volume);
    p.putUShort("hold", s.holdMs);
    p.putBool("spcfire", s.spaceFire);
    p.end();
  }
}

uint8_t loadGamePort(const std::string &file) {
  Preferences p;
  uint8_t port = 0;
  if (p.begin(ns(), true)) {
    port = p.getUChar(gamePortKey(file).c_str(), 0);
    p.end();
  }
  return port;
}

void saveGamePort(const std::string &file, uint8_t port) {
  Preferences p;
  if (p.begin(ns(), false)) {
    p.putUChar(gamePortKey(file).c_str(), port);
    p.end();
  }
}
#endif
