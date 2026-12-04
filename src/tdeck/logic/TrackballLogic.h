// t-64: trackball pulses -> C64 joystick bits (GPL-3.0)
#ifndef TDECK_TRACKBALLLOGIC_H
#define TDECK_TRACKBALLLOGIC_H
#include <cstdint>

enum class TbDir : uint8_t { Up = 0, Down = 1, Left = 2, Right = 3 };

// The trackball only sends pulses while it rolls. Each pulse holds its
// direction for holdMs; a pulse in the opposite direction ends the old one at
// once. A click is fire; holding it for menuMs requests the menu instead (fire
// is released then and stays released until the button goes up).
class TrackballLogic {
public:
  explicit TrackballLogic(uint32_t holdMs = 120, uint32_t menuMs = 1000);
  void pulse(TbDir d, uint32_t nowMs);
  void button(bool pressed, uint32_t nowMs);
  // C64 layout, active low: bit0 up, 1 down, 2 left, 3 right, 4 fire
  uint8_t joyBits(uint32_t nowMs) const;
  bool takeMenuRequest(); // true exactly once per long click
  void setHoldMs(uint32_t ms) { holdMs = ms; }
  uint32_t getHoldMs() const { return holdMs; }

private:
  uint32_t holdMs;
  uint32_t menuMs;
  bool dirActive[4] = {false, false, false, false};
  uint32_t dirTime[4] = {0, 0, 0, 0};
  bool pressed = false;
  uint32_t pressTime = 0;
  mutable bool menuFired = false;
  mutable bool menuRequest = false;
};

#endif // TDECK_TRACKBALLLOGIC_H
