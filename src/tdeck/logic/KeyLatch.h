// t-64: holds one C64 key for a number of keyboard scans (GPL-3.0)
// The stock T-Deck keyboard sends no key release, so a key is held for a
// fixed number of 8 ms scans. Not thread-safe: the driver guards it.
#ifndef TDECK_KEYLATCH_H
#define TDECK_KEYLATCH_H
#include "KeyMap.h"
#include <cstdint>

class KeyLatch {
public:
  // shift/ctrl/C= is down alone for this many scans before the key joins it
  // (like real typing; some games only accept shift + key that way)
  static constexpr uint8_t MOD_LEAD_SCANS = 5;

  void press(const C64Key &k, uint8_t scans) {
    if (!k.valid || k.restore || scans == 0) {
      return;
    }
    key = k;
    bool modified = k.shiftctrl != 0 && k.dc00 != 0xff;
    lead = modified ? MOD_LEAD_SCANS : 0;
    left = scans + lead;
  }
  void tick() {
    if (lead > 0) {
      lead--;
    }
    if (left > 0 && --left == 0) {
      releaseAll();
    }
  }
  void releaseAll() {
    left = 0;
    lead = 0;
    key = C64Key{0xff, 0xff, 0, false, false};
  }
  uint8_t dc00() const { return (left && !lead) ? key.dc00 : 0xff; }
  uint8_t dc01() const { return (left && !lead) ? key.dc01 : 0xff; }
  uint8_t shiftctrl() const { return left ? key.shiftctrl : 0; }

private:
  C64Key key{0xff, 0xff, 0, false, false};
  uint8_t left = 0;
  uint8_t lead = 0;
};

#endif // TDECK_KEYLATCH_H
