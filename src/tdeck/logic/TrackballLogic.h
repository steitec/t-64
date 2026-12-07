// t-64: trackball pulses -> C64 joystick bits (GPL-3.0)
#ifndef TDECK_TRACKBALLLOGIC_H
#define TDECK_TRACKBALLLOGIC_H
#include <cstdint>

enum class TbDir : uint8_t { Up = 0, Down = 1, Left = 2, Right = 3 };

// The trackball only sends pulses while it rolls. A single pulse holds its
// direction for holdMs (fine steps); a pulse that follows the previous one in
// the same direction within FAST_GAP_MS holds it for at least FAST_HOLD_MS, so
// fast rolling keeps the joystick pressed without gaps (games that speed the
// cursor up while held then cross the screen quickly). A pulse in the opposite
// direction ends the old one at once. A click is fire; holding it for menuMs requests the menu instead (fire
// is released then and stays released until the button goes up).
// keyFire() is fire from a keyboard key (space): the stock keyboard firmware
// sends no release, so it holds fire for KEY_FIRE_MS and never opens the menu.
class TrackballLogic {
public:
  static constexpr uint32_t FAST_GAP_MS = 100;
  static constexpr uint32_t FAST_HOLD_MS = 150;
  static constexpr uint32_t KEY_FIRE_MS = 50;
  explicit TrackballLogic(uint32_t holdMs = 120, uint32_t menuMs = 1000);
  void pulse(TbDir d, uint32_t nowMs);
  void button(bool pressed, uint32_t nowMs);
  void keyFire(uint32_t nowMs);
  // fire from a key of the T-Keyboard firmware, which reports the release: held while down
  void keyFireHold(bool down) { keyFireHeld = down; }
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
  uint32_t dirHold[4] = {0, 0, 0, 0};  // hold time of the last pulse
  bool hadPulse[4] = {false, false, false, false};
  uint32_t lastPulse[4] = {0, 0, 0, 0};
  bool pressed = false;
  uint32_t pressTime = 0;
  bool keyFireActive = false;
  bool keyFireHeld = false;
  uint32_t keyFireTime = 0;
  mutable bool menuFired = false;
  mutable bool menuRequest = false;
};

#endif // TDECK_TRACKBALLLOGIC_H
