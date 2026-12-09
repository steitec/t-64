// t-64: keyboard light with the T-Keyboard firmware (GPL-3.0)
#ifndef TDECK_KBLIGHT_H
#define TDECK_KBLIGHT_H
#include <cstdint>

// PWM duty the keyboard light should have.
// automatic: under T-Boot, the light follows T-Boot's level (autoDuty, 0 = off);
// otherwise ALT+B switches it (manualOn, at 127 like the original firmware's ALT+B).
// Asleep and before power off it is always dark.
inline uint8_t kbLightTarget(bool automatic, uint8_t autoDuty, bool manualOn, bool asleep,
                             bool poweredOff) {
  if (poweredOff || asleep) {
    return 0;
  }
  if (automatic) {
    return autoDuty;
  }
  return manualOn ? 127 : 0;
}

// ALT+B switches the light only when it is not automatic
inline bool kbAltBToggles(bool automatic) { return !automatic; }

#endif // TDECK_KBLIGHT_H
