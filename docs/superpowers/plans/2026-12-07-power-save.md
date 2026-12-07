# Power Save After Inactivity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** After a set time without input the T-Deck pauses the game, turns display and keyboard light off and
slows the CPU; a trackball click wakes it and the game continues.

**Architecture:** Pure timing/setting logic in `src/tdeck/logic` (host-tested). Keyboard and trackball tasks
record the time of their last input. `TDeckMenu` (core 0, the same task that refreshes the display) checks the
timer in `loop()` and in each menu input loop and runs a blocking `sleepIfIdle()`. Display sleep is a new
`DisplayDriver` hook, implemented for the T-Deck's ST7789; the keyboard light is switched inside the keyboard's
own poll task so all I2C stays in one task.

**Tech Stack:** C++17, Arduino-ESP32 (pioarduino), FreeRTOS, PlatformIO, Unity host tests.

**Spec:** `docs/superpowers/specs/2026-12-07-power-save-design.md`

## Global Constraints

- Setting values: off / 1 / 5 / 10 min; default 5 min; NVS key `"sleep"` (uint8, minutes, 0 = off).
- Inactivity = no key, no trackball movement, no trackball click.
- Asleep: emulation halted, backlight off, ST7789 SLPIN (`0x10`), keyboard light off (T-Keyboard firmware
  only), CPU 80 MHz. Awake: 240 MHz, SLPOUT (`0x11`) + 120 ms, backlight on, keyboard light only if it was on.
- Wake only by trackball click; the waking click (and a long press that would open the menu) is swallowed.
- Only T-Deck code (`BOARD_T_DECK` / `USE_TDECK_KEYBOARD`) changes behaviour; other boards/drivers unchanged.
- No "Claude"/"Co-authored-by" in commits.
- Build: `~/.platformio/penv/bin/pio run -e tdeck`; tests: `~/.platformio/penv/bin/pio test -e native`.

## Review Focus

- `millis()` wraparound (49 days): idle time must be computed as `uint32_t` difference → test in Task 1.
- Just after waking the last input can be older than the timeout → the T-Deck must not fall asleep again at
  once: wake time counts as activity → test in Task 1 (`latestActivity`).
- Click held through wake turns into fire or a menu selection / long press opens the menu → Task 4 resets
  `ClickDetector` with the button state, drops nav pulses, menu chars and `takeMenuRequest()`; device check.
- Setting "off" must never sleep, also with an old/unknown NVS value (e.g. 7) → test in Task 1 (`nextSleepMinutes`
  restarts at off, `sleepDue(...,0)` false).
- Keyboard light turned on with Alt+B while awake must come back after waking, and stay off if it was off →
  Task 3 logic + device check with T-Keyboard firmware.

---

### Task 1: Sleep logic (pure, host-tested)

**Files:**
- Create: `src/tdeck/logic/IdleTimer.h` (header-only)
- Modify: `src/tdeck/logic/MenuModel.h`, `src/tdeck/logic/MenuModel.cpp`
- Test: `test/test_logic_idle/test_idle.cpp`, `test/test_logic_menu/*.cpp`

**Interfaces:**
- Produces:
  - `bool sleepDue(uint32_t nowMs, uint32_t lastActivityMs, uint8_t minutes)` – false if `minutes == 0`, else
    `(uint32_t)(nowMs - lastActivityMs) >= minutes * 60000u`.
  - `uint32_t latestActivity(uint32_t nowMs, uint32_t a, uint32_t b, uint32_t c)` – the one with the smallest
    `(uint32_t)(nowMs - x)`.
  - `MenuItem::SleepAfter` (enum, placed after `FireKey`; `menuItems()` lists it after `FireKey`).
  - `uint8_t nextSleepMinutes(uint8_t m, int dir)` – cycle 0 → 1 → 5 → 10 → 0, dir −1 backwards; unknown → as
    `nextFireKey` (restart at off, then step).
  - `const char *sleepLabel(uint8_t m)` – `"off"`, `"1 min"`, `"5 min"`, `"10 min"`.

- [ ] **Step 1: Write failing tests** in `test/test_logic_idle/test_idle.cpp`:
  `test_off_never_sleeps` (`sleepDue(10'000'000, 0, 0)` false); `test_due_at_timeout` (`sleepDue(60000, 0, 1)`
  true, `sleepDue(59999, 0, 1)` false, `sleepDue(300000, 0, 5)` true); `test_wraparound`
  (`sleepDue(1000, 0xFFFFFFFFu - 58000, 1)` false, `sleepDue(2000, 0xFFFFFFFFu - 58000, 1)` true);
  `test_latest_activity` (`latestActivity(1000, 100, 900, 500) == 900`; across wrap
  `latestActivity(10, 0xFFFFFFF0u, 5, 0) == 5`).
  In `test/test_logic_menu`: `test_sleep_after_in_menu` (present, directly after `FireKey`);
  `test_sleep_minutes_cycle` (0→1→5→10→0 with dir 1; 0→10, 1→0 with dir −1; `nextSleepMinutes(7, 1) == 1`);
  `test_sleep_labels` (`"off"`, `"1 min"`, `"5 min"`, `"10 min"` via `TEST_ASSERT_EQUAL_STRING`).
- [ ] **Step 2: Run** `pio test -e native -f test_logic_idle -f test_logic_menu` → FAIL (missing symbols).
- [ ] **Step 3: Implement** the interfaces above.
- [ ] **Step 4: Run** `pio test -e native` → all PASS.
- [ ] **Step 5: Commit** `Power save: idle timer and sleep setting logic`.

### Task 2: Setting, menu item, activity sources

