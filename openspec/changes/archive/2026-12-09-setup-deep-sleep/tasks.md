# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` stays green after every group. Serial checks are short captures (≤ 15 min). Log them in `openspec/runs/2026-12-09-setup-deep-sleep/device-checks.md`. Group 1 goes first on purpose: its measurement decides whether deep sleep is enough for the gift box, before the rest is built.

## 1. Deep sleep in setup mode, and the measurement

- [x] 1.1 Add `deepSleep(const char* why)` to `src/setup/setup_mode.cpp` (design D2, D3). It never returns:
  - Stop the server, DNS and AP, then `WiFi.mode(WIFI_OFF)`.
  - Backlight 0, then panel sleep through a new `setupmode::Hooks` entry (main passes `display::sleep`).
  - Hold GPIO21 low, 22/16/17 high and GPIO4 high (`gpio_hold_en` + `gpio_deep_sleep_hold_en()`).
  - Arm ext0 on GPIO0 (low) with `rtc_gpio_pullup_en`. Arm ext1 on GPIO36: `ALL_LOW` when it reads high at entry, `ANY_HIGH` when it reads low.
  - Log `[setup] deep sleep (<why>): touch armed|on release`, `Serial.flush()`, then `esp_deep_sleep_start()`.

  Add a temporary DEBUG_KEYS key `S` that calls `deepSleep("debug")`.

  Verify: `bun compile` succeeds.
- [x] 1.2 At the top of `setup()` in main, release the deep-sleep pad holds (`gpio_deep_sleep_hold_dis()`, `gpio_hold_dis` on 21/22/16/17/4) before the pins are driven.

  In setup mode, log the wake once, after the reset-reason line: `[setup] woke from deep sleep (touch|boot|touch released)`. Use `esp_sleep_get_wakeup_cause()` and the ext1 mode that was armed.

  Verify: `bun compile` succeeds, and a normal (non-deep-sleep) boot logs no wake line.
- [x] 1.3 Device spike, a serial capture of a few minutes on a dev build with DEBUG_KEYS and settings erased (`bun erase`):
  - **Asleep.** `S` on the language screen: the screen goes off and the setup network disappears from a phone's Wi-Fi list. In a dark room, the backlight and LED show no glow.
  - **Tap.** A tap wakes it: reset reason 8, `woke from deep sleep (touch)`, language screen.
  - **BOOT.** `S`, then a BOOT press wakes it into a **normal** boot (reason 8, not download mode). Try both the physical button and `serial:capture --boot "t:0.3"`. If it lands in download mode, stop here and follow the design's risk note (drop BOOT as a deep-sleep wake source, update the spec) before going on.
  - **Pressure.** Hold a finger on the screen, send `S`, keep holding 30 s: no wake. Lift: it wakes with `(touch released)`.

  Log all of it in the run file.

  > **Note (2026-12-09):** the BOOT wake passes (DTR-driven `--boot`: reason 8, `(boot)`, normal boot, not download mode), and so do `S` from the language screen and from the open portal. Still open, for the maintainer: tap wake, physical BOOT, pressure, dark-room glow, network gone. See `openspec/runs/2026-12-09-setup-deep-sleep/device-checks.md`.
- [x] 1.4 Measure the board current, asleep and awake, and log it in the run file with the method used:
  - **Method A (preferred):** a multimeter in series with the cell lead, mA range then µA if it reads under 2 mA. USB unplugged, cell full.
  - **Method B:** a USB-C power meter with the cell unplugged (board-only draw; resolution is often 1 mA).

  Note three numbers: setup mode awake and lit, setup mode dimmed, and deep sleep. Work out the days on 1200 mAh. Decide:
  - ≤ 2 mA: fine.
  - 2–3 mA: fine if the cell is charged full right before wrapping.
  - More than 3 mA: deep sleep alone will not last. Tell the maintainer to unplug the cell before wrapping, and look for the draw (pin holds, LED, panel sleep) before group 2.

  Record the decision in the run file.
