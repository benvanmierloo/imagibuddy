# Design

## Context

The motivation is in proposal.md. These hardware facts come from the LCDwiki schematic "2.8-inch ESP32-32E display module" (E32R28T/E32N28T), checked 2026-12-08:

- **Battery sense.** BAT+ goes through R2 100k / R3 100k to `BAT_ADC` = **IO34** (ADC1_CH6, input only), with 100 nF to GND. The pin sees half the cell voltage: 1.5–2.1 V for 3.0–4.2 V, which is the ESP32 ADC's accurate range at 11 dB attenuation. The divider draws about 21 µA all the time.
- **Charger and power path.** The TP4054 has R_PROG 3.3k, so it charges at about 300 mA. Its CHRG pin and USB +5 V reach no GPIO. A P-FET (SL2305) switches the system between USB and BAT+. With USB present the cell only charges and carries no load, so the reading is the charger's voltage.
- **RGB LED.** It is common anode and lights when the pin is low, through 1k: red **IO22**, green IO16, blue IO17. **IO4** is `AUDIO_EN` (low enables the amplifier). Boot currently drives {4, 16, 17} high, so IO22 floats.
- **Power runtime** (`docs/architecture.md` §3 Power). The device uses light sleep only, never deep sleep. One dark point at the top of `loop()`. Timer wakes come from `darkTimerUs()` (a `DarkTimer` reason each), and every wake runs one pass that charges care, then refreshes the flags. Lit wakes come from `lightForEdge` / `leaveDark` / `wakeRoom`. Rule logic stays in the hardware-free core (`bun native`).
- **Thought bubble.** `bubbleTick()` in `main.cpp` picks a wish (`Pet::wish()`) or a daydream: 3.8 s on, 12 s gap, 20 s for dreams. `anim::showThought(show, img, tappable)` shows any 40 px picture.
- **Animal picker.** `buildPicker()` builds the picker on `lv_layer_top()` on open, and it is deleted on close. Its bottom row is a flex row of back (120 px), more (80) and gear (44) buttons, 34 px high, with 10 px gaps: 264 of 320 px. The picker and its badges are its own (§6 invariant 10).

## Goals / Non-Goals

**Goals:**
- One pure battery model in core. Everything the specs decide (percent, levels, hysteresis, plausibility) is tested natively.
- Reuse the existing paths: the bubble slot, the dark timer, and the dark/lit wake paths. No new modal system and no new always-on objects.
- Keep "light sleep only" and "the backlight is lit in one place per path".

**Non-Goals:**
- Charging or full detection (needs the IO35 solder mod, see proposal).
- An accurate fuel gauge. The percentage is a voltage estimate, good to roughly ±10–15%.
- A battery in the room screens (the top bar is full). The picker is the one place it shows.

## Decisions

### D1. A pure `battery::Monitor` in `src/core/battery.{h,cpp}`

`Monitor::feed(mv, spreadMv, nowMs)` takes one averaged reading in cell millivolts, plus the min–max spread of its samples. `level()` returns `Unknown / Ok / Low / VeryLow / Empty`, and `percent()` returns 0–100, or −1 when Unknown.

- **Percent.** A piecewise-linear table over resting LiPo voltage, a starting point to tune on the device: 4200→100, 4100→90, 4000→78, 3900→64, 3800→48, 3750→38, 3700→27, 3650→17, 3600→10, 3500→3, 3450→0. The thresholds are expressed in percent, so retuning the table moves them together.
- **Levels.**
  - Low < 20%, VeryLow < 15%, Empty ≤ 3450 mV.
  - Entering a lower level needs **3 readings in a row** below its threshold.
  - Leaving one needs 3 readings in a row above **threshold + 5 points**. For Empty, that is ≥ 3600 mV.
  - The levels are ordered, so one call can move only one step down per qualifying run. Empty is checked first, so a sudden deep drop still reaches Empty.
- **Plausibility.** A reading outside 2800–4500 mV, or a spread over 150 mV within one burst, counts as an "unknown" reading. Three unknown readings in a row make the level Unknown, and three plausible readings leave it. Unknown never warns (spec "No battery means no warnings").
- **Start.** A new Monitor is Unknown. On leaving Unknown (three plausible readings in a row) it lands straight in the level the latest reading gives by the entry thresholds, with no step-by-step descent, because there is no earlier level to debounce against.

