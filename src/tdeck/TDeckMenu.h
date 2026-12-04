// t-64: game picker, autostart and in-game menu for the T-Deck (GPL-3.0)
#ifndef TDECK_TDECKMENU_H
#define TDECK_TDECKMENU_H
#ifdef BOARD_T_DECK
#include "TextRenderer.h"
#include "logic/D64List.h"
#include <cstdint>
#include <vector>

class C64Sys;
class TrackballJoystick;
class TDeckKB;

class TDeckMenu {
public:
  void init(C64Sys *cpu);
  // called from C64Emu::loop() (core 0) on every refresh
  void loop();

private:
  enum class Autostart { Idle, WaitReady, WaitLoaded };
  // shows the list; true = a disk was attached (autostart wanted)
  bool runGamePicker(bool autostart);
  void runInGameMenu();
  void pollAutostart();
  void readGames();
  // input while the menu is shown: -1 up, +1 down, 0 none
  int navStep();
  bool clicked();

  C64Sys *cpu = nullptr;
  TrackballJoystick *tb = nullptr;
  TDeckKB *kb = nullptr;
  TextRenderer screen;
  std::vector<D64Entry> games;
  bool startupDone = false;
  Autostart autostart = Autostart::Idle;
  int readyRow = -1;
  uint32_t autostartSince = 0;
  bool lastButton = false;
  int navAcc = 0;
};
#endif
#endif // TDECK_TDECKMENU_H
