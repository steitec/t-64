# T-Deck: power save after inactivity – design

Date: 2026-12-07

## Intent

The T-Deck should save power when it is not used for a while, without losing the running game: a "light
sleep" that pauses everything and continues exactly where it stopped when woken with a trackball click. With
the T-Keyboard firmware the keyboard light goes off and on with it.

## Goals

- Menu setting "Sleep after": off / 1 / 5 / 10 min, stored with the other settings (NVS). Default 5 min.
- Inactivity = no key, no trackball movement, no trackball click.
- Asleep: emulation halted (game frozen, sound silent), display backlight off, display controller in sleep
  mode (ST7789 SLPIN), keyboard light off (T-Keyboard firmware only), CPU at 80 MHz.
- Wake: trackball click only. Restores 240 MHz, display (SLPOUT), backlight, keyboard light (only if it was on
  before), then the game continues. The waking click is swallowed (no fire, no menu selection).
- Also falls asleep while the menu / game list is open; after waking the menu is shown again as it was.
- Stock keyboard firmware: everything works except the keyboard light part (no light command there).

## Non-goals

- Real ESP32 light sleep (`esp_light_sleep_start`) or deep sleep for this mode.
- Waking by a key press.
- Dimming steps before sleeping.

## Anti-goals

- The game does not continue correctly after waking (state lost, garbled sound or picture, stuck key/fire).
- The T-Deck falls asleep while it is being used.
- The waking click reaches the game or the menu.

## Approaches (decided)

| Approach | Summary | Decision |
|---|---|---|
| A | halt emulation, backlight and keyboard light off, CPU keeps running at 240 MHz | rejected: saves least |
| **B** | as A, plus display controller sleep and CPU 80 MHz while asleep | **chosen by the user** |
| C | real ESP32 light sleep, wake by GPIO interrupt | rejected: timers, I2S and USB must restart cleanly – risk for the game |

## Design

- **Idle timer** as pure logic (`src/tdeck/logic/IdleTimer.h`, host-tested): `touch(nowMs)`,
  `due(nowMs, timeoutMs)`; timeout 0 = off.
- **Activity sources:** `TDeckKB` (any key byte / event), `TrackballJoystick` (pulses, click). Each records the
  time of the last input; `TDeckMenu` reads the newest one.
- **Where:** `TDeckMenu::loop()` (core 0, before every refresh) and the menu's own input loops check the timer
  and call `sleep()`, which uses the existing `halt()` / `resume()` when called from the game.
- **sleep():** halt emulation (if running), backlight off, ST7789 SLPIN, keyboard light off if on (T-Keyboard),
  `setCpuFrequencyMhz(80)`; then poll the click every ~50 ms. On click: wait for release, 240 MHz, SLPOUT +
  120 ms, backlight on, keyboard light back, reset click/nav state, `kb->releaseAll()`, resume (or redraw the
  menu).
- **Keyboard light state:** `TDeckKB` already tracks `backlightOn` (Alt+B); add `setBacklight(bool)` for
  sleep/wake, a no-op with the stock firmware.
- Battery check and low-battery power off keep working while asleep.

## Left to the builder

- Exact names, the menu label text, how the menu loops share the sleep check.
