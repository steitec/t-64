// t-64: .sav file with the changed flash banks of a cartridge (GPL-3.0)
#include "SavFile.h"
#include <cstring>

namespace {
constexpr const char MAGIC[6] = {'T', '6', '4', 'S', 'A', 'V'};
constexpr uint8_t VERSION = 1;
constexpr size_t HEADER = 6 + 1 + 2 + 4 + 2;
constexpr size_t BANK = 0x2000;
constexpr size_t ENTRY = 2 + BANK;

void put16(std::vector<uint8_t> &v, uint16_t x) {
  v.push_back(x & 0xFF);
  v.push_back(x >> 8);
}
void put32(std::vector<uint8_t> &v, uint32_t x) {
  for (int i = 0; i < 4; i++) {
    v.push_back((x >> (8 * i)) & 0xFF);
  }
}
uint16_t get16(const uint8_t *p) { return p[0] | (p[1] << 8); }
uint32_t get32(const uint8_t *p) {
  return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}
} // namespace

std::vector<uint8_t> buildSav(uint16_t hwType, uint32_t crtCrc,
                              const std::vector<SavBank> &banks) {
  std::vector<uint8_t> v(MAGIC, MAGIC + 6);
  v.reserve(HEADER + banks.size() * ENTRY);
  v.push_back(VERSION);
  put16(v, hwType);
  put32(v, crtCrc);
  put16(v, banks.size());
  for (const SavBank &b : banks) {
    v.push_back(b.chip);
    v.push_back(b.bank);
    v.insert(v.end(), b.data, b.data + BANK);
  }
  return v;
}

bool parseSav(const uint8_t *data, size_t len, uint16_t hwType, uint32_t crtCrc,
              std::vector<SavBank> &out) {
  out.clear();
  if (len < HEADER || memcmp(data, MAGIC, 6) != 0 || data[6] != VERSION ||
      get16(data + 7) != hwType || get32(data + 9) != crtCrc) {
    return false;
  }
  size_t count = get16(data + 13);
  if (len != HEADER + count * ENTRY) {
    return false;
  }
  for (size_t i = 0; i < count; i++) {
    const uint8_t *e = data + HEADER + i * ENTRY;
    out.push_back({e[0], e[1], e + 2});
  }
  return true;
}
