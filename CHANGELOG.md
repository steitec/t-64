# Changelog

Changes of t-64, the LilyGO T-Deck port of [T-HMI-C64](https://github.com/retroelec/T-HMI-C64). Releases are git
tags `vMAJOR.MINOR.PATCH` with an app image for a [T-Boot](https://github.com/steitec/t-boot) slot; the build takes
the version from `git describe`, so builds between releases show e.g. `0.1.2-3-gabc1234`.

## Unreleased

- Under T-Boot with the [T-Keyboard firmware](https://github.com/steitec/t-keyboard): the sleep time and the keyboard light level come from
  T-Boot's settings (Keyboard light, Sleep after); the menu item *Sleep after* is hidden then, and the keyboard is lit
  automatically instead of with Alt + B.
- *Power off* switches the keyboard light off first (T-Keyboard firmware); the keyboard keeps its power in deep sleep.
- Standalone or with the original keyboard firmware nothing changes.
- TBootApi 0.2.0 from T-Boot.

## 0.3.0 – 2026-12-08

- Tape images (`.t64`) in `/c64/`: marked `[t64]` in the game list; choosing one restarts the C64, loads the first
  program of the tape and starts it with `RUN`. Wrong end addresses written by some converters are corrected
  from the file.
- Support for the [T-Keyboard firmware](https://github.com/steitec/t-keyboard) on the keyboard controller,
  detected at start: keys are held as long as they are held, several keys at once reach the C64 (full keyboard
  matrix), the fire key holds fire. Fast typing: a key pressed within 150 ms of the previous one replaces it.
- Alt layer with the T-Keyboard firmware: Alt + W E R S D F Z X = F1–F8, Alt + Q = RUN/STOP, Alt + Backspace =
  RESTORE, Alt + C / Alt + K = C= / CTRL for the next key, Alt + B = keyboard light.
- With the stock keyboard firmware nothing changes.
- Docs: Sym + key (not Alt) gives the printed digits and symbols.
- Menu item "Sleep after" (off/1/5/10 min, 5 by default): without a key or trackball input for that long the
  game pauses and the display goes dark (with the T-Keyboard firmware also the keyboard light); a trackball click
  wakes the T-Deck and the game continues where it stopped. It does not fall asleep while a key or fire is held
  or a game is still being started.
- Fix: "Power off" restarted the T-Deck at once instead of staying off; the trackball click pin had no pull-up
  in deep sleep. A click wakes it again as before.
- Fix: `scripts/t64_upload.py ls` crashed when the USB link dropped a few bytes of a line; such lines are skipped
  now.

## 0.2.1 – 2026-12-06

- Menu item "Fire key" (off/Space/A): the chosen key fires as well (a short shot per press, the keyboard reports no
  release; hold fire with the trackball click). A is for games that use space, e.g. pause in Maniac Mansion. Off
  by default, the key is then the C64 key as before.

## 0.2.0 – 2026-12-05

- Cartridges (`.crt`): normal 8K/16K/Ultimax, Ocean, Magic Desk, EasyFlash with saving to `<name>.sav`.
  Cartridges show up in the game list with `[crt]`.
- Menu item "Change disk/module".
- Trackball accelerates: a single pulse holds the direction only for the set hold time (now down to 20 ms, before:
  60 ms), fast rolling holds it for at least 150 ms. Fine cursor steps and quick moves across the screen, e.g. in
  Zak McKracken.
- Sprites keep running through all their rows when a game moves them down while they are drawn (multiplexing):
  the characters in Zak McKracken were only visible as stripes.

## 0.1.2 – 2026-12-05

- Game list, menu, special keys and messages in English (before: German).
- README starts with the T-Deck section: screenshots, what works, quick install with T-Boot.

## 0.1.1 – 2026-12-04

- Screenshot of the display over USB: `scripts/t64_screenshot.py` (PNG, 320x240; `--scale 2` for 640x480).
- Menu with inverted header.
- Game list: a `>` at the end marks names that are too long for the line.
- Wiki with screenshots: https://github.com/steitec/t-64/wiki

## 0.1.0 – 2026-12-04

First release.

- Picture on the built-in display, built-in keyboard as C64 keyboard.
- Trackball as joystick (port 1/2, remembered per game), click = fire, hold 1 s = menu.
- Games as `.d64` in `/c64/` on the SD card, game list with autostart; copy games over USB with
  `scripts/t64_upload.py`.
- SID sound through the built-in speaker.
- Menu: special keys (F1–F8, RUN/STOP, RESTORE …), change disk, joystick port, volume, trackball hold time, reset,
  power off, back to T-Boot.
- Runs as a T-Boot slot; T-Boot shows it as t-64 with its version.
- Floppy: memory commands with missing arguments are rejected instead of reading past the end of the buffer
  (crashed with Boulder Dash UX1).
