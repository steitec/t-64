// t-64: C64 PLA memory map including cartridge modes (GPL-3.0)
#include "MemMap.h"

void computeMemMap(uint8_t cpuPort, bool exromActive, bool gameActive,
                   Area out[16]) {
  for (int b = 0; b < 16; b++) {
    out[b] = Area::RAM;
  }
  if (gameActive && !exromActive) {
    // ultimax: only $0000-$0FFF RAM, cartridge at $8000 and $E000
    for (int b = 1; b < 16; b++) {
      out[b] = Area::OPEN;
    }
    out[0x8] = out[0x9] = Area::ROML;
    out[0xD] = Area::IO;
    out[0xE] = out[0xF] = Area::ROMH;
    return;
  }
  const bool loram = cpuPort & 1;
  const bool hiram = cpuPort & 2;
  const bool charen = cpuPort & 4;
  const bool mode16k = exromActive && gameActive;
  if (mode16k && !hiram) {
    // ports 0, 1, 4: all RAM; port 5: only I/O
    if (loram && charen) {
      out[0xD] = Area::IO;
    }
    return;
  }
  if (!loram && !hiram) {
    return; // ports 0 and 4: all RAM
  }
  // $8000: ROML in 8K/16K mode when LORAM and HIRAM are set
  if (exromActive && loram && hiram) {
    out[0x8] = out[0x9] = Area::ROML;
  }
  // $A000: ROMH (16K, HIRAM) or BASIC (LORAM and HIRAM)
  if (mode16k) {
    out[0xA] = out[0xB] = Area::ROMH;
  } else if (loram && hiram) {
    out[0xA] = out[0xB] = Area::BASIC;
  }
  out[0xD] = charen ? Area::IO : Area::CHAR;
  if (hiram) {
    out[0xE] = out[0xF] = Area::KERNAL;
  }
}
