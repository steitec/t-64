# T-Keyboard event mode in t-64 – implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** With the T-Keyboard firmware, t-64 holds C64 keys exactly as long as the T-Deck keys,
passes several keys at once to the C64 through a full 8×8 matrix, and offers an Alt layer for
F1–F8, RUN/STOP, RESTORE, sticky C= / CTRL and the backlight; with the original keyboard
firmware nothing changes.

**Architecture:** A pure, host-tested logic class `EventKeyboard` (`src/tdeck/logic/`) turns
T-Keyboard event bytes plus time into a C64 matrix and actions. `KeyMatrix.h` gets a full-matrix
scan; `KeyboardDriver` gets an optional `getKeyMatrix()`, used by `C64Sys::getDC01()`. `TDeckKB`
detects the firmware, feeds events into `EventKeyboard`, merges menu-injected keys and publishes
the matrix lock-free. `TrackballLogic` gets a held keyboard fire.

**Tech stack:** C++17, PlatformIO (`env:tdeck` pioarduino, `env:native` Unity), FreeRTOS.

**Spec:** `docs/superpowers/specs/2026-12-07-tkeyboard-event-mode-design.md`
Protocol: https://github.com/steitec/t-keyboard/blob/main/docs/PROTOCOL.md

## Global constraints

- Event byte: bits 0–6 = key number + 1, bit 7 = released; `0x00` nothing; `0x7F` overflow.
  Key numbers: q0 w1 sym2 a3 alt4 space5 mic6 e7 s8 d9 p10 x11 z12 lshift13 r14 g15 t16 rshift17
  v18 c19 f20 u21 h22 y23 enter24 b25 n26 j27 o28 l29 i30 backspace31 $32 m33 k34.
- Version query `0x08` → `C3 01`; event mode `0x07`; brightness `0x01 <duty>`. Always STOP
  between write and read (`Wire.endTransmission()` with default `true`).
- Constants: `ROLLOVER_MS = 150`, `MIN_HOLD_MS = 48` (6 scans × 8 ms, as `KEY_HOLD_SCANS`),
  `SHIFT_LEAD_MS = 40` (5 scans, as `MOD_LEAD_SCANS`), backlight default duty 127.
- C64 matrix positions: shift = `C64_KEYCODE_SHIFTLEFT` (dc00 0xfd, dc01 0x7f), CTRL
  (0x7f, 0xfb), C= (0x7f, 0xdf); `rows[r]` bit `c` set = pressed, `r` = bit index of `~dc00`,
  `c` = bit index of `~dc01`.
- Old keyboard firmware: no behaviour change at all.
- Other keyboard drivers and boards: no behaviour change (`getKeyMatrix()` default false).
- English everywhere; no AI assistant names and no co-author lines in files or commits.
- Tests: `~/.platformio/penv/bin/pio test -e native` (all 180 existing tests stay green).
  Firmware build: `~/.platformio/penv/bin/pio run -e tdeck`.
- Work on branch `feat/tkeyboard-events`.

## Review focus

1. **Menu opened while keys are held:** after `releaseAll()` no C64 key stays pressed and keys
   still physically held do not come back until pressed again. Test in task 5
   (`test_release_all_clears_and_ignores_held`).
2. **Release arrives for a key that was pressed before event mode / before a resync:** ignored,
   nothing gets stuck. Test in task 3 (`test_release_without_press_ignored`).
3. **Key released while sym/alt/shift changed in between:** the C64 key from the press is
   released, not a different one. Test in task 3 (`test_release_uses_key_from_press`).
4. **Fire key and a C64 key at the same time** (Space as fire + cursor/letter): fire held, the
   other key in the matrix, Space never in the matrix. Test in task 4
   (`test_fire_key_not_in_matrix`).
5. **Game holding keys `ROLLOVER_MS` or longer and pressing a third:** all three in the matrix.
   Test in task 5 (`test_long_holds_accumulate`).

---

## File structure

