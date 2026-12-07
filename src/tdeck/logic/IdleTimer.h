// t-64: when the T-Deck falls asleep after inactivity (GPL-3.0)
#ifndef TDECK_IDLETIMER_H
#define TDECK_IDLETIMER_H
#include <cstdint>

// ms since t; millis() may wrap, and a task may have stored a time read just
// after nowMs ("in the future"): that counts as age 0
inline uint32_t activityAge(uint32_t nowMs, uint32_t t) {
  uint32_t age = nowMs - t;
  return age >= 0x80000000u ? 0 : age;
}

// true when nothing happened for `minutes` (0 = never)
inline bool sleepDue(uint32_t nowMs, uint32_t lastActivityMs, uint8_t minutes) {
  if (minutes == 0) {
    return false;
  }
  return activityAge(nowMs, lastActivityMs) >= minutes * 60000u;
}

// busy: input held (fire, key) or a game still loading: never sleep then
inline bool shouldSleep(uint32_t nowMs, uint32_t lastActivityMs, uint8_t minutes, bool busy) {
  return !busy && sleepDue(nowMs, lastActivityMs, minutes);
}

// the most recent of three timestamps (smallest age)
inline uint32_t latestActivity(uint32_t nowMs, uint32_t a, uint32_t b, uint32_t c) {
  uint32_t best = a;
  if (activityAge(nowMs, b) < activityAge(nowMs, best)) {
    best = b;
  }
  if (activityAge(nowMs, c) < activityAge(nowMs, best)) {
    best = c;
  }
  return best;
}

#endif // TDECK_IDLETIMER_H
