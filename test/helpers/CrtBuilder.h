// Test helper: builds .crt images in memory
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct TestChip {
  uint16_t bank;
  uint16_t loadAddr;
  uint16_t size;
  uint8_t fill; // every byte of the chip, except byte 1 = bank number
};

inline void putBE16(std::vector<uint8_t> &v, size_t at, uint16_t x) {
  v[at] = x >> 8;
  v[at + 1] = x & 0xFF;
}

inline void putBE32(std::vector<uint8_t> &v, size_t at, uint32_t x) {
  for (int i = 0; i < 4; i++) {
    v[at + i] = (x >> (24 - 8 * i)) & 0xFF;
  }
}

// exromByte/gameByte as stored in the header: 0 = line active
inline std::vector<uint8_t> makeCrt(uint16_t hwType, uint8_t exromByte,
                                    uint8_t gameByte,
                                    const std::vector<TestChip> &chips,
                                    uint32_t headerLen = 0x40,
                                    const std::string &name = "TEST") {
  std::vector<uint8_t> v(headerLen, 0);
  const char *sig = "C64 CARTRIDGE   ";
  for (int i = 0; i < 16; i++) {
    v[i] = sig[i];
  }
  putBE32(v, 0x10, headerLen);
  putBE16(v, 0x14, 0x0100);
  putBE16(v, 0x16, hwType);
  v[0x18] = exromByte;
  v[0x19] = gameByte;
  for (size_t i = 0; i < name.size() && i < 32; i++) {
    v[0x20 + i] = name[i];
  }
  for (const TestChip &c : chips) {
    size_t at = v.size();
    v.resize(at + 0x10 + c.size, c.fill);
    v[at] = 'C';
    v[at + 1] = 'H';
    v[at + 2] = 'I';
    v[at + 3] = 'P';
    putBE32(v, at + 4, 0x10 + c.size);
    putBE16(v, at + 8, 0);
    putBE16(v, at + 10, c.bank);
    putBE16(v, at + 12, c.loadAddr);
    putBE16(v, at + 14, c.size);
    if (c.size > 1) {
      v[at + 0x10 + 1] = c.bank & 0xFF;
    }
  }
  return v;
}