```
src/keyboard/KeyMatrix.h            + matrixAddKey(), matrixAddModifiers(), scanFullMatrix()
src/keyboard/KeyboardDriver.h       + virtual bool getKeyMatrix(uint8_t rows[8])
src/C64Sys.cpp                      getDC01(): use the full matrix when offered
src/tdeck/logic/TrackballLogic.*    + keyFireHold(bool)
src/joystick/TrackballJoystick.h/.cpp + keyFireHold(bool) (any task)
src/tdeck/logic/EventKeyboard.h/.cpp  new: event bytes -> C64 matrix + actions (pure)
src/keyboard/TDeckKB.h/.cpp         firmware detection, event path, matrix publishing
src/tdeck/TDeckMenu.cpp             wire the held fire
test/test_logic_keymatrix/          + full matrix tests (existing folder)
test/test_logic_trackball/          + held fire tests (existing folder)
test/test_logic_eventkb/            new
README.md, docs/TDECK.md, CHANGELOG.md, ../t-64.wiki/Usage.md
```

---

### Task 1: Full matrix scan and the optional driver matrix

**Files:**
- Modify: `src/keyboard/KeyMatrix.h`, `src/keyboard/KeyboardDriver.h`, `src/C64Sys.cpp:55-65`
- Test: `test/test_logic_keymatrix/` (add to the existing test file and its `main`)

**Interfaces:**
- Produces (in `KeyMatrix.h`):
  - `inline void matrixAddKey(uint8_t rows[8], uint8_t dc00, uint8_t dc01)` – no-op if either is 0xff
  - `inline void matrixAddModifiers(uint8_t rows[8], uint8_t modifiers)` – `MOD_SHIFT/CTRL/CBM` at their matrix positions
  - `inline uint8_t scanFullMatrix(uint8_t selected, const uint8_t rows[8], bool reverse)` – same semantics as `scanKeyMatrix()` (forward: `selected` = active-low rows, result active-low columns; reverse: the other way)
- Produces (in `KeyboardDriver`): `virtual bool getKeyMatrix(uint8_t rows[8]) { return false; }`

- [ ] **Step 1: Failing tests**
  - `test_full_matrix_empty`: all rows 0 → `scanFullMatrix(0x00, rows, false) == 0xff`.
  - `test_full_matrix_matches_single_key`: for A (0xfd,0xfb) with each of modifiers 0, 1, 2, 4, 7 and `selected` in {0x00, 0xfd, 0xfe, 0x7f} and both directions: `scanFullMatrix(sel, rows, rev) == scanKeyMatrix(sel, 0xfd, 0xfb, mods, rev)` where `rows` = `matrixAddKey` + `matrixAddModifiers`.
  - `test_full_matrix_two_keys_different_rows`: A (0xfd,0xfb) + K (0xef,0xdf): `selected 0xfd` → 0xfb; `selected 0xef` → 0xdf; `selected 0x00` → 0xfb & 0xdf.
  - `test_full_matrix_reverse_two_keys`: same keys, reverse, `selected 0xfb` → 0xfd; `selected 0xdb` → 0xfd & 0xef.
  - `test_add_key_ignores_none`: `matrixAddKey(rows, 0xff, 0xfb)` leaves rows all 0.
- [ ] **Step 2: Run** `pio test -e native -f test_logic_keymatrix` → FAIL (functions missing)
- [ ] **Step 3: Implement** the three functions and the `KeyboardDriver` method.
- [ ] **Step 4: `C64Sys::getDC01()`**: if `actInGameKeycodeChosen && !xchgports` → existing path; else if `keyboard->getKeyMatrix(m)` → `return scanFullMatrix(dc00, m, xchgports)`; else existing path.
- [ ] **Step 5: Run** `pio test -e native` → all PASS; `pio run -e tdeck` → SUCCESS
- [ ] **Step 6: Commit** `"Keyboard: optional full C64 matrix for drivers"`

---

### Task 2: Held keyboard fire

**Files:** Modify `src/tdeck/logic/TrackballLogic.h/.cpp`, `src/joystick/TrackballJoystick.h/.cpp`; test `test/test_logic_trackball/`

**Interfaces:**
- Produces: `void TrackballLogic::keyFireHold(bool down)`; `void TrackballJoystick::keyFireHold(bool down)` (atomic flag, applied in `pollTask` like `keyFirePending`).

- [ ] **Step 1: Failing tests**
  - `test_key_fire_hold_down_up`: `keyFireHold(true)` → `joyBits(t)` bit 4 clear at t = 0, 500, 5000; `keyFireHold(false)` → bit 4 set.
  - `test_key_fire_hold_does_not_open_menu`: held 3000 ms → `takeMenuRequest()` false.
  - `test_key_fire_pulse_unchanged`: existing `keyFire()` still ends after `KEY_FIRE_MS`.
