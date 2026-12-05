// t-64: C64 PLA memory map including cartridge modes (GPL-3.0)
#pragma once
#include <cstdint>

// what the CPU sees in a 4 KB block
enum class Area : uint8_t { RAM, BASIC, KERNAL, CHAR, IO, ROML, ROMH, OPEN };

// cpuPort = $01 & 7 (bit 0 LORAM, bit 1 HIRAM, bit 2 CHAREN);
// exromActive/gameActive = cartridge line pulled low
void computeMemMap(uint8_t cpuPort, bool exromActive, bool gameActive,
                   Area out[16]);
