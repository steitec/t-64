// t-64: EasyFlash cartridge (type 32) with writable flash (GPL-3.0)
#pragma once
#include "Cartridge.h"
#include "CrtFile.h"
#include "Flash040.h"
#include <vector>

class EasyFlashCart : public Cartridge {
public:
  explicit EasyFlashCart(const CrtImage &img);
  EasyFlashCart(const EasyFlashCart &) = delete; // flash points into mem
  EasyFlashCart &operator=(const EasyFlashCart &) = delete;
  void reset() override;
  uint8_t readRoml(uint16_t off) override;
  uint8_t readRomh(uint16_t off) override;
  void writeRoml(uint16_t off, uint8_t v) override;
  void writeRomh(uint16_t off, uint8_t v) override;
  void writeIO1(uint8_t off, uint8_t v) override;
  uint8_t readIO2(uint8_t off) override { return ram[off]; }
  void writeIO2(uint8_t off, uint8_t v) override { ram[off] = v; }
  uint32_t flashWriteCount() const override;
  std::vector<SavBank> dirtyFlashBanks() const override;
  void applyFlashBank(uint8_t chip, uint8_t bank, const uint8_t *data) override;

private:
  void setControl(uint8_t v);
  std::vector<uint8_t> mem[2]; // chip 0 = ROML, chip 1 = ROMH, 512 KB each
  Flash040 flash[2];
  uint8_t bank = 0;
  uint8_t ram[256] = {};
};
