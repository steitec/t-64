// t-64: reads the first program from a .t64 tape image (GPL-3.0)
#ifndef TDECK_T64FILE_H
#define TDECK_T64FILE_H
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct T64Prg {
  uint16_t loadAddr = 0;
  std::vector<uint8_t> data; // without the load address
};

// first used entry of the directory; the length comes from the file offsets
// when the end address is missing or wrong (many converters write $C3C6);
// false and a message in err for broken images
bool parseT64(const uint8_t *img, size_t len, T64Prg &out, std::string &err);

#endif // TDECK_T64FILE_H
