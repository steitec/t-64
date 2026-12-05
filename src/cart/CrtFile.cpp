// t-64: parser for .crt cartridge images (GPL-3.0)
#include "CrtFile.h"
#include <cstring>

namespace {
uint16_t be16(const uint8_t *p) { return (p[0] << 8) | p[1]; }
uint32_t be32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | (p[2] << 8) | p[3];
}
constexpr size_t MIN_HEADER = 0x40;
constexpr size_t CHIP_HEADER = 0x10;
} // namespace

bool parseCrt(const uint8_t *data, size_t len, CrtImage &out, std::string &err) {
  out = CrtImage{};
  if (len < MIN_HEADER) {
    err = "file too short";
    return false;
  }
  if (memcmp(data, "C64 CARTRIDGE   ", 16) != 0) {
    err = "not a .crt file";
    return false;
  }
  uint32_t headerLen = be32(data + 0x10);
  if (headerLen < MIN_HEADER || headerLen > len) {
    err = "bad header length";
    return false;
  }
  out.hwType = be16(data + 0x16);
  out.exromActive = data[0x18] == 0;
  out.gameActive = data[0x19] == 0;
  const char *name = (const char *)data + 0x20;
  out.name.assign(name, strnlen(name, 32));
  size_t pos = headerLen;
  while (pos < len) {
    if (len - pos < CHIP_HEADER || memcmp(data + pos, "CHIP", 4) != 0) {
      err = "damaged CHIP packet";
      return false;
    }
    const uint8_t *h = data + pos;
    uint32_t packetLen = be32(h + 4);
    CrtChip c{be16(h + 8), be16(h + 10), be16(h + 12), be16(h + 14), h + CHIP_HEADER};
    if (c.size == 0 || c.bank > 255 || packetLen < CHIP_HEADER + c.size ||
        packetLen > len - pos) {
      err = "damaged CHIP packet";
      return false;
    }
    out.chips.push_back(c);
    pos += packetLen;
  }
  return true;
}
