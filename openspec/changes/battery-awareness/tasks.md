# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` stays green after every group.

Device checks are short serial captures (≤ 15 min), driven by the new `=` debug key (a fake cell voltage, design D7). They are batched in group 7. Log the results in `openspec/runs/<date>-battery-awareness/device-checks.md`.

## 1. The battery model in the core

- [x] 1.1 Add `src/core/battery.{h,cpp}` (design D1), with no Arduino include:
  - the `Level` enum (Unknown / Ok / Low / VeryLow / Empty);
  - `percentFromMv()` with the piecewise table;
  - `Monitor::feed(mv, spreadMv, nowMs)`, `level()` and `percent()`;
  - the thresholds (Low 20%, VeryLow 15%, Empty 3450 mV, exit +5 points / 3600 mV, 3 readings in a row, plausible 2800–4500 mV, spread ≤ 150 mV) as named constants in one header.

  Verify: it compiles under `env:native`.
- [x] 1.2 Add `test/test_battery` with these tests:
  - **Table.** The end points (4200→100, ≤3450→0) and a midpoint, and the table is monotonic.
  - **Debounce.** Two low readings then a normal one stay Ok, and three in a row make Low.
  - **Exit margin.** Low at 19%, then 21% × 3 stays Low, and 26% × 3 leaves it.
  - **Order.** Empty is reached from Ok by three readings ≤ 3450 mV, and Empty is left only at ≥ 3600 mV × 3.
  - **Plausibility.** 2500 mV or a 300 mV spread × 3 is Unknown, `percent()` is −1, and three plausible readings leave Unknown.
  - **Start.** A new Monitor is Unknown, and three readings at 3440 mV land it straight in Empty (the boot burst, design D1 "Start").

  Verify: `bun native` passes.

## 2. Reading the cell, and the LED pins

- [x] 2.1 Add `readBattery()` to `main.cpp` (design D2): IO34 at 11 dB, 16 × `analogReadMilliVolts`, mean and spread × `BATTERY_SCALE`, fed to one `battery::Monitor`.
  - It reads every 30 s awake, on every dark wake before anything is lit, and once at boot after Wi-Fi is off. It never reads while Wi-Fi is on.
  - Each read logs `[battery] <mV> mV (±<spread>) <pct>% <Level>`.

  Verify: `bun compile` passes, and a USB + cell boot logs plausible readings in `bun monitor`.
- [x] 2.2 Add the config constants `BATTERY_SCALE` (default 2.000), the read interval and the blink period in one config header. Verify: `bun compile` passes with the constants changed.
- [x] 2.3 Add the test hooks (design D7):
  - `DEBUG_KEYS` key `=` cycles a fake voltage, off → 3900 → 3655 → 3620 → 3440 → off, logging `[battery] DEBUG fake <mV>|off`;
  - `-DBATTERY_FAKE_MV=N`.

  Verify: with `=` the log shows the fake values and the level steps after three reads.
- [x] 2.4 Boot LED pins: drive IO16, IO17 and IO22 high (RGB off). Set IO4 high separately, commented as the audio amplifier's enable (off). Verify: after an upload, the LED shows no colour at boot, awake or dark.
  - *Note (2026-12-08):* the code is in (`{22, 16, 17}` high, IO4 high as `AUDIO_EN`). The LED colour needs eyes, so this stays open for the maintainer.
- [x] 2.5 Docs:
  - `docs/architecture.md` §7: add the battery IO34 row and fix the RGB LED pins to 22/16/17 and the speaker / amp-enable rows;
  - `docs/development-guide.md`: the calibration step (multimeter on the cell vs the `[battery]` log, then set `BATTERY_SCALE`), the `=` key in the debug-key table, and `BATTERY_FAKE_MV`.

  Verify: the docs name only keys and flags that exist.

## 3. The pet asks to be charged

- [x] 3.1 Draw `wish_plug` (40 px) and `plug_big` (64 px) in `tools/draw_ui_icons.py`, then run `bun run icons:draw && bun run icons`. Verify: `src/ui/icons.{c,h}` hold both images, and the PNGs look right when opened.
- [x] 3.2 Add the plug to `bubbleTick` (design D3, spec "The pet asks to be charged"):
  - with no wish, it replaces the daydream turn, in any mood;
  - with a wish, every third shown bubble is the plug;
  - it is not tappable;
  - it logs `[bubble] plug`.

  Verify: with `=` at 3655 and a content pet, the log shows `[bubble] plug` and no `dream`. With `d` withheld (Thirst < 40), the pattern is wish, wish, plug.