- [ ] **Step 2: FAIL** → **Step 3: implement** → **Step 4: PASS** (`pio test -e native`)
- [ ] **Step 5: Commit** `"Trackball: keyboard fire held while the key is held"`

---

### Task 3: EventKeyboard – press/release, layers plain/sym/shift, menu characters

**Files:** Create `src/tdeck/logic/EventKeyboard.h`, `src/tdeck/logic/EventKeyboard.cpp`, `test/test_logic_eventkb/test_main.cpp`

**Interfaces:**
- Consumes: `C64Key`, `mapTDeckChar`, `mapSpecialKey` (`KeyMap.h`), `matrixAddKey`, `matrixAddModifiers` (`KeyMatrix.h`)
- Produces:
  ```cpp
  struct EventActions {
    uint8_t menuChar = 0;        // character for takeMenuChar(), 0 = none
    bool restore = false;        // trigger RESTORE (NMI)
    bool toggleBacklight = false;
    bool resync = false;         // overflow: send 0x07 again
    int8_t fire = -1;            // -1 unchanged, 0 released, 1 pressed
  };
  class EventKeyboard {
  public:
    static constexpr uint32_t ROLLOVER_MS = 150, MIN_HOLD_MS = 48, SHIFT_LEAD_MS = 40;
    EventActions onEvent(uint8_t ev, uint32_t nowMs);
    void matrix(uint32_t nowMs, uint8_t rows[8]) const;  // rows cleared, then filled
    void releaseAll();
    void setFireKey(uint8_t key);  // 0 off, ' ' space, 'a' A (as Settings::fireKey)
  };
  ```

Rules for this task (spec "Key mapping in event mode"): on a press the C64 key is chosen once
and remembered per T-Deck key number: sym held → `mapTDeckChar(symbol char)`, else plain char
(letters lower case, space, enter `0x0D`, backspace `0x08`); physical shift (13, 17) → C64 shift
in the matrix while held (via `matrixAddModifiers`), not baked into the remembered key; sym, alt,
mic never in the matrix. A synthesised modifier from `mapTDeckChar` (e.g. `"`) shows shift alone
for `SHIFT_LEAD_MS`, then shift + key, and only while that key is the newest held one. The C64
key stays in the matrix until release, but at least `MIN_HOLD_MS` after the press. `menuChar` =
the character the original firmware would send (plain / sym / upper case with shift for letters,
`0x0D`, `0x08`). Symbol table = the original firmware's (`'1'` on w, `'"'` on l, …).

- [ ] **Step 1: Failing tests** (helpers: `press(kb, n, t)`, `release(kb, n, t)`, `held(rows, C64_KEYCODE_X)`)
  - `test_letter_held_until_release`: press a(3)@0 → matrix@10, @500 has A; release@600 → matrix@600 no A.
  - `test_min_hold_for_short_tap`: press a@0, release a@10 → matrix@40 has A, matrix@48 has none.
  - `test_physical_shift_held`: press lshift(13)@0, a@100 → matrix@150 has A + shift; release lshift@200 → matrix@210 A without shift.
  - `test_sym_digit`: press sym(2)@0, w(1)@10 → matrix@20 has `C64_KEYCODE_1`, menuChar `'1'`.
  - `test_sym_quote_shift_lead`: sym + l(29)@0 → matrix@10 shift only; matrix@50 shift + `C64_KEYCODE_2` (whatever `mapTDeckChar('"')` returns).
  - `test_synth_shift_only_for_newest`: sym+l held since 0, a pressed @300 (sym released before a) → matrix@400 has A without shift (the `"` key stays per rollover rules of task 5; here assert shift absent).
  - `test_release_uses_key_from_press`: sym + w@0 (C64 1), release sym@50, release w@100 → matrix@150 empty.
  - `test_release_without_press_ignored`: release a@0 → matrix empty, no crash.
  - `test_menu_chars`: a → `'a'`; shift+a → `'A'`; enter(24) → `0x0D`; backspace(31) → `0x08`; sym+w → `'1'`; release → menuChar 0.
  - `test_modifier_keys_not_in_matrix`: press sym, alt, mic → matrix empty, menuChar 0.
- [ ] **Step 2: FAIL** (`pio test -e native -f test_logic_eventkb`)
- [ ] **Step 3: Implement** (rollover rule may be a stub that keeps all keys; task 5 adds it)
- [ ] **Step 4: PASS** (`pio test -e native`)
- [ ] **Step 5: Commit** `"EventKeyboard: real key holding from T-Keyboard events"`

