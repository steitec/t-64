// t-64: game picker, autostart and in-game menu for the T-Deck (GPL-3.0)
#include "../Config.h"
#ifdef BOARD_T_DECK
#include "TDeckMenu.h"
#include "../C64Sys.h"
#include "../joystick/TrackballJoystick.h"
#include "../keyboard/TDeckKB.h"
#include "../platform/PlatformManager.h"
#include "../roms/charset.h"
#include "logic/TextLogic.h"
#include <Arduino.h>
#include <cstring>

namespace {
const char *TAG = "TDeckMenu";
constexpr uint8_t COL_BG = 6, COL_FG = 14, COL_HI = 1, COL_FRAME = 14;
constexpr int LIST_TOP = 2, LIST_ROWS = 21;
constexpr uint32_t AUTOSTART_TIMEOUT_MS = 180000;
constexpr uint16_t SCREEN_RAM = 0x0400, KEYBUF = 0x0277, KEYBUF_LEN = 0x00c6;
} // namespace

void TDeckMenu::init(C64Sys *c) {
  cpu = c;
  tb = static_cast<TrackballJoystick *>(cpu->getJoystick());
  kb = static_cast<TDeckKB *>(cpu->keyboard);
  if (!screen.begin(cpu->vic.display, charset_rom)) {
    PlatformManager::getInstance().log(LOG_ERROR, TAG, "no memory for menu");
  }
}

void TDeckMenu::loop() {
  if (!startupDone) {
    startupDone = true;
    if (runGamePicker(true)) {
      autostart = Autostart::WaitReady;
      autostartSince = millis();
    }
  }
  if (tb->takeMenuRequest()) {
    runInGameMenu();
  }
  pollAutostart();
}

void TDeckMenu::readGames() {
  std::vector<std::string> names;
  std::string name;
  bool start = true;
  while (cpu->floppy.listnextentry(name, start) && !name.empty()) {
    names.push_back(name);
    start = false;
  }
  games = buildD64List(names);
}

int TDeckMenu::navStep() {
  int up, down, left, right;
  tb->takePulses(up, down, left, right);
  return (down - up) + (right - left) * LIST_ROWS;
}

bool TDeckMenu::clicked() {
  bool b = tb->buttonDown();
  bool released = lastButton && !b;
  lastButton = b;
  return released;
}

bool TDeckMenu::runGamePicker(bool autostartWanted) {
  cpu->cpuhalted = true;
  vTaskDelay(pdMS_TO_TICKS(30));
  readGames();
  int sel = 0, top = 0;
  bool redraw = true, chosen = false;
  lastButton = tb->buttonDown();
  navStep();          // drop pulses from before
  kb->takeMenuChar(); // and old key presses
  while (true) {
    if (redraw) {
      redraw = false;
      screen.clear(COL_BG);
      screen.text(0, 0, " T-64                                   ", COL_BG,
                  COL_FG, true);
      if (games.empty()) {
        screen.text(1, 3, "Keine Spiele gefunden.", COL_FG, COL_BG);
        screen.text(1, 5, "Lege .d64-Dateien in den Ordner", COL_FG, COL_BG);
        screen.text(1, 6, "/c64/ auf der SD-Karte.", COL_FG, COL_BG);
        screen.text(1, 8, "(scripts/t64_upload.py per USB)", COL_FG,
                    COL_BG);
      } else {
        char head[41];
        snprintf(head, sizeof(head), "%d Spiele", (int)games.size());
        screen.text(39 - (int)strlen(head), 0, head, COL_BG, COL_FG, true);
        for (int i = 0; i < LIST_ROWS && top + i < (int)games.size(); i++) {
          bool hi = (top + i == sel);
          char line[41];
          snprintf(line, sizeof(line), " %-38s ",
                   games[top + i].display.c_str());
          screen.text(0, LIST_TOP + i, line, hi ? COL_HI : COL_FG, COL_BG,
                      hi);
        }
      }
      screen.text(0, 24,
                  games.empty() ? " Klick/Enter: BASIC"
                                : " Klick/Enter: Start   q: BASIC",
                  COL_FG, COL_BG);
      PlatformManager::getInstance().lock();
      screen.flush(COL_FRAME);
      PlatformManager::getInstance().unlock();
    }
    vTaskDelay(pdMS_TO_TICKS(20));
    PlatformManager::getInstance().feedWDT();
    uint8_t ch = kb->takeMenuChar();
    if (ch == 'q' || ch == 'Q' || ch == 0x08) {
      break;
    }
    bool go = clicked() || ch == 0x0d;
    if (go) {
      chosen = !games.empty();
      break;
    }
    int step = navStep();
    if (step != 0 && !games.empty()) {
      sel = std::max(0, std::min((int)games.size() - 1, sel + step));
      if (sel < top) {
        top = sel;
      } else if (sel >= top + LIST_ROWS) {
        top = sel - LIST_ROWS + 1;
      }
      redraw = true;
    }
  }
  bool attached = false;
  if (chosen) {
    const D64Entry &g = games[sel];
    attached = d64NameLoadable(g.file) && cpu->floppy.attach(g.file + ".d64");
    PlatformManager::getInstance().log(LOG_INFO, TAG, "attach %s: %s",
                                       g.file.c_str(), attached ? "ok" : "failed");
  }
  // C64 picture again; keys pressed in the menu must not reach the C64
  kb->takeMenuChar();
  tb->takeMenuRequest();
  cpu->cpuhalted = false;
  return attached && autostartWanted;
}

void TDeckMenu::runInGameMenu() {
  // Task 9: full menu. For now a long click changes the disk.
  runGamePicker(false);
}

void TDeckMenu::pollAutostart() {
  if (autostart == Autostart::Idle) {
    return;
  }
  uint8_t *ram = cpu->getRam();
  if (millis() - autostartSince > AUTOSTART_TIMEOUT_MS) {
    autostart = Autostart::Idle;
    return;
  }
  const uint8_t *scr = ram + SCREEN_RAM;
  if (autostart == Autostart::WaitReady) {
    int row = findReadyRow(scr, 0);
    if (row >= 0 && ram[KEYBUF_LEN] == 0) {
      memcpy(ram + KEYBUF, autostartLoadKeys(), AUTOSTART_LOAD_KEYS_LEN);
      ram[KEYBUF_LEN] = AUTOSTART_LOAD_KEYS_LEN;
      readyRow = row;
      autostart = Autostart::WaitLoaded;
    }
  } else if (autostart == Autostart::WaitLoaded) {
    if (findReadyRow(scr, readyRow + 1) >= 0 && ram[KEYBUF_LEN] == 0) {
      static const uint8_t run[4] = {'R', 'U', 'N', 13};
      memcpy(ram + KEYBUF, run, 4);
      ram[KEYBUF_LEN] = 4;
      autostart = Autostart::Idle;
      PlatformManager::getInstance().log(LOG_INFO, TAG, "autostart: RUN");
    }
  }
}
#endif
