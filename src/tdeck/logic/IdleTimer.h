// t-64: when the T-Deck falls asleep after inactivity (GPL-3.0)
#ifndef TDECK_IDLETIMER_H
#define TDECK_IDLETIMER_H
#include <cstdint>

// true when nothing happened for `minutes` (0 = never); millis() may wrap
inline bool sleepDue(uint32_t nowMs, uint32_t lastActivityMs, uint8_t minutes) {
  if (minutes == 0) {
    return false;
  }
  return (uint32_t)(nowMs - lastActivityMs) >= minutes * 60000u;
}

// the most recent of three timestamps (smallest age), wrap-safe
inline uint32_t latestActivity(uint32_t nowMs, uint32_t a, uint32_t b, uint32_t c) {
  uint32_t best = a;
  if ((uint32_t)(nowMs - b) < (uint32_t)(nowMs - best)) {
    best = b;
  }
  if ((uint32_t)(nowMs - c) < (uint32_t)(nowMs - best)) {
    best = c;
  }
  return best;
}

#endif // TDECK_IDLETIMER_H
