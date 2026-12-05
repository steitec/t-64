// t-64: CRC32 (zlib polynomial) (GPL-3.0)
#pragma once
#include <cstddef>
#include <cstdint>

// continue a CRC32: start with crc = 0, feed the data in pieces
inline uint32_t crc32Update(uint32_t crc, const uint8_t *p, size_t n) {
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int k = 0; k < 8; k++) {
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
  }
  return ~crc;
}

inline uint32_t crc32(const uint8_t *p, size_t n) { return crc32Update(0, p, n); }
