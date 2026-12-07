// t-64: trackball pulses -> C64 joystick bits (GPL-3.0)
#include "TrackballLogic.h"

namespace {
constexpr uint8_t opposite(uint8_t d) { return d ^ 1; } // up<->down, left<->right
} // namespace

TrackballLogic::TrackballLogic(uint32_t holdMs, uint32_t menuMs)
    : holdMs(holdMs), menuMs(menuMs) {}

void TrackballLogic::pulse(TbDir d, uint32_t nowMs) {
  uint8_t i = (uint8_t)d;
  bool fast = hadPulse[i] && (uint32_t)(nowMs - lastPulse[i]) <= FAST_GAP_MS;
  hadPulse[i] = true;
  lastPulse[i] = nowMs;
  dirActive[i] = true;
  dirTime[i] = nowMs;
  dirHold[i] = fast && FAST_HOLD_MS > holdMs ? FAST_HOLD_MS : holdMs;
  dirActive[opposite(i)] = false;
  hadPulse[opposite(i)] = false; // reversing starts with a fine step
}

void TrackballLogic::button(bool down, uint32_t nowMs) {
  if (down && !pressed) {
    pressTime = nowMs;
    menuFired = false;
  }
  pressed = down;
}

void TrackballLogic::keyFire(uint32_t nowMs) {
  keyFireActive = true;
  keyFireTime = nowMs;
}

uint8_t TrackballLogic::joyBits(uint32_t nowMs) const {
  uint8_t bits = 0xff;
  for (uint8_t i = 0; i < 4; i++) {
    if (dirActive[i] && (uint32_t)(nowMs - dirTime[i]) <= dirHold[i]) {
      bits &= (uint8_t) ~(1 << i);
    }
  }
  if (keyFireHeld || (keyFireActive && (uint32_t)(nowMs - keyFireTime) <= KEY_FIRE_MS)) {
    bits &= (uint8_t) ~(1 << 4);
  }
  if (pressed && !menuFired) {
    if ((uint32_t)(nowMs - pressTime) >= menuMs) {
      menuFired = true;
      menuRequest = true;
    } else {
      bits &= (uint8_t) ~(1 << 4);
    }
  }
  return bits;
}

bool TrackballLogic::takeMenuRequest() {
  bool r = menuRequest;
  menuRequest = false;
  return r;
}