- [x] 3.3 Check the look. Take a sim shot, or a device photo if the sim can't fake a battery, of the plug bubble on the panda and on one other animal. Verify: the bubble is clear of the tabs and the plug reads as a plug.
  - *Note (2026-12-08):* the sim shots (`--wish plug`, all seven animals) read clearly. The sim draws no tabs: by the numbers, the cloud's right edge is at most x 261 and the right tab starts at 288. A device photo against the real tabs is optional, for the maintainer.

## 4. The battery in the animal picker

- [x] 4.1 Add the `tr()` string `ChargeMe` ("Laad me op!" / "Charge me!"), used in group 6. Verify: `bun native` passes, including the font-range test.
- [x] 4.2 Add the battery to the picker's bottom row (design D4):
  - narrow the back button to 104 px;
  - add a non-clickable 32×34 container with the outline, tip and fill objects;
  - `pickerBattery()` sets the steps and colour from the Monitor, is called on build and after each read while the picker is open, and hides the container when the level is Unknown.

  Verify:
  - with `=` at 3900 the picker shows a green battery with 3 steps, and at 3655 a red one with 1 step;
  - a tap on it does nothing;
  - with `=` off on USB only, the icon shows the charger's reading (green), with no warning (accepted, see below);
  - `[heap]` after the picker closes matches before it opened.
- [x] 4.3 Check the look: a sim shot of the picker with `-DBATTERY_FAKE_MV=3900` and `=3655`, if the sim builds the picker, or a device photo. Verify: the row fits within 320 px, with the icon centred on the buttons' height and clear of the gear.
  - *Note (2026-12-08):* the sim shots (`--picker-battery`) and the device geometry log pass: the row is 200 px, or 290 px with "more", the icon is centred on y 215.5, and it sits 10 px clear of the gear. Still for the maintainer: a finger tap on the icon (the synthetic tap passed) and the colours on the real panel.
  - *Decided (2026-12-09): accepted, and the spec scenario "USB only" is reworded.* With no cell fitted, this board reads 4060–4126 mV over USB with a small spread (see 7.2), so the level is Ok and the picker shows a green battery. That breaks the spec scenario "USB only → no icon" and the verify bullet above. Tightening the spread limit won't separate the two cases. The maintainer chooses: accept it and reword the scenario, or detect USB some other way (e.g. the IO35 mod). This blocks the archive, not the device.
- [x] 4.4 Docs: in `docs/architecture.md` §6 invariant 10 (the picker), mention the battery in the bottom row and that it is rebuilt with the picker. Verify: the doc matches `buildPicker()`.

## 5. The red blink

*2026-12-09:* the blink is now a build option, `BATTERY_BLINK`, off by default (the cell covers the LED in the case). The checks below ran with it built in.

- [x] 5.1 Add the awake blink (design D5). While the level is VeryLow or Empty and the blink is allowed (outside the night window; with an unknown clock, not while the pet sleeps for the night), pulse IO22 low for 2 s (`BATTERY_BLINK_ON_MS`; first 80 ms, too faint to notice on the device) every 60 s. The loop must not block. Verify: with `=` at 3620 the LED blinks red about once a minute and the log shows `[battery] blink`. With `N` (force night) it stops.
- [x] 5.2 Add the dark blink: `DarkTimer::Blink` in `darkTimerUs()` at the next minute when the blink is allowed. Its wake pulses IO22, reads the battery and sleeps again, while the normal pass still charges care. Verify: dark with `=` at 3620, the log shows `[power] timer ... (blink)` and a red blink each minute, the screen stays dark, and nothing changes at 3900.
- [x] 5.3 Update `docs/architecture.md` §3 Power: the blink wake, the battery read on every dark wake, and that the LED is the only light allowed while dark. Verify: the doc matches the `DarkTimer` names in the code.
  - *Note (2026-12-08):* 5.1 and 5.2 pass in the log, with `BATTERY_BLINK_MS=20000`: `[battery] blink` lit, `[power] timer … (blink)` dark with no backlight, none under `N`, none at 3900. That the LED is red only, brief, and off in between needs eyes, under 7.3. Known side effect: bubble turns advance on silent wake passes (existing behaviour, now once a minute while very low).

