// t-64: normal (8K/16K/Ultimax), Ocean and Magic Desk cartridges (GPL-3.0)
#include "SimpleCarts.h"
#include <cstring>

namespace {
constexpr uint32_t BANK = 0x2000;
}

void BankStore::put(uint16_t bank, const uint8_t *data, uint32_t size) {
  uint32_t end = bank * BANK + size;
  uint32_t banksNeeded = (end + BANK - 1) / BANK;
  if (mem.size() < banksNeeded * BANK) {
    mem.resize(banksNeeded * BANK, 0xFF);
    present.resize(banksNeeded, false);
  }
  memcpy(mem.data() + bank * BANK, data, size);
  for (uint32_t b = bank; b < banksNeeded; b++) {
    present[b] = true;
  }
}

uint8_t BankStore::read(uint32_t bank, uint16_t off) const {
  if (bank >= present.size() || !present[bank]) {
    return 0xFF;
  }
  return mem[bank * BANK + off];
}

NormalCart::NormalCart(const CrtImage &img)
    : startExrom(img.exromActive), startGame(img.gameActive) {
  for (const CrtChip &c : img.chips) {
    if (c.loadAddr == 0x8000) {
      roml.put(0, c.data, c.size < BANK ? c.size : BANK);
      if (c.size > BANK) {
        romh.put(0, c.data + BANK, c.size - BANK < BANK ? c.size - BANK : BANK);
      }
    } else if (c.loadAddr == 0xA000 || c.loadAddr == 0xE000) {
      romh.put(0, c.data, c.size < BANK ? c.size : BANK);
    } else if (c.loadAddr == 0xF000 && c.size <= 0x1000) {
      // 4 KB ultimax ROM: mirrored in both halves of ROMH
      std::vector<uint8_t> buf(BANK, 0xFF);
      memcpy(buf.data(), c.data, c.size);
      memcpy(buf.data() + 0x1000, c.data, c.size);
      romh.put(0, buf.data(), BANK);
    }
  }
}

void NormalCart::reset() {
  exrom = startExrom;
  game = startGame;
}

uint8_t NormalCart::readRoml(uint16_t off) { return roml.read(0, off); }
uint8_t NormalCart::readRomh(uint16_t off) { return romh.read(0, off); }

OceanCart::OceanCart(const CrtImage &img)
    : startExrom(img.exromActive), startGame(img.gameActive) {
  for (const CrtChip &c : img.chips) {
    banks.put(c.bank, c.data, c.size);
  }
}

void OceanCart::reset() {
  exrom = startExrom;
  game = startGame;
  bank = 0;
}

uint8_t OceanCart::readRoml(uint16_t off) { return banks.read(bank, off); }
uint8_t OceanCart::readRomh(uint16_t off) { return banks.read(bank, off); }
void OceanCart::writeIO1(uint8_t, uint8_t v) { bank = v & 0x3F; }

MagicDeskCart::MagicDeskCart(const CrtImage &img) {
  for (const CrtChip &c : img.chips) {
    banks.put(c.bank, c.data, c.size);
  }
}

void MagicDeskCart::reset() {
  exrom = true;
  game = false;
  bank = 0;
}

uint8_t MagicDeskCart::readRoml(uint16_t off) { return banks.read(bank, off); }

void MagicDeskCart::writeIO1(uint8_t, uint8_t v) {
  bank = v & 0x7F;
  exrom = !(v & 0x80);
}
