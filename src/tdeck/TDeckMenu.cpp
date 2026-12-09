// t-64: game picker, autostart and in-game menu for the T-Deck (GPL-3.0)
#include "../Config.h"
#ifdef BOARD_T_DECK
#include "TDeckMenu.h"
#include "../C64Sys.h"
#include "../ExtCmdQueue.h"
#include "../board/BoardDriver.h"
#include "../joystick/TrackballJoystick.h"
#include "../keyboard/TDeckKB.h"
#include "../platform/PlatformManager.h"
#include "../roms/charset.h"
#include "../cart/SavFile.h"
#include "CartStore.h"
#include "TBootMode.h"
#include "logic/GameAttach.h"
#include "logic/IdleTimer.h"
#include "logic/TextLogic.h"
#include <Arduino.h>
#include <TBootApi.h>
#include <cstring>

namespace {
const char *TAG = "TDeckMenu";
constexpr uint8_t COL_BG = 6, COL_FG = 14, COL_HI = 1, COL_FRAME = 14;
constexpr int LIST_TOP = 2, LIST_ROWS = 21;
constexpr uint32_t AUTOSTART_TIMEOUT_MS = 180000;
constexpr uint16_t SCREEN_RAM = 0x0400, KEYBUF = 0x0277, KEYBUF_LEN = 0x00c6;
// HOLD_MIN 20 ms = one C64 frame: the poll task publishes the direction for
// at least hold + up to 5 ms, so a game that reads the joystick once per frame
// still sees every pulse (fine cursor steps, e.g. in Zak McKracken)
constexpr int VOL_STEP = 16, HOLD_STEP = 10, HOLD_MIN = 20, HOLD_MAX = 250;

void flushScreen(TextRenderer &s) {
  PlatformManager::getInstance().lock();
  s.flush(COL_FRAME);
  PlatformManager::getInstance().unlock();
}

void header(TextRenderer &s, const char *right) {
  // inverted bar: light background, dark text
  s.text(0, 0, " T-64                                   ", COL_FG, COL_BG,
         true);
  if (right && *right) {
    s.text(39 - (int)strlen(right), 0, right, COL_FG, COL_BG, true);
  }
}
} // namespace

void TDeckMenu::init(C64Sys *c, BoardDriver *b) {
  cpu = c;
  board = b;
  tb = static_cast<TrackballJoystick *>(cpu->getJoystick());
  kb = static_cast<TDeckKB *>(cpu->keyboard);
  if (!screen.begin(cpu->vic.display, charset_rom)) {
    PlatformManager::getInstance().log(LOG_ERROR, TAG, "no memory for menu");
  }
  settings = loadSettings();
  cpu->sid.setEmuVolume(settings.volume);
  tb->setHoldMs(settings.holdMs);
  TrackballJoystick *joy = tb;
  kb->setFireHandler([joy]() { joy->keyFire(); });
  kb->setFireHoldHandler([joy](bool down) { joy->keyFireHold(down); });
  kb->setFireKey(settings.fireKey);
  tbootSleep = tdeckUnderTBoot() && kb->tkeyboard();
  kb->setAutoLight(tbootSleep, tbootSleep ? tbootKbLightDuty(tbootKbLightLevel()) : 0);
  tbootSleepMin = tbootSleep ? tbootSleepMinutes() : 0;
  wokeAtMs = millis();
}

void TDeckMenu::loop() {
  if (!startupDone) {
    startupDone = true;
    halt();
    chooseAndAttach(true, true);
    resume();
  }
  if (tb->takeMenuRequest()) {
    runInGameMenu();
  }
  sleepIfIdle(false);
  pollAutostart();
  Cartridge *cart = cpu->getCartridge();
  if (cart && saveTimer.due(cart->flashWriteCount(), millis())) {
    saveCart();
  }
}

void TDeckMenu::halt() {
  cpu->cpuhalted = true;
  vTaskDelay(pdMS_TO_TICKS(30)); // let the CPU task reach its halt check
  click.reset(tb->buttonDown());
  int dy, dx;
  nav(dy, dx);      // drop pulses from before
  kb->releaseAll(); // and old key presses
}

void TDeckMenu::resume() {
  // keys pressed in the menu must not reach the C64
  kb->releaseAll();
  tb->takeMenuRequest();
  cpu->cpuhalted = false;
}

uint8_t TDeckMenu::sleepMinutes() const {
  return tbootSleep ? tbootSleepMin : settings.sleepMin;
}

