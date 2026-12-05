// t-64: loads .crt cartridges and their .sav from the SD card (GPL-3.0)
#ifndef TDECK_CARTSTORE_H
#define TDECK_CARTSTORE_H
#ifdef BOARD_T_DECK
#include "../cart/Cartridge.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct LoadedCart {
  std::unique_ptr<Cartridge> cart;
  uint16_t hwType = 0;
  uint32_t crtCrc = 0;
};

// file: name without ".crt" in /c64/; applies a matching .sav (or a .sav.tmp
// left by an interrupted save); false and a message in err on failure
bool loadCart(const std::string &file, LoadedCart &out, std::string &err);

// writes <file>.sav.tmp, then replaces <file>.sav with it
bool writeSavFile(const std::string &file, const std::vector<uint8_t> &data);
#endif
#endif // TDECK_CARTSTORE_H
