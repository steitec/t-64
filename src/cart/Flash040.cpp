// t-64: AM29F040 flash chip as used on the EasyFlash cartridge (GPL-3.0)
#include "Flash040.h"
#include <cstring>

Flash040::Flash040(uint8_t *mem) : mem(mem) {}

uint8_t Flash040::read(uint32_t addr) const {
  addr &= SIZE - 1;
  if (autoselect) {
    switch (addr & 0xFF) {
    case 0: return 0x01; // AMD
    case 1: return 0xA4; // AM29F040
    case 2: return 0x00; // sector not protected
    }
  }
  return mem[addr];
}

void Flash040::resetState() {
  state = State::Read;
  autoselect = false;
}

bool Flash040::bankDirty(uint8_t bank) const {
  return bank < 64 && (dirty >> bank) & 1;
}

void Flash040::markDirty(uint8_t bank) {
  if (bank < 64) {
    dirty |= uint64_t(1) << bank;
  }
}

void Flash040::write(uint32_t addr, uint8_t val) {
  addr &= SIZE - 1;
  const uint32_t cmdAddr = addr & 0x7FF;
  if (val == 0xF0 && state != State::Program) {
    resetState();
    return;
  }
  switch (state) {
  case State::Read:
  case State::Autoselect:
    state = (cmdAddr == 0x555 && val == 0xAA) ? State::Cyc1 : state;
    break;
  case State::Cyc1:
    state = (cmdAddr == 0x2AA && val == 0x55) ? State::Cyc2 : State::Read;
    break;
  case State::Cyc2:
    state = State::Read;
    if (cmdAddr == 0x555) {
      if (val == 0xA0) {
        state = State::Program;
      } else if (val == 0x80) {
        state = State::Erase1;
      } else if (val == 0x90) {
        autoselect = true;
        state = State::Autoselect;
      }
    }
    break;
  case State::Program:
    mem[addr] &= val;
    markDirty(addr / BANK);
    writes++;
    state = State::Read;
    break;
  case State::Erase1:
    state = (cmdAddr == 0x555 && val == 0xAA) ? State::Erase2 : State::Read;
    break;
  case State::Erase2:
    state = (cmdAddr == 0x2AA && val == 0x55) ? State::Erase3 : State::Read;
    break;
  case State::Erase3:
    if (cmdAddr == 0x555 && val == 0x10) {
      memset(mem, 0xFF, SIZE);
      dirty = ~uint64_t(0);
      writes++;
    } else if (val == 0x30) {
      uint32_t sector = addr & ~0xFFFFu;
      memset(mem + sector, 0xFF, 0x10000);
      for (uint32_t b = sector / BANK; b < sector / BANK + 8; b++) {
        markDirty(b);
      }
      writes++;
    }
    state = State::Read;
    break;
  }
  if (state == State::Read) {
    autoselect = false;
  }
}
