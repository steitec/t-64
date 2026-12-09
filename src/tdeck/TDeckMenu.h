// t-64: game picker, autostart and in-game menu for the T-Deck (GPL-3.0)
#ifndef TDECK_TDECKMENU_H
#define TDECK_TDECKMENU_H
#ifdef BOARD_T_DECK
#include "../cart/SaveTimer.h"
#include "Settings.h"
#include "TextRenderer.h"
#include "logic/ClickDetector.h"
#include "logic/D64List.h"
#include "logic/MenuModel.h"
#include "logic/T64File.h"
#include <cstdint>
#include <string>
#include <vector>

class C64Sys;
class BoardDriver;
class TrackballJoystick;
class TDeckKB;

class TDeckMenu {
public:
  void init(C64Sys *cpu, BoardDriver *board);
  // called from C64Emu::loop() (core 0) before every refresh
  void loop();

private:
  enum class Autostart { Idle, WaitReady, WaitLoaded };
  // list of games; returns the index or -1 (cancelled / no games)
  int pickGame();
  // attach a disk or insert a cartridge, apply its joystick port; on failure
  // false and the reason in attachError
  bool attachGame(const D64Entry &e, bool defaultPort2, bool fromStartup);
  // list + attach; on failure a hint and back to the list; true = attached
  bool chooseAndAttach(bool defaultPort2, bool fromStartup);
  // write changed cartridge flash to the .sav now
  void saveCart();
  void saveCartIfPending();
  void runInGameMenu();
  // special key list; returns the chosen key index or -1
  int pickSpecialKey();
  void drawMenu(const std::vector<MenuItem> &items, int sel);
  std::string itemText(MenuItem m);
  void changeFireKey(int dir);
  void halt();
  void resume();
  // power save: after settings.sleepMin without input display, keyboard
  // light off and CPU slow until a trackball click; true = it slept
  // (the caller redraws). inMenu: the emulation is already halted.
  bool sleepIfIdle(bool inMenu);
  void pollAutostart();
  // copies tapePrg into the C64 memory like LOAD does; the CPU is halted
  void injectTapePrg();
  void readGames();
  void nav(int &dy, int &dx); // trackball pulses since last call
  bool clicked();
  bool cancelKey(uint8_t ch) const;

  C64Sys *cpu = nullptr;
  BoardDriver *board = nullptr;
  TrackballJoystick *tb = nullptr;
  TDeckKB *kb = nullptr;
  TextRenderer screen;
  Settings settings;
  std::vector<D64Entry> games;
  D64Entry currentEntry; // file empty: nothing chosen yet
  std::string attachError;
  T64Prg tapePrg; // program of the chosen .t64 until the autostart copies it
  uint16_t cartHwType = 0;
  uint32_t cartCrc = 0;
  SaveTimer saveTimer;
  bool startupDone = false;
  // under T-Boot with the T-Keyboard firmware: sleep time and keyboard light
  // come from T-Boot's settings, no own menu item
  bool tbootSleep = false;
  uint8_t tbootSleepMin = 0; // read once in init(): T-Boot's settings cannot change meanwhile
  uint8_t sleepMinutes() const;
  Autostart autostart = Autostart::Idle;
  int readyRow = -1;
  uint32_t autostartSince = 0;
  ClickDetector click;
  int pickSel = 0;
  uint32_t wokeAtMs = 0; // counts as activity, so it does not sleep again at once
};
#endif
#endif // TDECK_TDECKMENU_H
