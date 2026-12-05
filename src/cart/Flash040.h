// t-64: AM29F040 flash chip as used on the EasyFlash cartridge (GPL-3.0)
#pragma once
#include <cstdint>

class Flash040 {
public:
  static constexpr uint32_t SIZE = 0x80000; // 64 banks of 8 KB
  static constexpr uint32_t BANK = 0x2000;

  explicit Flash040(uint8_t *mem); // mem: SIZE bytes, owned by the caller
  uint8_t read(uint32_t addr) const;
  void write(uint32_t addr, uint8_t val);
  void resetState();
  bool bankDirty(uint8_t bank) const;
  void markDirty(uint8_t bank);
  uint32_t writeCount() const { return writes; }

private:
  enum class State : uint8_t { Read, Cyc1, Cyc2, Program, Erase1, Erase2, Erase3, Autoselect };
  uint8_t *mem;
  State state = State::Read;
  bool autoselect = false; // read IDs instead of data
  uint64_t dirty = 0;      // one bit per bank
  uint32_t writes = 0;
};
