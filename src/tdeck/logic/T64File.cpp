// t-64: reads the first program from a .t64 tape image (GPL-3.0)
#include "T64File.h"
#include <cstring>

namespace {
constexpr size_t HEADER = 0x40, ENTRY = 32;
constexpr uint16_t BAD_END = 0xC3C6; // written by broken converters

uint16_t u16(const uint8_t *p) { return p[0] | (p[1] << 8); }
uint32_t u32(const uint8_t *p) {
  return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}
} // namespace

bool parseT64(const uint8_t *img, size_t len, T64Prg &out, std::string &err) {
  if (len < HEADER || std::memcmp(img, "C64", 3) != 0) {
    err = "not a .t64 file";
    return false;
  }
  size_t maxEntries = u16(img + 0x22);
  if (maxEntries == 0) {
    maxEntries = 1; // some images leave it at 0
  }
  size_t fit = (len - HEADER) / ENTRY;
  if (maxEntries > fit) {
    maxEntries = fit;
  }
  const uint8_t *first = nullptr;
  for (size_t i = 0; i < maxEntries && !first; i++) {
    const uint8_t *e = img + HEADER + i * ENTRY;
    if (e[0] != 0) { // 0 = free slot
      first = e;
    }
  }
  if (!first) {
    err = "tape image is empty";
    return false;
  }
  uint16_t start = u16(first + 2), end = u16(first + 4);
  uint32_t offset = u32(first + 8);
  if (offset < HEADER || offset >= len) {
    err = "program outside the file";
    return false;
  }
  // bytes up to the next program or the end of the file
  size_t avail = len - offset;
  for (size_t i = 0; i < maxEntries; i++) {
    const uint8_t *e = img + HEADER + i * ENTRY;
    uint32_t o = u32(e + 8);
    if (e[0] != 0 && o > offset && o - offset < avail) {
      avail = o - offset;
    }
  }
  size_t size = (end > start && end != BAD_END) ? (size_t)(end - start) : avail;
  if (size > avail) {
    size = avail;
  }
  if (size > 0x10000u - start) {
    size = 0x10000u - start;
  }
  if (size == 0) {
    err = "program is empty";
    return false;
  }
  out.loadAddr = start;
  out.data.assign(img + offset, img + offset + size);
  return true;
}