*Alternatives.* A coulomb counter in software is not possible: there is no current sense. An exponential average instead of runs-in-a-row: it lags just as much and is harder to reason about in tests.

### D2. Reading: when, and how

The hardware read lives in `main.cpp`, as a small `readBattery()`:

- `analogSetPinAttenuation(34, ADC_11db)`.
- 16 × `analogReadMilliVolts(34)`, which uses the chip's eFuse calibration. Their mean and spread are scaled by `BATTERY_SCALE` (default 2.000, set per board in config after the multimeter check).

When it reads:

- Every **30 s** while awake.
- On **every dark wake**, before anything is lit. This is the best reading: light-sleep load is tiny, so it is close to the resting voltage.
- At boot after Wi-Fi is off: a burst of three reads, so the level (Empty included) is known before the first lit frame.
- Never while Wi-Fi is on (boot sync, nightly check, setup or settings mode). ADC1 works with Wi-Fi, but radio bursts sag the cell.

Each read logs `[battery] 3712 mV (±8) 28% Low`.

*Alternative.* Reading only in the dark gives cleaner numbers, but a child playing for an hour would see no warning.

### D3. The plug thought takes bubble turns in `bubbleTick`

The plug is a third bubble kind next to wish and dream, under the same `allowed` gate. While `level ∈ {Low, VeryLow}`:

- With no wish, the plug replaces the daydream. It shows on the dream cadence regardless of mood, since a grumpy pet with a flat battery should still ask.
- With a wish, a counter makes every third shown bubble the plug.

`showThought(..., tappable=false)` is used, so the wish target stays hidden and the press falls through to the pet. The log line is `[bubble] plug`.

The art is a new `wish_plug` (40 px) in `tools/draw_ui_icons.py` (a plug with a small lightning bolt), regenerated with `bun run icons`. A 64 px `plug_big` serves the "charge me" screen. The icons are not hand-edited.

*Alternative.* A sleepy-pet pose: it would blur with the real sleep look, which power-saving reserves for real sleep.

### D4. The picker's battery: plain objects in the bottom row

`buildPicker()` adds a non-clickable 32×34 container at the end of the bottom row, after the gear. It is the row's height, so the flex row stays aligned. It holds three plain `lv_obj`s:

- a 26×14 rounded outline (2 px border, `theme::INK`);
- a 3×6 tip;
- a fill bar inside the outline. Its width is 0–4 steps of `percent`: ≥ 75 → 4, ≥ 50 → 3, ≥ 25 → 2, > 0 → 1. Its colour is green > 40%, orange 20–40%, red when Low or below.

The back button narrows from 120 to 104 px, so the row is 104 + 80 + 44 + 32 + 3 × 10 = 290 px. "terug" / "back" fits.

`pickerBattery()` sets the fill from the Monitor. It is called once from `buildPicker()` and again after each battery read while the picker is open. When the level is Unknown, the container is hidden. Everything is deleted with the picker, so the closed pet keeps no heap.

*Alternatives.* A drawn icon image (four images, or a recolour) costs art and flash for something three rects draw. A number ("64%") is too wide for the row and means little to a child. The grown-ups' settings confirm (the earlier plan) only grown-ups would ever see.

The one new string is `ChargeMe` ("Laad me op!" / "Charge me!"), within the existing font ranges.

### D5. The red blink: a loop pulse awake, a timer reason dark

*Revised 2026-12-09:* the blink is built only with `BATTERY_BLINK=1` (default 0). In the case the cell covers the LED on the back of the board, so nobody would see it. With it off, `battBlinkAllowed()` is always false: no pulse, and no `DarkTimer::Blink` wake. The pulse is 2 s (`BATTERY_BLINK_ON_MS`), because 80 ms was too faint.

The blink is allowed when `level ∈ {VeryLow, Empty}`, the time is outside the night window by the kept clock, and, if the clock is unknown, `!pet.nightSleeping()`.

- **Awake.** Every 60 s, IO22 goes low for 2 s (`BATTERY_BLINK_ON_MS`), timed off `millis()` in the loop and not blocking.
- **Dark.** `darkTimerUs()` offers a new `DarkTimer::Blink` at the next minute when the blink is allowed. The wake pass sees `why == Blink`: it pulses IO22 for 2 s (a blocking `delay` is fine, the panel is asleep), reads the battery, and sleeps. The normal pass still charges care, as for any timer wake.