- [x] 1.5 Update `docs/architecture.md`:
  - §3 "Power": the pet uses light sleep only; setup mode deep-sleeps, with D2's order and the fresh-boot wake.
  - §7 pinout: a "Wake sources (deep sleep, setup mode)" row (GPIO0 ext0 low, GPIO36 ext1 all-low / any-high) and the pad holds.

  Verify: the doc no longer says "never deep sleep" without naming setup mode as the exception.

## 2. The rules in the core

- [x] 2.1 In `src/core/setup_rules.{h,cpp}` (design D5):
  - `BootAct::Sleep`: a release before `BOOT_HINT_MS` with no hint returns it.
  - `BootHold` gets a `wake` flag and `wakeAt`. Add `bootHoldMarkWake(h, now)`, which applies to the press that is down, or to one starting within `BOOT_WAKE_GRACE_MS` = 150. A `wake` press returns `None` on a short release but still gives `Hint`, `Settings` and `Erase`. The flag clears at that release, or when no press starts within the grace.

  Verify: it compiles under `env:native`.
- [x] 2.2 In `setup_rules` (design D4): `SETUP_DIM_MS` (2 min), `SETUP_SLEEP_MS` (5 min, `#ifndef` so `-D` overrides) and `setupIdle(now, lastActivity, lastPhone, busy, firstTime)` returning `Awake` / `Dim` / `Sleep`. Wrap-safe.

  Verify: it compiles under `env:native`.
- [x] 2.3 In `test/test_setup`:
  - Update the existing short-press assertion: a 2.5 s release now gives `Sleep`.
  - Add:
    - a 50 ms press gives `Sleep`;
    - a 4 s hold still gives `Hint` then `Settings`, and 10 s gives `Erase`;
    - a marked press gives `None` at 1 s and `Hint` + `Settings` at 4 s;
    - a mark with a press starting 100 ms later is honoured, and one with no press for 200 ms is dropped (the next short press gives `Sleep`);
    - `setupIdle`: `Dim` at 2 min, `Sleep` at 5 min for first-time, never `Sleep` for settings mode or while busy;
    - a phone that left 1 min ago defers `Sleep` to 5 min after it left;
    - a phone joined does not stop `Dim`;
    - the wrap across `millis()` overflow.

  Verify: `bun native` passes.

## 3. Setup mode sleeps by itself and on BOOT

- [x] 3.1 In `src/setup/grownups.{h,cpp}`:
  - `Hooks` gets `void (*sleep)()`.
  - `poll` handles `BootAct::Sleep`: nothing while the settings confirm or erase screen is open, else `hooks.sleep` (or log `[boot] short press: no sleep hook`).
  - Add `markWakePress()`, which calls `bootHoldMarkWake` with `millis()`.
  - `begin()` calls it when GPIO0 is low at start.
  - The pet passes `nullptr` for now (group 4 wires it).

  Verify: `bun compile` succeeds.
- [x] 3.2 In `setup_mode.cpp`:
  - `housekeeping()` uses `setupIdle` for the dim and for the first-time sleep (`deepSleep("idle")`, logged `[setup] idle N s: deep sleep` with the real limit).
  - `pollStations()` refreshes `s_lastPhone` while a station is joined.
  - `busy` = `s_phase == Phase::Checking || s_saveAt`.
  - Setup mode's `grownups::begin` gets a sleep hook that logs `[setup] BOOT: deep sleep` and calls `deepSleep("boot")` unless busy.
  - The DEBUG_KEYS `i` key also sets the setup sleep to 60 s. Remove the temporary `S` key, or keep it and document it.
  - The settings-mode 10 min timeout stays as it is.

  Verify: `bun compile` succeeds and `bun native` passes.
