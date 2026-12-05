// t-64: decides when changed cartridge flash is written to the .sav (GPL-3.0)
#pragma once
#include <cstdint>

class SaveTimer {
public:
  static constexpr uint32_t DELAY_MS = 2500;

  // after inserting a cartridge: count = its flashWriteCount()
  void reset(uint32_t count) {
    lastCount = savedCount = count;
    lastChangeMs = 0;
  }
  // true when the flash changed and then stayed unchanged for DELAY_MS
  bool due(uint32_t count, uint32_t nowMs) {
    if (count != lastCount) {
      lastCount = count;
      lastChangeMs = nowMs;
      return false;
    }
    return count != savedCount && nowMs - lastChangeMs >= DELAY_MS;
  }
  bool pending(uint32_t count) const { return count != savedCount; }
  void saved(uint32_t count) { savedCount = count; }
  // writing failed: try again DELAY_MS later
  void failed(uint32_t nowMs) { lastChangeMs = nowMs; }

private:
  uint32_t lastCount = 0;
  uint32_t savedCount = 0;
  uint32_t lastChangeMs = 0;
};
