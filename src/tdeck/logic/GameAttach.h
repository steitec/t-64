// t-64: what happens when a game is chosen from the list (GPL-3.0)
#ifndef TDECK_GAMEATTACH_H
#define TDECK_GAMEATTACH_H

struct AttachPlan {
  bool detachCart; // pull the inserted cartridge
  bool reset;      // cold start the C64
  bool autostart;  // once READY shows: type LOAD/RUN (disk) or copy the
                   // program into memory and type RUN (tape)
  bool saveFirst;  // write pending cartridge flash to the .sav before loading
};

// cartInserted: a cartridge is in; selectedCart: the choice is a .crt;
// fromStartup: first choice after power on; selectedTape: the choice is a .t64
inline AttachPlan planAttach(bool cartInserted, bool selectedCart,
                             bool fromStartup, bool selectedTape = false) {
  if (selectedTape) {
    return {true, true, true, cartInserted}; // always a fresh C64
  }
  if (selectedCart) {
    return {true, true, false, cartInserted}; // the cartridge starts itself
  }
  if (cartInserted) {
    return {true, true, true, true};
  }
  // disk change while playing: no reset (multi-disk games)
  return {false, false, fromStartup, false};
}

#endif // TDECK_GAMEATTACH_H
