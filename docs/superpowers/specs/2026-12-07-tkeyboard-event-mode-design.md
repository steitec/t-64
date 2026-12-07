# T-Deck keyboard: event mode with the T-Keyboard firmware – design

Date: 2026-12-07

## Intent

The T-Deck's keyboard controller (ESP32-C3) can now run the T-Keyboard firmware
(https://github.com/steitec/t-keyboard). It reports **press and release of every key**, also
several at once (event mode, command `0x07`), and answers a version query (`0x08` → `C3 01`).
The protocol is in t-keyboard's `docs/PROTOCOL.md`; key numbers are `col * 7 + row` (0–34).

t-64 should use this when it is available:

1. **Real holding:** a C64 key stays pressed exactly as long as the T-Deck key is held, instead
   of the fixed ~50 ms (`KeyLatch`). This fixes the known limitation in the README for games.
2. **Several keys at once reach the C64**, for games with keyboard controls and for
   combinations.
3. **An Alt layer** for C64 keys the T-Deck lacks (F1–F8, RUN/STOP, RESTORE, C=, CTRL), so the
   menu is no longer needed for them while playing.

With LilyGO's original keyboard firmware everything stays exactly as today.

## Goals

- Detect the keyboard firmware at start; event mode with T-Keyboard, unchanged behaviour
  otherwise.
- The C64 sees the full set of held keys (8×8 matrix), not just one key plus modifiers.
- Alt layer as decided with the user (below).
- C= and CTRL from the Alt layer are **sticky** (one-shot), as decided with the user.
- No behaviour change for any other keyboard driver (BLE, web, SDL, Linux, …) or board.

## Non-goals

- Backlight sleep/wake with the screen: t-64 has no screen dimming, only power off (deep sleep),
  which cuts the keyboard's power anyway.
- Changes to the T-Keyboard firmware.
- Remapping the T-Deck keys positionally to the C64 layout (the T-Deck keys keep producing the
  characters printed on them).

## Anti-goals

- t-64 breaks for users with the original keyboard firmware.
- Typing in BASIC gets worse than today (lost or doubled characters, stuck keys).
- A key stays stuck in the C64 (e.g. after opening the menu, an overflow or a lost release).
- Emulation slows down noticeably (the matrix is read on every CIA port access).

## Facts from the code (current state)

- `src/keyboard/TDeckKB.cpp`: `pollTask` reads 1 byte from 0x55 every 10 ms; `scanKeyboard()`
  (every 8 ms) maps the character with `mapTDeckChar` and holds it via `KeyLatch` for
  `KEY_HOLD_SCANS` (6) scans; `KeyLatch` leads with the modifier for `MOD_LEAD_SCANS` (5) scans
  (some games, e.g. Zak McKracken, accept shift + key only if shift was down first).
- The menu reads characters via `takeMenuChar()`; special keys from the menu are injected with
  `injectSpecialKey()`; `releaseAll()` is called on menu open/close.
- Fire key (setting: off / Space / A): `isFireKey()` → `fireHandler()` → `TrackballJoystick::keyFire()`,
  which fires a pulse of `holdMs` (120 ms).
- `KeyboardDriver` exposes one key (`getKBCodeDC00/DC01`) plus `getShiftctrlcode()` (bits:
  1 shift, 2 ctrl, 4 C=). `C64Sys::getDC01()` passes them to `scanKeyMatrix()`
  (`src/keyboard/KeyMatrix.h`), which already models the wired-OR matrix for up to 4 keys,
  forward and reverse (`xchgports`). `actInGameKeycode` overrides the main key when chosen.
- Host tests: `pio test -e native`, folders `test/test_logic_*`, logic headers in
  `src/tdeck/logic` and `src/keyboard`.
- Physical keys (checked by the user on the device): **sym** + key gives the printed digits and
  symbols (sym+W = 1); **alt** + key gives the plain letter (alt+W = w), i.e. Alt is unused today.
  In the T-Keyboard key numbers: sym = 2, alt = 4, left shift = 13, right shift = 17, mic = 6,
  space = 5, enter = 24, backspace = 31. The README and wiki wrongly say "Alt + key gives the
  symbols" – to be corrected to "Sym".

## Approaches (decided)

| Approach | Summary | Decision |
|---|---|---|
| A | event mode only inside `TDeckKB`, interface unchanged: last pressed key + modifiers | rejected: several keys at once would not reach the C64 |
| **B** | as A, plus an optional full 8×8 matrix in `KeyboardDriver`, used by `C64Sys` when offered | **chosen by the user** |

## Design

### Detection (TDeckKB::init)

After the keyboard is found: write `0x08` (with STOP), read 2 bytes. `C3` + version ≥ 1 →
event mode: write `0x07`. Otherwise write nothing else and keep today's path. Log the result.

### Key mapping in event mode

Each T-Deck key press is turned into **one C64 key** at the moment of the press, remembered per
T-Deck key number, and released when that T-Deck key is released (even if modifiers changed in
between). Layers, decided by the keys held at press time:

| Held | T-Deck key | C64 |
|---|---|---|
| – | letter, space, enter, backspace | that key (`mapTDeckChar` of the plain character) |
| sym | key with printed symbol | the character's C64 key via `mapTDeckChar` (may add C64 shift, e.g. `"` = shift+2) |
| alt | W E R S D F Z X (printed 1–8) | F1–F8 (F2/F4/F6/F8 are C64 shift + F1/F3/F5/F7) |
| alt | Q | RUN/STOP |
| alt | Backspace | RESTORE (NMI on press, like `injectSpecialKey(Restore)`; nothing held) |
| alt | C | C= sticky |
| alt | K | CTRL sticky |
| alt | B | toggle keyboard backlight (t-64 does it: `0x01 0` / `0x01 <last or 127>`) |
| alt | other keys | nothing |

- **Physical shift** (left or right) is C64 shift and is held exactly as long as the T-Deck shift
  key, independent of other keys. Alt+Shift+Q therefore gives Shift+RUN/STOP.
- **sym, alt, mic** never reach the C64 themselves.
- **Sticky C= / CTRL:** Alt+C (Alt+K) arms C= (CTRL) for the next C64 key pressed; that key is
  pressed together with C= (CTRL), and the modifier is released with it. Arming the same one
  again disarms it. Both can be armed at once. Arming has no other visible effect (no on-screen
  indicator in this version).
- **Fire key** (setting Space / A): in event mode the fire is held while the key is held (needs a
  held-fire API in `TrackballJoystick` next to the pulse), instead of a 120 ms pulse; with the
  original firmware unchanged. Designer's call.
- **Menu characters:** on every press in event mode the driver also produces the character the
  original firmware would have produced (plain / sym / shift for letters, enter `0x0D`,
  backspace `0x08`), so `takeMenuChar()` keeps working.
- **Modifier lead:** when a press synthesises a C64 shift (sym symbols like `"`), keep the
  existing lead behaviour (shift alone first for a few scans) so such games keep working.
  Physical shift needs no lead, it is really pressed first.
- **Overlapping keys (typing vs. holding) – decided by the user: mixed rule.** When a new C64
  key is pressed while an older one is still held:
  - older key held for less than a threshold (start value 150 ms, a named constant to tune on
    the device): this is typing rollover – the older key is hidden from the C64 from now on, even
    if still physically held, and comes back only when pressed again;
  - older key held for the threshold or longer: deliberate holding – both stay in the matrix.
  Physical shift and armed C= / CTRL are never hidden. The rule protects BASIC typing (the KERNAL
  registers only one key at a time) while games that hold keys still get several keys at once.
- **Menu special keys (`injectSpecialKey`)** keep working in event mode: the latched injected
  key is merged into the matrix the driver offers (designer's call after the builder check).
- **Minimum hold:** every C64 key from a press is held for at least `KEY_HOLD_SCANS` scans
  (~50 ms, as today) even if the T-Deck key is released earlier, so short taps are not missed by
  the C64's 60 Hz keyboard scan or the shift lead (designer's call).
- **Synthesised shift** (sym symbols like `"`) is applied only while its key is the newest held
  C64 key, so it does not shift other keys held at the same time (designer's call).
- **Overflow (`0x7F`):** release everything, send `0x07` again (the keyboard then reports all
  keys still held as presses).
- **Menu open/close (`releaseAll`)**: release all held C64 keys and disarm sticky modifiers;
  keys still physically held do not come back until pressed again.

### Full matrix (KeyboardDriver / C64Sys)

- `KeyboardDriver` gets an optional method, default "not offered", e.g.
  `virtual bool getKeyMatrix(uint8_t rows[8]) { return false; }` – active-high: bit c of rows[r]
  = C64 key (row r, col c) pressed, including shift/ctrl/C= at their real matrix positions.
- `C64Sys::getDC01()`: if the driver offers a matrix and no in-game keycode is active, compute
  the port value from the full matrix (wired-OR, forward and reverse); otherwise the existing
  `scanKeyMatrix()` path, unchanged.
- The matrix scan is a pure function next to `scanKeyMatrix()` in `KeyMatrix.h`, host-tested,
  including agreement with `scanKeyMatrix()` for the single-key-plus-modifiers cases.
- `TDeckKB` offers the matrix only in event mode; it stays consistent under the existing `mux`
  (copy of 8 bytes).

### Old firmware path

Unchanged: `pending` character, `KeyLatch`, fire pulse, menu. `getKeyMatrix` returns false.

## Tests (host, `test/test_logic_*`)

- Matrix scan: empty, one key, several keys in different rows/columns, modifiers, reverse scan,
  same results as `scanKeyMatrix()` for one key + modifiers.
- Event mapping (pure logic, no I2C): plain letter held/released; shift held around a key;
  sym symbol with synthesised shift; alt layer F1–F8, F2 = shift+F1, RUN/STOP, Shift+RUN/STOP,
  RESTORE → NMI request, no held key; sticky C= / CTRL arm, apply to next key, release with it,
  disarm by repeating; two keys at once both in the matrix when the older one was held ≥ the
  threshold; the older key hidden when the newer one comes within the threshold (typing), and
  it stays hidden after the newer one is released; minimum hold for short taps; release after modifiers changed
  releases the right C64 key; overflow and releaseAll clear everything; menu character produced
  for each press; Alt+B → backlight toggle request.
- Existing tests stay green.

## Docs

- README, `docs/TDECK.md`, wiki Usage: "Sym + key gives the symbols"; new section for the Alt
  layer (only with T-Keyboard firmware), note that keys are really held with it.
- CHANGELOG entry.

## Left to the builder

- Names of the new logic module(s) and how the pure event mapping is split from `TDeckKB`.
- Poll interval in event mode (today 10 ms; 5 ms is fine).
- Number of lead scans for synthesised shift (reuse `MOD_LEAD_SCANS`).
- Where the backlight toggle remembers its brightness.

## Designer's calls (not explicitly decided by the user)

- Alt+B toggles the backlight in t-64 (the keyboard firmware stops doing it in event mode).
- Fire key held while pressed in event mode.
- Mic key unused; sym/alt never reach the C64.
- No on-screen indicator for armed C= / CTRL in this version.
- Arming the same sticky modifier twice disarms it.
