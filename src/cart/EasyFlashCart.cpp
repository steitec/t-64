// t-64: EasyFlash cartridge (type 32) with writable flash (GPL-3.0)
#include "EasyFlashCart.h"
#include <cstring>

namespace {
constexpr uint32_t BANK = Flash040::BANK;
}

EasyFlashCart::EasyFlashCart(const CrtImage &img)
    : mem{std::vector<uint8_t>(Flash040::SIZE, 0xFF),
          std::vector<uint8_t>(Flash040::SIZE, 0xFF)},
      flash{Flash040(mem[0].data()), Flash040(mem[1].data())} {
  for (const CrtChip &c : img.chips) {
    if (c.bank >= 64) {
      continue;
    }
    uint32_t at = c.bank * BANK;
    if (c.loadAddr == 0x8000) {
      uint32_t lo = c.size < BANK ? c.size : BANK;
      memcpy(mem[0].data() + at, c.data, lo);
      if (c.size > BANK) {
        uint32_t hi = c.size - BANK < BANK ? c.size - BANK : BANK;
        memcpy(mem[1].data() + at, c.data + BANK, hi);
      }
    } else if (c.loadAddr == 0xA000 || c.loadAddr == 0xE000) {
      memcpy(mem[1].data() + at, c.data, c.size < BANK ? c.size : BANK);
    }
  }
}

void EasyFlashCart::reset() {
  bank = 0;
  setControl(0);
  flash[0].resetState();
  flash[1].resetState();
}

void EasyFlashCart::setControl(uint8_t v) {
  // bit 0 G, bit 1 X, bit 2 M (0: GAME from the boot jumper = active)
  exrom = v & 0x02;
  game = (v & 0x04) ? (v & 0x01) : true;
}

uint8_t EasyFlashCart::readRoml(uint16_t off) { return flash[0].read(bank * BANK + off); }
uint8_t EasyFlashCart::readRomh(uint16_t off) { return flash[1].read(bank * BANK + off); }
void EasyFlashCart::writeRoml(uint16_t off, uint8_t v) { flash[0].write(bank * BANK + off, v); }
void EasyFlashCart::writeRomh(uint16_t off, uint8_t v) { flash[1].write(bank * BANK + off, v); }

void EasyFlashCart::writeIO1(uint8_t off, uint8_t v) {
  if (off == 0) {
    bank = v & 0x3F;
  } else if (off == 2) {
    setControl(v);
  }
}

uint32_t EasyFlashCart::flashWriteCount() const {
  return flash[0].writeCount() + flash[1].writeCount();
}

std::vector<SavBank> EasyFlashCart::dirtyFlashBanks() const {
  std::vector<SavBank> out;
  for (uint8_t chip = 0; chip < 2; chip++) {
    for (uint8_t b = 0; b < 64; b++) {
      if (flash[chip].bankDirty(b)) {
        out.push_back({chip, b, mem[chip].data() + b * BANK});
      }
    }
  }
  return out;
}

void EasyFlashCart::applyFlashBank(uint8_t chip, uint8_t b, const uint8_t *data) {
  if (chip > 1 || b >= 64) {
    return;
  }
  memcpy(mem[chip].data() + b * BANK, data, BANK);
  flash[chip].markDirty(b);
}