bool TDeckMenu::sleepIfIdle(bool inMenu) {
  uint32_t kbAt = kb->lastActivityMs(), tbAt = tb->lastActivityMs();
  uint32_t now = millis(); // after the timestamps: none is newer than now
  bool busy = tb->buttonDown() || kb->anyHeld() || autostart != Autostart::Idle;
  if (!shouldSleep(now, latestActivity(now, kbAt, tbAt, wokeAtMs), sleepMinutes(), busy)) {
    return false;
  }
  PlatformManager::getInstance().log(LOG_INFO, TAG, "sleep");
  if (!inMenu) {
    halt();
  }
  cpu->vic.display->setSleep(true);
  kb->setSleeping(true);
  setCpuFrequencyMhz(80);
  while (!tb->buttonDown()) {
    vTaskDelay(pdMS_TO_TICKS(50));
    PlatformManager::getInstance().feedWDT();
  }
  setCpuFrequencyMhz(240);
  cpu->vic.display->setSleep(false);
  kb->setSleeping(false);
  while (tb->buttonDown()) { // the waking click does nothing else
    vTaskDelay(pdMS_TO_TICKS(10));
    PlatformManager::getInstance().feedWDT();
  }
  // release bounce and the trackball task's 20 ms debounce: no late fire/click
  vTaskDelay(pdMS_TO_TICKS(30));
  wokeAtMs = millis();
  click.reset(tb->buttonDown());
  int dy, dx;
  nav(dy, dx);
  kb->takeMenuChar();
  tb->takeMenuRequest();
  kb->releaseAll();
  if (!inMenu) {
    resume();
  }
  PlatformManager::getInstance().log(LOG_INFO, TAG, "wake");
  return true;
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

void TDeckMenu::nav(int &dy, int &dx) {
  int up, down, left, right;
  tb->takePulses(up, down, left, right);
  dy = down - up;
  dx = right - left;
}

bool TDeckMenu::clicked() { return click.update(tb->buttonDown()); }

bool TDeckMenu::cancelKey(uint8_t ch) const {
  return ch == 'q' || ch == 'Q' || ch == 0x08;
}

int TDeckMenu::pickGame() {
  readGames();
  if (pickSel >= (int)games.size()) {
    pickSel = 0;
  }
  int sel = pickSel, top = std::max(0, pickSel - LIST_ROWS / 2);
  bool redraw = true;
  while (true) {
    if (redraw) {
      redraw = false;
      screen.clear(COL_BG);
      char head[24] = "";
      if (!games.empty()) {
        snprintf(head, sizeof(head), "%d games", (int)games.size());
      }
      header(screen, head);
      if (games.empty()) {
        screen.text(1, 3, "No games found.", COL_FG, COL_BG);
        screen.text(1, 5, "Put .d64/.crt/.t64 files into the", COL_FG, COL_BG);
        screen.text(1, 6, "folder /c64/ on the SD card.", COL_FG, COL_BG);
        screen.text(1, 8, "(scripts/t64_upload.py over USB)", COL_FG,
                    COL_BG);
      }
      for (int i = 0; i < LIST_ROWS && top + i < (int)games.size(); i++) {
        bool hi = (top + i == sel);
        char line[41];
        snprintf(line, sizeof(line), " %-38s ",
                 games[top + i].display.c_str());
        screen.text(0, LIST_TOP + i, line, hi ? COL_HI : COL_FG, COL_BG, hi);
      }
      screen.text(0, 24,
                  games.empty() ? " Click/Enter: continue"
                                : " Click/Enter: start   q: back",
                  COL_FG, COL_BG);
      flushScreen(screen);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
    PlatformManager::getInstance().feedWDT();
    if (sleepIfIdle(true)) {
      redraw = true;
    }
    uint8_t ch = kb->takeMenuChar();
    if (cancelKey(ch)) {
      return -1;
    }
    if (clicked() || ch == 0x0d) {
      if (games.empty()) {
        return -1;
      }
      pickSel = sel;
      return sel;
    }
    int dy, dx;
    nav(dy, dx);
    int step = dy + dx * LIST_ROWS;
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
}

void TDeckMenu::saveCart() {
  Cartridge *cart = cpu->getCartridge();
  if (!cart) {
    return;
  }
  // copy the banks while the CPU cannot write to them
  bool wasHalted = cpu->cpuhalted;
  if (!wasHalted) {
    cpu->cpuhalted = true;
    vTaskDelay(pdMS_TO_TICKS(30)); // let the CPU task reach its halt check
  }
  uint32_t count = cart->flashWriteCount();
  std::vector<uint8_t> sav =
      buildSav(cartHwType, cartCrc, cart->dirtyFlashBanks());
  if (!wasHalted) {
    cpu->cpuhalted = false;
  }
  if (writeSavFile(currentEntry.file, sav)) {
    saveTimer.saved(count);
  } else {
    PlatformManager::getInstance().log(LOG_ERROR, TAG, "cannot write %s.sav",
                                       currentEntry.file.c_str());
    saveTimer.failed(millis());
  }
}

void TDeckMenu::saveCartIfPending() {
  Cartridge *cart = cpu->getCartridge();
  if (cart && saveTimer.pending(cart->flashWriteCount())) {
    saveCart();
  }
}

bool TDeckMenu::attachGame(const D64Entry &e, bool defaultPort2,
                           bool fromStartup) {
  Cartridge *inserted = cpu->getCartridge();
  AttachPlan plan = planAttach(inserted != nullptr, e.cart, fromStartup, e.tape);
  if (plan.saveFirst) {
    saveCartIfPending(); // the same cartridge may be loaded again below
  }
  LoadedCart loaded;
  T64Prg prg;
  attachError.clear();
  if (e.cart && !loadCart(e.file, loaded, attachError)) {
    PlatformManager::getInstance().log(LOG_INFO, TAG, "cartridge %s: %s",
                                       e.file.c_str(), attachError.c_str());
    return false;
  }
  if (e.tape && !loadTape(e.file, prg, attachError)) {
    PlatformManager::getInstance().log(LOG_INFO, TAG, "tape %s: %s",
                                       e.file.c_str(), attachError.c_str());
    return false;
  }
  if (plan.detachCart && inserted) {
    cpu->detachCartridge();
  }
  if (e.cart) {
    cpu->floppy.detach();
    cartHwType = loaded.hwType;
    cartCrc = loaded.crtCrc;
    saveTimer.reset(loaded.cart->flashWriteCount());
    cpu->attachCartridge(std::move(loaded.cart));
  }
  if (plan.reset) {
    cpu->coldReset(); // before attaching a disk: it drops the disk
  }
  bool ok = true;
  if (e.tape) {
    tapePrg = std::move(prg);
  } else if (!e.cart) {
    ok = d64NameLoadable(e.file) && cpu->floppy.attach(gameFileName(e));
    if (!ok) {
      attachError = "File damaged or not a D64?";
    }
  }
  PlatformManager::getInstance().log(LOG_INFO, TAG, "attach %s: %s",
                                     gameFileName(e).c_str(),
                                     ok ? "ok" : "failed");
  if (ok) {
    currentEntry = e;
    uint8_t port = loadGamePort(e.file);
    if (port == 1 || port == 2) {
      cpu->joystickmode = port;
    } else if (defaultPort2) {
      cpu->joystickmode = 2;
    }
    if (!e.tape) {
      tapePrg = T64Prg(); // a pending tape program is not started any more
    }
    if (plan.autostart) {
      autostart = Autostart::WaitReady;
      autostartSince = millis();
    }
  }
  return ok;
}

bool TDeckMenu::chooseAndAttach(bool defaultPort2, bool fromStartup) {
  D64Entry previous = currentEntry;
  while (true) {
    int idx = pickGame();
    if (idx < 0) {
      return false;
    }
    if (attachGame(games[idx], defaultPort2, fromStartup)) {
      return true;
    }
    // Floppy::attach drops the old disk first: put it back (a cartridge
    // stays inserted when loading another one fails)
    if (!previous.file.empty() && !previous.cart && !previous.tape &&
        !cpu->getCartridge()) {
      attachGame(previous, false, false);
    }
    screen.clear(COL_BG);
    header(screen, "");
    screen.text(1, 3,
                games[idx].cart   ? "Cannot load module:"
                : games[idx].tape ? "Cannot load tape:"
                                  : "Cannot load disk:",
                COL_FG, COL_BG);
    screen.text(1, 5, games[idx].display.c_str(), COL_HI, COL_BG);
    screen.text(1, 7, attachError.substr(0, 38).c_str(), COL_FG, COL_BG);
    screen.text(0, 24, " Click/Enter: back to the list", COL_FG, COL_BG);
    flushScreen(screen);
    while (true) {
      vTaskDelay(pdMS_TO_TICKS(20));
      PlatformManager::getInstance().feedWDT();
      sleepIfIdle(true); // the picture stays, no redraw needed
      uint8_t ch = kb->takeMenuChar();
      if (clicked() || ch == 0x0d || cancelKey(ch)) {
        break;
      }
    }
  }
}

std::string TDeckMenu::itemText(MenuItem m) {
  char buf[41];
  switch (m) {
  case MenuItem::Continue: return "Continue";
  case MenuItem::SpecialKeys: return "Special keys (F1, RUN/STOP ...)";
  case MenuItem::ChangeDisk: return "Change disk/module";
  case MenuItem::JoyPort:
    snprintf(buf, sizeof(buf), "Joystick port:   < %d >", cpu->joystickmode);
    return buf;
  case MenuItem::Volume:
    snprintf(buf, sizeof(buf), "Volume:          < %d >", settings.volume);
    return buf;
  case MenuItem::TrackballHold:
    snprintf(buf, sizeof(buf), "Trackball hold:  < %d ms >", settings.holdMs);
    return buf;
  case MenuItem::FireKey:
    snprintf(buf, sizeof(buf), "Fire key:        < %s >",
             fireKeyLabel(settings.fireKey));
    return buf;
  case MenuItem::SleepAfter:
    snprintf(buf, sizeof(buf), "Sleep after:     < %s >",
             sleepLabel(settings.sleepMin));
    return buf;
  case MenuItem::Reset: return "Reset (restart the C64)";
  case MenuItem::PowerOff: return "Power off";
  case MenuItem::BackToTBoot: return "Back to T-Boot";
  }
  return "";
}

void TDeckMenu::changeFireKey(int dir) {
  settings.fireKey = nextFireKey(settings.fireKey, dir);
  kb->setFireKey(settings.fireKey);
}

void TDeckMenu::drawMenu(const std::vector<MenuItem> &items, int sel) {
  screen.clear(COL_BG);
  char right[24] = "";
  uint16_t mv = board->getBatteryVoltage();
  if (mv > 0) {
    snprintf(right, sizeof(right), "Battery %d.%02d V", mv / 1000,
             (mv % 1000) / 10);
  }
  header(screen, right);
  if (!currentEntry.file.empty()) {
    screen.text(1, 2, currentEntry.display.c_str(), COL_FG, COL_BG);
  }
  for (int i = 0; i < (int)items.size(); i++) {
    bool hi = (i == sel);
    char line[41];
    snprintf(line, sizeof(line), " %-38s ", itemText(items[i]).c_str());
    screen.text(0, 4 + i * 2, line, hi ? COL_HI : COL_FG, COL_BG, hi);
  }
  screen.text(0, 24, " Click: select  <>: change  q: resume", COL_FG,
              COL_BG);
  flushScreen(screen);
}

int TDeckMenu::pickSpecialKey() {
  int sel = 0;
  bool redraw = true;
  while (true) {
    if (redraw) {
      redraw = false;
      screen.clear(COL_BG);
      header(screen, "Special key");
      for (int i = 0; i < SPECIAL_KEY_COUNT; i++) {
        bool hi = (i == sel);
        char line[41];
        snprintf(line, sizeof(line), " %-38s ",
                 specialKeyLabel((SpecialKey)i));
        screen.text(0, 2 + i, line, hi ? COL_HI : COL_FG, COL_BG, hi);
      }
      screen.text(0, 24, " Click: press key   q: back", COL_FG,
                  COL_BG);
      flushScreen(screen);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
    PlatformManager::getInstance().feedWDT();
    if (sleepIfIdle(true)) {
      redraw = true;
    }
    uint8_t ch = kb->takeMenuChar();
    if (cancelKey(ch)) {
      return -1;
    }
    if (clicked() || ch == 0x0d) {
      return sel;
    }
    int dy, dx;
    nav(dy, dx);
    if (dy != 0) {
      sel = std::max(0, std::min(SPECIAL_KEY_COUNT - 1, sel + dy));
      redraw = true;
    }
  }
}

void TDeckMenu::runInGameMenu() {
  halt();
  const std::vector<MenuItem> items = menuItems(tdeckUnderTBoot(), tbootSleep);
  int sel = 0, pendingKey = -1;
  bool redraw = true, done = false, settingsChanged = false;
  while (!done) {
    if (redraw) {
      redraw = false;
      drawMenu(items, sel);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
    PlatformManager::getInstance().feedWDT();
    if (sleepIfIdle(true)) {
      redraw = true;
    }
    uint8_t ch = kb->takeMenuChar();
    if (cancelKey(ch) || tb->takeMenuRequest()) {
      break;
    }
    int dy, dx;
    nav(dy, dx);
    if (dy != 0) {
      sel = std::max(0, std::min((int)items.size() - 1, sel + dy));
      redraw = true;
    }
    MenuItem cur = items[sel];
    if (dx != 0) {
      int dir = dx > 0 ? 1 : -1;
      if (cur == MenuItem::JoyPort) {
        cpu->joystickmode = togglePort(cpu->joystickmode);
        if (!currentEntry.file.empty()) {
          saveGamePort(currentEntry.file, cpu->joystickmode);
        }
      } else if (cur == MenuItem::Volume) {
        settings.volume = adjustSetting(settings.volume, dir, VOL_STEP, 0, 255);
        cpu->sid.setEmuVolume(settings.volume);
        settingsChanged = true;
      } else if (cur == MenuItem::TrackballHold) {
        settings.holdMs = adjustSetting(settings.holdMs, dir, HOLD_STEP,
                                        HOLD_MIN, HOLD_MAX);
        tb->setHoldMs(settings.holdMs);
        settingsChanged = true;
      } else if (cur == MenuItem::FireKey) {
        changeFireKey(dir);
        settingsChanged = true;
      } else if (cur == MenuItem::SleepAfter) {
        settings.sleepMin = nextSleepMinutes(settings.sleepMin, dir);
        settingsChanged = true;
      }
      redraw = true;
    }
    if (!(clicked() || ch == 0x0d)) {
      continue;
    }
    redraw = true;
    switch (cur) {
    case MenuItem::Continue:
      done = true;
      break;
    case MenuItem::SpecialKeys:
      pendingKey = pickSpecialKey();
      done = pendingKey >= 0;
      break;
    case MenuItem::ChangeDisk:
      done = chooseAndAttach(false, false);
      break;
    case MenuItem::JoyPort:
      cpu->joystickmode = togglePort(cpu->joystickmode);
      if (!currentEntry.file.empty()) {
        saveGamePort(currentEntry.file, cpu->joystickmode);
      }
      break;
    case MenuItem::FireKey:
      changeFireKey(1);
      settingsChanged = true;
      break;
    case MenuItem::SleepAfter:
      settings.sleepMin = nextSleepMinutes(settings.sleepMin, 1);
      settingsChanged = true;
      break;
    case MenuItem::Reset: {
      ExtCmdQueue::ExternalCmd cmd{};
      cmd.cmd = ExtCmd::RESET;
      ExtCmdQueue::getInstance().push(cmd);
      done = true;
      break;
    }
    case MenuItem::PowerOff:
      if (settingsChanged) {
        saveSettings(settings);
      }
      saveCartIfPending();
      cpu->floppy.detach();
      kb->lightOffForPowerOff(200); // the keyboard keeps its power in deep sleep
      board->powerOff();
      break;
    case MenuItem::BackToTBoot:
      if (settingsChanged) {
        saveSettings(settings);
      }
      saveCartIfPending();
      cpu->floppy.detach();
      tbootReturnToLauncher();
      break;
    default:
      break;
    }
  }
  if (settingsChanged) {
    saveSettings(settings);
  }
  resume();
  if (pendingKey >= 0) {
    kb->injectSpecialKey((SpecialKey)pendingKey);
  }
}

void TDeckMenu::injectTapePrg() {
  uint8_t *ram = cpu->getRam();
  bool wasHalted = cpu->cpuhalted;
  if (!wasHalted) {
    cpu->cpuhalted = true;
    vTaskDelay(pdMS_TO_TICKS(30)); // let the CPU task reach its halt check
  }
  uint16_t start = tapePrg.loadAddr;
  memcpy(ram + start, tapePrg.data.data(), tapePrg.data.size());
  uint16_t end = (uint16_t)(start + tapePrg.data.size());
  // what LOAD leaves behind: end address in $AE/$AF, VARTAB = end
  ram[0xae] = end & 0xff;
  ram[0xaf] = end >> 8;
  ram[0x2d] = end & 0xff;
  ram[0x2e] = end >> 8;
  if (!wasHalted) {
    cpu->cpuhalted = false;
  }
  PlatformManager::getInstance().log(LOG_INFO, TAG, "tape: $%04x-$%04x", start,
                                     end);
  tapePrg = T64Prg(); // free the copy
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
    if (row >= 0 && ram[KEYBUF_LEN] == 0 && currentEntry.tape) {
      injectTapePrg();
      static const uint8_t run[4] = {'R', 'U', 'N', 13};
      memcpy(ram + KEYBUF, run, 4);
      ram[KEYBUF_LEN] = 4;
      autostart = Autostart::Idle;
      PlatformManager::getInstance().log(LOG_INFO, TAG, "autostart tape: RUN");
    } else if (row >= 0 && ram[KEYBUF_LEN] == 0) {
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
