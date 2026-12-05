// t-64: .sav file with the changed flash banks of a cartridge (GPL-3.0)
// "T64SAV" | u8 version 1 | u16 hwType | u32 crtCrc | u16 count |
// count x (u8 chip, u8 bank, 0x2000 bytes); little endian
#pragma once
#include "Cartridge.h"
#include <cstddef>
#include <cstdint>
#include <vector>

std::vector<uint8_t> buildSav(uint16_t hwType, uint32_t crtCrc,
                              const std::vector<SavBank> &banks);
// true only for a complete file of this cartridge; out.data points into data
bool parseSav(const uint8_t *data, size_t len, uint16_t hwType, uint32_t crtCrc,
              std::vector<SavBank> &out);