All four LED pins are driven high at boot, IO22 included. IO4 is set separately, commented as "audio amp off". The pads keep their level through light sleep. The cost is one ~2 s wake a minute (the blink is 2 s: 80 ms was too faint on the device), only while very low and outside the night.

*Alternative.* Leaving the LED lit continuously while dark: at about 1–2 mA it drains a near-empty cell faster, and a steady light at night is worse.

### D6. Empty: a flag on the existing Dark path, not a new sleep

`s_battEmpty` is set when the Monitor reports Empty. The steps:

1. **Stop**, at the next loop top when lit. Close any open game, bath, bedtime overlay, picker or keypad through their existing cancel paths, which score and award nothing. Then save everything, as `enterDark` does.
2. **"Charge me" screen.** It is built on `lv_layer_top()` like the grown-ups' panels: the 64 px plug and `ChargeMe`, in theme colours. It is rendered and lit for about 4 s, then deleted, and the device goes Dark with `power::Idle` forced to Dark. Inside the night window step 2 is skipped (spec "Empty at night").
3. **While empty:**
   - `lightForEdge` does not light: the edge is applied in the dark.
   - A touch or BOOT wake reads the battery first. If it is still empty, it shows the charge-me screen for 4 s and goes dark again, and the tap is swallowed as today.
   - The dark timer also offers a `DarkTimer::BatteryCheck` every 5 min, so recovery is noticed without a tap.
4. **Recovery.** When the Monitor leaves Empty (≥ 3600 mV × 3), `s_battEmpty` clears silently. The next lit wake is the normal `leaveDark` and `wakeRoom`.
5. **Boot.** After the first battery read at boot, an Empty level goes straight to step 2 (lit boot) or stays dark (dark boot), the same as at runtime.

The backlight is still lit in one place per path. The charge-me screen is one more such path, with its own logged `[power] backlight N`.

*Alternative.* Deep sleep at empty: it would break the light-sleep-only invariant, add a boot path, and save little, because the cell's protection cuts it off soon anyway. Light sleep with no lit wakes is enough to stop brown-out loops.

### D7. Test hooks

The `DEBUG_KEYS` key `=` cycles a fake cell voltage (`B` is taken: it closes the picker): off → 3900 → 3655 → 3620 → 3440 → off. The fake overrides the ADC in `readBattery()`, so the levels, plug, picker icon, blink and empty stop can be checked in a short serial capture. `-DBATTERY_FAKE_MV=N` does the same at compile time for the simulator and for unattended runs. Native tests cover the table, the hysteresis, the debounce, the one-step-per-run ordering and plausibility.

## Risks / Trade-offs

- **[USB without a cell may read plausibly.]** The TP4054's no-battery output could average to a steady ~4.2 V, so the device would show "Battery 100%" on bench USB. → That is harmless, since it never warns. The device check (tasks) logs USB-only spreads and tightens the spread limit if needed. *Checked 2026-12-09:* this board reads 4060–4126 mV with a small spread over USB with no cell, so it reads Ok and the picker shows a green battery. The maintainer accepted that.
- **[Readings under load read low.]** A lit screen plus a busy CPU sags the cell, maybe 50–100 mV, so a child playing sees the plug a little early. → The 3-in-a-row rule and the +5 point exit stop flapping. Dark-wake readings correct it. The thresholds are tunable constants.
- **[Charging hides low.]** Plugging in lifts the reading past the exit margins within minutes, so the plug stops while the cell is still low. → That is acceptable and arguably right: the child did what was asked.
- **[The empty threshold vs the LDO.]** Under about 3.4 V the ME6217 can no longer hold 3.3 V. The ESP32 ADC uses its internal reference, so readings stay valid, but the margin before brown-out is small. → 3450 mV is checked on the device in the drain test. Raise it if a brown-out reset happens first.
- **[A blink wake each minute.]** It slightly shortens the last hours. → It only runs while very low and outside the night.

## Migration Plan

Firmware only, with no NVS change, because nothing new is persisted. Rollback means flashing the previous build.

## Open Questions

- Fine-tuning the percent table for this cell. It is done on the device with a logged drain run and needs no spec change.
