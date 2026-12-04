// t-64: argument check for 1541 memory commands (GPL-3.0)
// M-R/M-E need a 2-byte address, M-W also a byte count; a command with fewer
// argument bytes must be rejected (Floppy.cpp read past the end before).
#ifndef TDECK_FLOPPYCMD_H
#define TDECK_FLOPPYCMD_H
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

inline bool memoryCmdArgsOk(const std::string &cmd, size_t nargs) {
  size_t need = (cmd == "M-W") ? 3 : 2;
  return nargs >= need;
}

// M-R byte count: third argument byte, 0 = 256, missing = 1 (like a 1541)
inline uint16_t memoryReadLength(const std::vector<uint8_t> &args) {
  if (args.size() < 3) {
    return 1;
  }
  return args[2] == 0 ? 256 : args[2];
}

#endif // TDECK_FLOPPYCMD_H