- [x] 3.3 Serial capture on the dev build (settings erased):
  - `i` on the language screen: the deep sleep comes 60 s after the last touch, before the 2 min dim (`[setup] idle ... : deep sleep`, with the log naming the real limit).
  - A short `--boot "t:0.3"` on a lit setup screen gives `[setup] BOOT: deep sleep`, and a tap wakes it.
  - Wake by BOOT and release after 1 s: it stays awake (the waking press does not re-sleep).
  - A 4 s BOOT hold in setup mode still shows the hint and does nothing on release.
  - With a phone joined to the setup network and `i`: no sleep for 3 min. After the phone leaves, it sleeps 60 s later.

  Log it in the run file.

  > **Note (2026-12-09):** passes except the phone check (`cap3-idle-boot.log`): `i` → `idle 60 s: deep sleep`; a 1 s BOOT wake stays awake; a short BOOT on a lit screen → `BOOT: deep sleep`; a 4 s hold (waking or not) → hint, nothing on release. Still open, for the maintainer: a tap wakes it; a phone joined + `i` keeps it awake 3 min, then it sleeps 60 s after the phone leaves. Also changed during apply: a touch is activity only when it starts (design D4 note), so pressure in a box no longer keeps setup awake.
- [x] 3.4 Update `docs/development-guide.md`: the `i` key's new meaning, `-DSETUP_SLEEP_MS=N`, and the `S` key if kept. Update `docs/architecture.md` §12 (setup mode): the idle sleep, the phone guard, and BOOT short press = deep sleep.

  Verify: each documented key and flag exists in the code.

## 4. The pet goes dark on a short BOOT press

- [x] 4.1 In `src/main.cpp` (design D6):
  - Rename `BattStop` to `DarkStop`, with a reason (`Empty`, `Boot`). Step 1, Close, is shared. Step 2 forces Dark with `s_idle.startDark()` and sets `s_chargeMeDue` only for `Empty`.
  - Add `sleepFromBoot()`, which latches `DarkStop::Close` with `Boot` when the screen is lit and no stop is pending, and logs `[boot] short press: sleep`.
  - Pass it as the pet's `grownups::Hooks::sleep`.
  - The dark entry logs `[power] dark (boot)` for this reason.

  Verify: `bun compile` succeeds and `bun native` passes.
- [x] 4.2 In `powerDarkPoint`, call `grownups::markWakePress()` on `DarkWake::Boot` right after `darkSleep()` returns, before the empty-battery early return.

  Verify: `bun compile` succeeds.
- [x] 4.3 Serial capture on a dev build with a completed setup (a hatched pet):
  - `--boot "t:0.3"` while lit gives `[boot] short press: sleep`, then a save and `[power] dark (boot)`, and the light sleep starts.
  - A tap wakes it as usual.
  - `--boot "t:1.0"` from dark wakes it, and the screen stays lit after the release.
  - During a game (start one with the debug keys), a short BOOT closes it without a result and goes dark.
  - A 4 s hold still opens the settings confirm.
  - A short BOOT while the settings confirm is open does nothing.

  Log it in the run file.

  > **Note (2026-12-09):** passes except the tap (`cap4-pet-boot.log`, `cap5-hatch.log`): a short BOOT while lit → `short press: sleep`, `dark (boot)`, save; a 1 s BOOT wake stays lit; a short BOOT in a catch game → `catch closed by the boot stop ... (unchanged)`, dark; a 4 s hold → settings confirm; a short BOOT with the confirm open → nothing. Still open, for the maintainer: a tap wakes it as usual, and the physical button. Also added during apply: `grownups::forgetPress()` after the charge-me hold, so a BOOT wake while empty leaves no stale held press (it would read as a minutes-long hold → Erase at the next wake).
- [x] 4.4 Update `docs/architecture.md` §3 "Power":
  - The dark stop now has two reasons (empty, BOOT).
  - The BOOT short press is "sleep now".
  - The waking press is marked so its release does not re-sleep.

  Verify: the doc's empty-stop description still matches the renamed code.

## 5. The gift flash

- [x] 5.1 Full check on the gift build:
  - `bun erase`, then `bun upload:gift`.
  - Leave it on the language screen untouched with the cell fitted and USB unplugged: dim at 2 min, dark at 5 min, and the setup network gone from a phone's list.
  - Tap: it boots into the language screen.
  - Press BOOT briefly: it sleeps at once.

  Log it in the run file, with the measured sleep current and the wrapping advice from 1.4.

## Workflow follow-up

- Archive the change after the device checks pass, syncing the delta specs into `openspec/specs/power-saving` and `openspec/specs/device-setup`.