---

### Task 4: EventKeyboard – Alt layer, sticky C= / CTRL, RESTORE, backlight, fire key

**Files:** Modify `src/tdeck/logic/EventKeyboard.h/.cpp`, `test/test_logic_eventkb/test_main.cpp`

Rules: with alt (4) held at press time: w e r s d f z x → `mapSpecialKey(F1..F8)` (F2/F4/F6/F8
carry shift, shown with the lead like a synthesised shift); q → RUN/STOP; backspace →
`restore = true`, nothing held; c → toggle armed C=; k → toggle armed CTRL; b →
`toggleBacklight = true`; other keys nothing. Armed modifiers are added to the **next** C64 key
pressed (not modifier keys, not alt-layer actions) and released together with it; then disarmed.
Fire key (if set, without sym/alt held): space (5) or a (3) → `fire = 1` on press, `fire = 0` on
release, never in the matrix, no menuChar.

- [ ] **Step 1: Failing tests**
  - `test_alt_f1_to_f8`: for (w,e,r,s,d,f,z,x) with alt held → matrix@100 equals the F-key from `mapSpecialKey(F1..F8)` incl. shift for F2/4/6/8.
  - `test_alt_q_run_stop`: alt+q → RUN/STOP (0x7f,0x7f) held until q released.
  - `test_alt_shift_q_shift_run_stop`: lshift + alt + q → RUN/STOP + shift.
  - `test_alt_backspace_restore`: alt + backspace → `restore` true, matrix empty.
  - `test_sticky_cbm_applies_to_next_key`: alt+c (press+release), release alt, press a → matrix has A + C=; release a → empty (after min hold); press a again → A without C=.
  - `test_sticky_ctrl_with_sym_digit`: alt+k, release alt, sym+w → `C64_KEYCODE_1` + CTRL.
  - `test_sticky_twice_disarms`: alt+c twice, then a → no C=.
  - `test_sticky_both`: alt+c, alt+k, then a → A + C= + CTRL.
  - `test_alt_b_backlight`: alt+b → `toggleBacklight` true, matrix empty, menuChar 0.
  - `test_alt_other_key_nothing`: alt+a → matrix empty, menuChar 0.
  - `test_fire_key_space`: `setFireKey(' ')`, press space → `fire == 1`, release → `fire == 0`, matrix never has space.
  - `test_fire_key_not_in_matrix`: fire key space held + cursor-free letter a pressed → matrix has A only, fire 1.
  - `test_fire_key_off_space_types`: `setFireKey(0)`, space → in matrix, menuChar `' '`.
- [ ] **Step 2: FAIL** → **Step 3: implement** → **Step 4: PASS** (`pio test -e native`)
- [ ] **Step 5: Commit** `"EventKeyboard: Alt layer, sticky C=/CTRL, fire key"`

---

### Task 5: EventKeyboard – typing rollover, overflow, releaseAll

**Files:** Modify `src/tdeck/logic/EventKeyboard.h/.cpp`, `test/test_logic_eventkb/test_main.cpp`

