// t-64: click (= release) detection for the menus (GPL-3.0)
// A press that is still held when a menu opens (the long press that opened
// it) must not count as a click when it is released.
#ifndef TDECK_CLICKDETECTOR_H
#define TDECK_CLICKDETECTOR_H

class ClickDetector {
public:
  void reset(bool buttonDownNow) {
    ignoreUntilUp = buttonDownNow;
    last = buttonDownNow;
  }
  // feed the current button state; true once per click (on release)
  bool update(bool down) {
    bool released = last && !down;
    last = down;
    if (released && ignoreUntilUp) {
      ignoreUntilUp = false;
      return false;
    }
    return released;
  }

private:
  bool last = false;
  bool ignoreUntilUp = false;
};

#endif // TDECK_CLICKDETECTOR_H