**Files:**
- Modify: `src/tdeck/Settings.h`, `src/tdeck/Settings.cpp`, `src/tdeck/TDeckMenu.cpp`,
  `src/joystick/TrackballJoystick.h/.cpp`, `src/keyboard/TDeckKB.h/.cpp`

**Interfaces:**
- Consumes: Task 1 (`MenuItem::SleepAfter`, `nextSleepMinutes`, `sleepLabel`).
- Produces:
  - `Settings::sleepMin` (`uint8_t`, default 5), loaded/saved under NVS key `"sleep"`.
  - `uint32_t TrackballJoystick::lastActivityMs() const` – `millis()` of the last pulse or button change
    (atomic, set in `pollTask`, initialised to `millis()` in `init()`).
  - `uint32_t TDeckKB::lastActivityMs() const` – `millis()` of the last key byte (stock) or event (T-Keyboard)
    in `pollTask`, initialised in `init()`.
- [ ] **Step 1:** Add `sleepMin` to `Settings` + load/save.
- [ ] **Step 2:** Menu: `itemText` → `"Sleep after:     < %s >"` with `sleepLabel` (align with the other
  `< >` rows); left/right and click call `nextSleepMinutes(dir/1)`, set `settingsChanged`, as `FireKey` does.
- [ ] **Step 3:** Add `lastActivityMs()` to trackball and keyboard as specified.
- [ ] **Step 4:** `pio run -e tdeck` → SUCCESS; `pio test -e native` → PASS.
- [ ] **Step 5: Commit** `Power save: "Sleep after" setting and input timestamps`.

### Task 3: Display sleep and keyboard light hooks

**Files:**
- Modify: `src/display/DisplayDriver.h`, `src/display/ST7789VSerial.h/.cpp`, `src/keyboard/TDeckKB.h/.cpp`

**Interfaces:**
- Produces:
  - `virtual void DisplayDriver::setSleep(bool asleep) {}` (default no-op, other displays unchanged).
  - `ST7789VSerial::setSleep(bool)` under `BOARD_T_DECK`: asleep → `Set_Backlight(0)`, `LCD_WriteCommand(0x10)`,
    5 ms; awake → `LCD_WriteCommand(0x11)`, 120 ms, `Set_Backlight(100)`. Display RAM is kept, no redraw needed.
  - `void TDeckKB::setSleeping(bool asleep)` – stores an atomic request; `pollTask` (event mode only) applies it:
    asleep and `backlightOn` → `writeCmd(0x01, 0)`; awake and `backlightOn` → `writeCmd(0x01, 127)`.
    `backlightOn` itself is not changed. Stock firmware: no-op. While asleep `toggleBacklight()` only flips
    `backlightOn` without writing.
- [ ] **Step 1:** Implement the three items.
- [ ] **Step 2:** `pio run -e tdeck` → SUCCESS.
- [ ] **Step 3: Commit** `Power save: display sleep and keyboard light hooks`.

### Task 4: sleepIfIdle() in the menu and game loop

**Files:**
- Modify: `src/tdeck/TDeckMenu.h`, `src/tdeck/TDeckMenu.cpp`

**Interfaces:**
- Consumes: Tasks 1–3.
- Produces: `bool TDeckMenu::sleepIfIdle(bool inMenu)` (true = it slept; caller redraws), member
  `uint32_t wokeAtMs` (set at init and after each wake).
- [ ] **Step 1:** Implement `sleepIfIdle`: idle =
  `sleepDue(millis(), latestActivity(now, kb->lastActivityMs(), tb->lastActivityMs(), wokeAtMs), settings.sleepMin)`.
  Sleep sequence: `if (!inMenu) halt();` → `cpu->vic.display->setSleep(true)` → `kb->setSleeping(true)` →
  `setCpuFrequencyMhz(80)` → loop `while (!tb->buttonDown())` with `vTaskDelay(50 ms)` + `feedWDT()`.
  Wake: `setCpuFrequencyMhz(240)` → `display->setSleep(false)` → `kb->setSleeping(false)` → wait for release
  (10 ms steps, `feedWDT()`) → `wokeAtMs = millis()` → drop input: `click.reset(tb->buttonDown())`, `nav()`,
  `kb->takeMenuChar()`, `tb->takeMenuRequest()`, `kb->releaseAll()` → `if (!inMenu) resume();`.
- [ ] **Step 2:** Call it: in `loop()` after the menu request check (`sleepIfIdle(false)`); in the four menu input
  loops (`pickGame`, the attach-error wait, `pickSpecialKey`, `runInGameMenu`) right after `vTaskDelay(20)`:
  `if (sleepIfIdle(true)) redraw = true;` (attach-error wait: just continue waiting).
- [ ] **Step 3:** `pio run -e tdeck` → SUCCESS; `pio test -e native` → PASS.
- [ ] **Step 4: Device check** (flash app to slot 2, `0x6A0000`), with "Sleep after" = 1 min:
  in a game: after 1 min dark, sound silent; click → game continues at the same spot, no shot fired;
  in the menu: sleeps, click wakes, menu shown, nothing selected; long press to wake does not open the menu;
  activity (keys/trackball) every < 1 min keeps it awake; "off" never sleeps; setting survives a restart.
  With T-Keyboard firmware: light on (Alt+B) → off asleep → on after wake; light off stays off.
- [ ] **Step 5: Commit** `Power save: sleep after inactivity, click wakes`.

### Task 5: Docs

**Files:** `CHANGELOG.md` (Unreleased), `README.md` (menu line), `docs/TDECK.md` (menu list).
- [ ] **Step 1:** Changelog entry: menu item "Sleep after" (off/1/5/10 min, default 5): display, keyboard light
  (T-Keyboard firmware) off, game paused; a trackball click wakes, the game continues. Add the item to the
  README/TDECK menu lists.
- [ ] **Step 2: Commit** `Docs: power save`.
