# t-64 – C64 emulator on the LilyGO T-Deck

Port of T-HMI-C64 to the LilyGO T-Deck / T-Deck Plus: picture on the built-in display, built-in keyboard,
trackball as joystick, games as `.d64` disks, `.crt` cartridges or `.t64` tape images from the SD card, sound through
the built-in speaker. Runs as a
[T-Boot](https://github.com/steitec/t-boot) slot or standalone.

## Build

```bash
pio run -e tdeck        # firmware: .pio/build/tdeck/firmware.bin
pio test -e native      # host tests of the T-Deck logic
```

Needs PlatformIO; the `tdeck` environment fetches pioarduino (Arduino core 3.3.x / ESP-IDF 5.x).

## Install

**Under T-Boot** (recommended): copy `firmware.bin` to the SD card and install it in T-Boot (SD → file → slot),
or write it directly into a slot over USB:

```bash
esptool.py --chip esp32s3 write_flash 0x6A0000 .pio/build/tdeck/firmware.bin   # slot 2 (slot 1: 0x1A0000)
```

The app built with ESP-IDF 5 starts fine under the T-Boot bootloader (ESP-IDF 4.4.7).

**Standalone** (replaces T-Boot and its slots!): [web flasher](https://steitec.github.io/t-64/)
(`web/`, published by `scripts/publish_web_flasher.sh`), or `pio run -e tdeck -t upload` writes bootloader, partition
table (`partitions_standalone.csv`) and the app.

## Games on the SD card

Games are `.d64` disks, `.crt` cartridges or `.t64` tape images in the folder `/c64/` on the SD card. Cartridges
are marked `[crt]` in the game list; choosing one restarts the C64 with the cartridge inserted. Tape images are
marked `[t64]`; choosing one restarts the C64, copies the first program of the tape into memory and types `RUN`. Without a card reader they can be copied
over USB while t-64 is running:

```bash
~/.platformio/penv/bin/python scripts/t64_upload.py put game.d64 other.d64
~/.platformio/penv/bin/python scripts/t64_upload.py ls
~/.platformio/penv/bin/python scripts/t64_upload.py rm game.d64
```

Screenshot of the display (PNG, 320x240; `--scale 2` for 640x480):

```bash
~/.platformio/penv/bin/python scripts/t64_screenshot.py --scale 2 shot.png
```

More in the [wiki](https://github.com/steitec/t-64/wiki).

Cartridge types: normal 8K/16K/Ultimax, Ocean, Magic Desk, EasyFlash (no freezers). EasyFlash games that save to
the cartridge flash (e.g. Maniac Mansion) write the changed flash to `<name>.sav` next to the `.crt` a few seconds
after saving; the `.crt` itself is never changed. To start such a cartridge fresh, delete the `.sav`
(`t64_upload.py rm name.sav`).

Disks only as `.d64` (no `.g64`, `.d81`), tapes only as `.t64` (no `.tap`). A `.t64` with several programs only
starts the first one; games that load more parts from tape do not work. The floppy is emulated at the file level, not as a
real 1541: games with their own fast loader or copy protection may hang. Cracked/"1-file" versions work best.

## Controls

| Input | Effect |
|---|---|
| After start | game list; trackball up/down, left/right = page, click/Enter = load and start, `q`/Backspace = BASIC |
| Trackball | joystick (port 2 by default; a single pulse holds the direction for the hold time, 120 ms by default; fast rolling holds it for at least 150 ms) |
| Short click | fire |
| Space or A | fire as well, if chosen as "Fire key" in the menu (a short shot of about 50 ms per press; hold fire with the click) |
| Hold click 1 s | menu |
| Keyboard | C64 keyboard (Sym + key gives the digits and symbols printed on the keys) |

Menu: continue, special keys (F1–F8, RUN/STOP, RESTORE, C=, CTRL, cursor keys, CLR/HOME, SHIFT+RUN/STOP),
change disk, joystick port 1/2 (remembered per game), volume, trackball hold time (20–250 ms; lower = finer steps), fire key (off/Space/A, off by default), sleep after
(off/1/5/10 min, 5 by default: display and keyboard light off, game paused, a click wakes and it continues), reset, power off (a click wakes
the T-Deck again), back to T-Boot (only under T-Boot). Settings are kept in NVS (under T-Boot in the slot's own
namespace).

The stock keyboard firmware reports key presses only, no releases, so every key is held for about 50 ms. Games
that need a key to be held down are best played with the joystick.

With the [T-Keyboard firmware](https://github.com/steitec/t-keyboard) on the keyboard controller, t-64 detects it
at start and uses its event mode: every key is held exactly as long as you hold it, several keys at once reach
the C64, and the fire key holds fire while it is held. Fast typing stays safe: a key pressed within 150 ms of the
previous one replaces it (as on a real keyboard when you roll over), keys held longer stay down together. The Alt
key then gives the C64 keys the T-Deck lacks:

| Keys | C64 |
|---|---|
| Alt + W E R S D F Z X (printed 1–8) | F1–F8 |
| Alt + Q | RUN/STOP (with Shift: Shift+RUN/STOP) |
| Alt + Backspace | RESTORE |
| Alt + C | C= for the next key (press again to cancel) |
| Alt + K | CTRL for the next key (press again to cancel) |
| Alt + B | keyboard light on/off |

Implementation: `src/tdeck/logic/EventKeyboard.*` (events → C64 matrix, host-tested), `src/keyboard/TDeckKB.cpp`
(detection with command `0x08`, event mode `0x07`), `KeyboardDriver::getKeyMatrix()` and `scanFullMatrix()` in
`src/keyboard/KeyMatrix.h`.

## T-Deck specific files

| File | Contents |
|---|---|
| `src/board/T_Deck.h` | power, bus chip selects, battery, power off |
| `src/Config.h` (`BOARD_T_DECK`) | pins and drivers |
| `src/fs/SDCardSPI.*` | SD card on the SPI bus shared with the display |
| `src/keyboard/TDeckKB.*` | built-in keyboard (I2C 0x55) |
| `src/joystick/TrackballJoystick.*` | trackball joystick |
| `src/tdeck/` | game list, menu, settings, USB upload, T-Boot detection |
| `src/tdeck/logic/` | hardware-free logic with host tests in `test/` |
| `lib/TBootApi/` | copy of T-Boot's API header (MIT) |

Also changed for all boards: `Floppy.cpp` rejects `M-R`/`M-W`/`M-E` commands with missing argument bytes
(`30, SYNTAX ERROR`) instead of reading past the end of the argument buffer (crashed with Boulder Dash UX1).
