// t-64: normal (8K/16K/Ultimax), Ocean and Magic Desk cartridges (GPL-3.0)
#pragma once
#include "Cartridge.h"
#include "CrtFile.h"
#include <vector>

// 8 KB banks by number; banks not in the image read $FF
class BankStore {
public:
  void put(uint16_t bank, const uint8_t *data, uint32_t size);
  uint8_t read(uint32_t bank, uint16_t off) const;

private:
  std::vector<uint8_t> mem;
  std::vector<bool> present;
};

// type 0: lines fixed by the header
class NormalCart : public Cartridge {
public:
  explicit NormalCart(const CrtImage &img);
  void reset() override;
  uint8_t readRoml(uint16_t off) override;
  uint8_t readRomh(uint16_t off) override;

private:
  bool startExrom, startGame;
  BankStore roml, romh; // bank 0 only
};

// type 5: $DE00 selects the bank, ROML and ROMH read the same bank
class OceanCart : public Cartridge {
public:
  explicit OceanCart(const CrtImage &img);
  void reset() override;
  uint8_t readRoml(uint16_t off) override;
  uint8_t readRomh(uint16_t off) override;
  void writeIO1(uint8_t off, uint8_t v) override;

private:
  bool startExrom, startGame;
  uint8_t bank = 0;
  BankStore banks;
};

// type 19: 8K mode, $DE00 selects the bank, bit 7 switches the cartridge off
class MagicDeskCart : public Cartridge {
public:
  explicit MagicDeskCart(const CrtImage &img);
  void reset() override;
  uint8_t readRoml(uint16_t off) override;
  uint8_t readRomh(uint16_t off) override { return 0xFF; }
  void writeIO1(uint8_t off, uint8_t v) override;

private:
  uint8_t bank = 0;
  BankStore banks;
};
