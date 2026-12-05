// t-64: interface of an inserted cartridge (GPL-3.0)
#pragma once
#include <cstdint>
#include <vector>

// one 8 KB flash bank: chip 0 = ROML, chip 1 = ROMH
struct SavBank {
  uint8_t chip;
  uint8_t bank;
  const uint8_t *data; // 0x2000 bytes
};

class Cartridge {
public:
  virtual ~Cartridge() = default;
  virtual void reset() = 0;
  bool exromActive() const { return exrom; }
  bool gameActive() const { return game; }
  // off: 0..0x1FFF within ROML ($8000) or ROMH ($A000 / $E000)
  virtual uint8_t readRoml(uint16_t off) = 0;
  virtual uint8_t readRomh(uint16_t off) = 0;
  virtual void writeRoml(uint16_t off, uint8_t v) {}
  virtual void writeRomh(uint16_t off, uint8_t v) {}
  // off: 0..0xFF within I/O1 ($DE00) or I/O2 ($DF00)
  virtual uint8_t readIO1(uint8_t off) { return 0xFF; }
  virtual void writeIO1(uint8_t off, uint8_t v) {}
  virtual uint8_t readIO2(uint8_t off) { return 0xFF; }
  virtual void writeIO2(uint8_t off, uint8_t v) {}
  // flash (EasyFlash only)
  virtual uint32_t flashWriteCount() const { return 0; }
  virtual std::vector<SavBank> dirtyFlashBanks() const { return {}; }
  virtual void applyFlashBank(uint8_t chip, uint8_t bank, const uint8_t *data) {}

protected:
  bool exrom = false;
  bool game = false;
};
