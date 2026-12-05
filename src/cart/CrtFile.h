// t-64: parser for .crt cartridge images (GPL-3.0)
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct CrtChip {
  uint16_t type; // 0 ROM, 1 RAM, 2 flash
  uint16_t bank;
  uint16_t loadAddr;
  uint16_t size;
  const uint8_t *data; // points into the buffer given to parseCrt
};

struct CrtImage {
  uint16_t hwType;
  bool exromActive; // line pulled low at power on
  bool gameActive;
  std::string name;
  std::vector<CrtChip> chips;
};

// largest image of a supported type (1 MB of ROM plus headers); bigger
// files are refused before they are read into memory
constexpr size_t CRT_MAX_FILE_SIZE = 0x110000;
inline bool crtFileSizeOk(size_t len) { return len <= CRT_MAX_FILE_SIZE; }

// false and a message in err if the image is damaged
bool parseCrt(const uint8_t *data, size_t len, CrtImage &out, std::string &err);
