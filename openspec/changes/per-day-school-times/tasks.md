# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` stays green after every group. Device checks are short serial captures (≤ 15 min), batched in group 4. Log them in `openspec/runs/<date>-per-day-school-times/device-checks.md`.

This change touches `main.cpp` and `docs/architecture.md`, which `battery-awareness` is also editing. Start applying it only on a clean tree (battery stories committed), so the two changes never share a commit.

## 1. Per-day school windows in the core

- [x] 1.1 Give `care::Schedule` per-weekday times (design D1, D2):
  - Replace `schoolStartMin`/`schoolEndMin` with `[7]` arrays indexed by `wday`.
  - `defaultSchedule()` fills all seven days from `CARE_SCHOOL_START_MIN`/`END_MIN`.
  - `inSchool` uses `[wday]`.
  - `nextEdgeUtc` checks each day's own window (`end > start`) instead of the global `hasSchool`.
  - Update the comments in `care.h`.

  Verify: it compiles under `env:native`, and the existing `test_care` tests pass unchanged in behaviour.
- [x] 1.2 Add to `test/test_care`:
  - **Short Wednesday.** With Wed 08:30–12:00 and the other days 08:30–15:30: `inSchool` is true on Wednesday at 11:59 and false at 12:00 and 13:00, and true on Thursday at 13:00.
  - **Edges.** `nextEdgeUtc` from Wednesday 10:00 returns Wednesday 12:00, and from Thursday 10:00 returns Thursday 15:30.
  - **Catch-up.** Off from Wednesday 09:00 to 14:00 gives 3 h × 1/4 + 2 h (= 2 h 45 world time).
  - **Empty window.** A school day with start == end has no edge and is never in school.

  Verify: `bun native` passes.
- [x] 1.3 Update `main.cpp`:
  - The `SCHEDULE_FROM_BUILD` block copies the per-day arrays.
  - The `[care]` boot line logs each school day's window (for example `Mon 08:30-15:30 … Wed 08:30-12:00`).

  Verify: `bun compile` succeeds.

## 2. Stored values v2 and the v1 upgrade

- [x] 2.1 Change `setup_rules` (design D3, D4):
  - Freeze the current layout as `SetupValuesV1`, with `static_assert(sizeof == 280)`.
  - `SetupValues` gets `schoolStartMin[7]`/`schoolEndMin[7]`.
  - `emptyValues()` sets every day to UNSET.
  - Add `upgradeV1()`.
  - `schedule()` falls back per day.

  Verify: it compiles under `env:native`.
- [x] 2.2 Change `io/settings.cpp` (design D3):
  - `VERSION = 2`, with a new static assert on the v2 blob size.
  - `begin()` also accepts a 284 B v1 blob and converts it with `upgradeV1()`, keeping its flags and string-terminator hygiene. It logs `[setup] settings: v1 upgraded`.
  - Nothing is written at boot.

  Verify: `bun compile` succeeds.
- [x] 2.3 Add to `test/test_setup`:
  - **Upgrade.** A filled `SetupValuesV1` (name, Wi-Fi, tz, mask 0x3E, 08:15–15:45, bed/wake, one break) upgrades with every field equal and 08:15–15:45 on all seven days. UNSET start/end stays UNSET on all days.
  - **Per-day fallback.** Update the existing "end before start" test: Tuesday 15:00–08:00 and Wednesday 08:30–12:00 give Tuesday at the compiled times and Wednesday at 08:30–12:00.
  - **All unset.** Unset values equal `defaultSchedule()` on every day.

  Verify: `bun native` passes.

## 3. The setup page: one row per day

- [x] 3.1 Change `parseForm` in `setup_rules` (design D6). When `days` is sent, it reads `s0..s6`/`e0..e6` (by `wday`), and an empty or bad time becomes UNSET for that day. Drop `start`/`end`. Add to `test/test_setup`:
  - a form with per-day times round-trips into `SetupValues`;
  - a form without `days` leaves the current values as they were;
  - one bad day falls back alone.

  Verify: `bun native` passes.
- [x] 3.2 Change `portal.cpp`:
  - Replace `start`/`end` in `KEYS[]` with `s0..s6`, `e0..e6`.
  - `cfg.json` sends `"start"`/`"end"` as 7-element `"HH:MM"` arrays from the effective schedule.

  Verify: `bun compile` succeeds, and the `cfg.json` size log stays under 1024 B in the device check.
  *Note (apply): the reserve is now 1536 B. With a full scan list `cfg.json` can reach ~1.5 KB (~1.4 KB before this change). Host-verified only; the size check is open in `openspec/runs/2026-12-09-per-day-school-times/device-checks.md`.*
- [x] 3.3 Change `portal.html`:
  - Seven rows, Mon..Sun (the `DAYBIT` map): a tick box with the day name, then start and end `type="time"`.
  - An unticked row disables its inputs but keeps their values.
  - `DEF`, the load from `cfg.json` arrays and `formBody` (`days` + `s<bit>`/`e<bit>`) change to match, and any change sets `schedDirty`.
  - Remove the old single start/end row, and update the NL + EN strings (drop or reuse `start`/`end` as column headings).

  Verify: `bun compile` regenerates `portal_html.h`, and opening the page on a phone shows seven rows that switch language.
  *Note (apply): checked in desktop Chrome at 320/360 px only. The phone check is open in the run log.*
- [x] 3.4 Update `docs/architecture.md`:
  - The settings row becomes v2 (308 B), with the v1 upgrade and the downgrade caveat.
  - The `care::Schedule` description says per-weekday school times.

  Verify: the doc names no removed field.

## 4. On the device

- [ ] 4.1 **Upgrade without loss.** Flash a board that was set up on the old firmware (v1 blob). It boots straight to the pet, the log shows `settings: v1 upgraded`, and `[care]` shows the old window on every school day. Settings shows that window on every row.
- [ ] 4.2 **Wednesday half day.** In Settings, set Wednesday to end a few minutes from now (or use a `SEED`/`SCHEDULE_FROM_BUILD` build to shift the times) and save. The pet goes to school and comes home at Wednesday's own end. With the screen dark, the timer wake lands on that end. Reopening Settings shows Wednesday's times.
- [ ] 4.3 **Fresh setup.** Run `bun erase` then first-time setup without opening the optional section. `[care]` shows Mon–Fri 08:30–15:30.

## Workflow follow-up

- Archive with `openspec archive per-day-school-times`, syncing the `care-rules` and `device-setup` deltas into `openspec/specs/`.