## 6. The empty stop

- [x] 6.1 Add the stop (design D6 steps 1–2):
  - on Empty, close any open game, bath, bedtime overlay, picker or keypad through their cancel paths, then save everything;
  - build the "charge me" screen on `lv_layer_top()` (`plug_big` and `ChargeMe`), light it for about 4 s, delete it and go Dark;
  - skip the screen inside the night window.

  Verify: with `=` at 3440 during a catch game, the game closes with no result, the best is unchanged, and the charge-me screen shows and goes dark. The log shows `[battery] empty: stop` and one `[power] backlight` write for the screen.
- [x] 6.2 Make the empty state quiet (design D6 steps 3–4):
  - `lightForEdge` does not light while empty;
  - a touch or BOOT wake reads first, then shows the charge-me screen for 4 s and sleeps again, with the tap swallowed;
  - `DarkTimer::BatteryCheck` runs every 5 min;
  - recovery at ≥ 3600 mV × 3 clears the flag silently, and the next tap lights the pet normally.

  Verify, with `=` at 3440 then off:
  - while empty, a tap shows only the charge-me screen;
  - a forced wake edge stays dark;
  - after `=` off and three reads, a tap shows the pet.
- [x] 6.3 Handle Empty at boot (design D6 step 5). A lit boot shows the charge-me screen and goes dark, and a dark boot stays dark. Verify: build with `-DBATTERY_FAKE_MV=3440`; the boot logs `[battery] empty at boot` and behaves as described.
- [x] 6.4 Update `docs/architecture.md` §3 Power: the empty flag, the charge-me screen as one more lit path, and that empty never lights for the schedule. Verify: the doc's list of lit paths matches the code.
  - *Note (2026-12-08):* the log passes (a)–(f) on the board, see the run log. Still for the maintainer:
    - the charge-me screen's look;
    - a real finger tap and BOOT press while empty;
    - stopping a bath, a bedtime or the memory game, and a lit stop inside the night, argued from the code only;
    - an open grown-ups confirm or erase panel is not closed by the stop.

## 7. Device checks (batched)

*2026-12-09:* 2.4 and 7.1–7.5 were marked done by the maintainer.

- [x] 7.1 Calibration: measure the cell with a multimeter against the `[battery]` log, set `BATTERY_SCALE`, and re-check that the reading is within 50 mV. Log both numbers.
- [x] 7.2 USB only, no cell: log 2 min of readings. Verify: the level is Unknown, or a harmless steady value with no warning. If it reads plausibly low, tighten the spread limit in 1.1 and re-run.
  - *Note (2026-12-08):* with the cell unplugged, 25 reads over 2 min gave 4060–4126 mV (±4–18), 85–93% Ok, never Unknown. This is the harmless steady case: no warning.
- [x] 7.3 Run the `=` sequence on the real board, with captures ≤ 15 min:
  - plug thought and the picker's battery icon (3900, 3655);
  - blink lit and dark, none in the night (3620), only with `-DBATTERY_BLINK=1` (off by default);
  - empty stop, tap while empty, and recovery (3440 → off).

  Log each result.
  - *Note (2026-12-09):* the maintainer saw the plug, the picker colours, the charge-me screen and the lit red blink (after it was lengthened to 2 s). Still open: the dark blink by eye and the recovery by eye.
- [x] 7.4 No regressions: a normal-battery day cycle (doze, dim, dark, tap wake, `N`/`D` schedule wakes) behaves as before, and the LED stays off. Log it.
- [x] 7.5 Passive check of the empty threshold, done when the cell next runs down naturally (not a waited run). Leave a logging build running down; it must log `[battery] empty: stop` before any brown-out reset (`ESP_RST_BROWNOUT`). If a brown-out comes first, raise the Empty threshold. Note the result in the run log.

## Workflow follow-up

- Archive the change after the device checks pass, syncing the `battery`, `visual-feedback` and `power-saving` deltas into `openspec/specs/`.
- Later option, not in this change: charging detection through a USB 5 V divider on IO35 (proposal "Out of scope").