Rules (spec "Overlapping keys"): when a new C64 key is pressed, every older held C64 key that
was pressed less than `ROLLOVER_MS` before is hidden from now on (until its T-Deck key is pressed
again); older keys held `ROLLOVER_MS` or longer stay. Physical shift and armed modifiers are
never hidden. Event `0x7F` → `resync = true` and `releaseAll()`. `releaseAll()`: matrix empty,
sticky disarmed, every key currently remembered as held is ignored until pressed again
(releases ignored), fire released (`fire = 0` on the next event if it was held – or report via
the return value of the next `onEvent`; builder's choice, test it).

- [ ] **Step 1: Failing tests**
  - `test_typing_rollover_hides_older`: a@0, b@60 (a still held) → matrix@100 only B; release b@120 → matrix@200 empty (a stays hidden although held).
  - `test_long_holds_accumulate`: a@0, b@200, c@400 → matrix@500 has A, B, C.
  - `test_mixed_hold_then_tap`: a@0 (held), b@300, c@350 → matrix@400 has A and C, not B.
  - `test_rollover_keeps_physical_shift`: lshift@0, a@10 → shift stays with A.
  - `test_overflow_resync`: a held, event 0x7F → `resync` true, matrix empty; following press event of a (as sent by the keyboard after 0x07) → A again.
  - `test_release_all_clears_and_ignores_held`: a held, alt+c armed, `releaseAll()` → matrix empty; release a → nothing; press b → B without C=.
- [ ] **Step 2: FAIL** → **Step 3: implement** → **Step 4: PASS** (`pio test -e native`)
- [ ] **Step 5: Commit** `"EventKeyboard: typing rollover, overflow resync, release all"`

---

### Task 6: TDeckKB integration

**Files:** Modify `src/keyboard/TDeckKB.h`, `src/keyboard/TDeckKB.cpp`, `src/tdeck/TDeckMenu.cpp:60`

**Interfaces:**
- Consumes: `EventKeyboard` (tasks 3–5), `scanFullMatrix`/`matrixAddKey`/`matrixAddModifiers`, `TrackballJoystick::keyFireHold`
- Produces: `bool TDeckKB::getKeyMatrix(uint8_t rows[8]) override` (true only in event mode); `void TDeckKB::setFireHoldHandler(std::function<void(bool)>)`; `bool TDeckKB::eventMode() const`.

Requirements:
- `init()`: after `present`, write `0x08`, `requestFrom(KB_ADDR, 2)`; `C3` and version ≥ 1 →
  `eventMode = true`, write `0x07`; log "T-Keyboard firmware: event mode" or "original keyboard
  firmware".
- `pollTask` in event mode: every 5 ms read 1 byte; non-zero → `EventKeyboard::onEvent` under
  `mux`; apply actions outside `mux`: `menuChar` store; `restore` → `ExtCmd::RESTORE` like
  `press()`; `toggleBacklight` → `0x01 0` or `0x01 <last duty, default 127>` (I2C in this task
  only); `resync` → write `0x07`; `fire` → fire-hold handler. Old firmware: unchanged code path.
- `scanKeyboard()` in event mode: tick `latch` (menu-injected keys), build rows =
  `EventKeyboard::matrix(now)` + latch key (`matrixAddKey`) + latch modifiers
  (`matrixAddModifiers`), publish lock-free as two `std::atomic<uint32_t>`; `getKeyMatrix()`
  loads them. `pending`/`KeyLatch` character path is not used for typed keys in event mode.
- `releaseAll()` also calls `EventKeyboard::releaseAll()` and releases a held fire.
- `TDeckMenu.cpp`: `kb->setFireHoldHandler([joy](bool d) { joy->keyFireHold(d); });`

- [ ] **Step 1: Implement**
- [ ] **Step 2: Build** `pio run -e tdeck` → SUCCESS; `pio test -e native` → all PASS
- [ ] **Step 3: Commit** `"TDeckKB: use T-Keyboard event mode when available"`

---

### Task 7: Documentation

**Files:** Modify `README.md`, `docs/TDECK.md`, `CHANGELOG.md`, `../t-64.wiki/Usage.md` (separate repo `~/t-64.wiki`, branch `master`, remotes `origin` + `nas`)

- Correct "Alt + key gives the symbols" → "Sym + key gives the digits and symbols printed on the keys".
- New section "With the T-Keyboard firmware" (link https://github.com/steitec/t-keyboard): keys
  held for real, several keys at once, table of the Alt layer (Alt+1…8 = F1–F8 on W E R S D F Z X,
  Alt+Q RUN/STOP, Alt+Shift+Q Shift+RUN/STOP, Alt+Backspace RESTORE, Alt+C C= sticky, Alt+K CTRL
  sticky, Alt+B keyboard light), fire key held while pressed.
- README "known limitations": the ~50 ms note applies only to the original keyboard firmware.
- CHANGELOG: new "Unreleased" entry.
- Check: search for the AI assistant's name and co-author lines → no hits.
- [ ] **Step 1: Edit** → **Step 2: Commit** `"Docs: T-Keyboard event mode, Alt layer; Sym gives symbols"` (wiki: own commit)

---

### Task 8: On the device (with the user, once the keyboard runs T-Keyboard)

- [ ] T-Keyboard detected (log); typing in BASIC fast without lost characters (tune `ROLLOVER_MS`).
- [ ] Alt layer: F1–F8, RUN/STOP, Shift+RUN/STOP, RESTORE, sticky C= (C= + Shift switches charset), CTRL + sym digits (colours).
- [ ] A game with keyboard control holding two keys; fire key held.
- [ ] Menu open/close while holding keys: nothing stuck.
- [ ] Original keyboard firmware: everything as before.
