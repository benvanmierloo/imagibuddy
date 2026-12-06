# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` stays green after every group. Look-checks are headless sim shots you actually open. Device checks are short serial captures with the debug keys (`f` = meal, `p` = quick play, `b` = tuck-in, `i` = state, `F` = +1 h world time, `~8` = clear pacing, `~9` = no-star mode).

## 0. Before apply: why three stars this morning

- [x] 0.1 With the device on USB, capture the boot log (`bun monitor`, under a minute). Compare the `[grove] panda day=… (starsDay …, credited …)` line and the record's `last day` with today's calendar grove day, computed from the date (not recalled):
  - `starsDay` is yesterday: the care came before the wake time, and the 03:00 day fixes it.
  - `starsDay` or `last day` is ahead of the calendar: the day is pinned ahead, which this change does not fix. Stop and fix that first.
  - `starsDay` is today with `stars=0x7`: a bath was really counted today.

  Verify: the finding is noted in `openspec/runs/<date>-grove-steady-care/device-checks.md`.

## 1. Grove rules: counted stars, pacing, 03:00 day (core)

- [x] 1.1 In `src/core/grove.{h,cpp}`, replace the star bits with the count in the upper nibble (design D1, D4):
  - `earn(g, today)` (saturating at 15) and `countToday`;
  - `score` credits at `GOOD_DAY_STARS = 6`;
  - `upgradeLegacy`.

  Rewrite the star tests in `test/test_grove`:
  - six stars credit once across repeated scores; five credit nothing;
  - the count saturates at 15;
  - a new day scores the old day first, then starts at 1;
  - `upgradeLegacy`: `0x7` and `0xB` become 6 and credit once; `0x6` becomes 2; `0x8` becomes 1; `0x0` and an already-converted record are unchanged; a second call changes nothing.

  Verify: `bun native` passes.
- [x] 1.2 Add `Care`, `LOW_NEED`, `counts`, `Pacing` / `paced` / a mark, and `bedStarCounts` (design D2, D3). Native tests:
  - meal at Hunger 59 counts, at 60 does not;
  - drink at 30 counts, then at 79 (three minutes later) does not;
  - play at 20 counts, and the next play within 60 minutes is paced;
  - a tuck-in counts only as the first of the night;
  - `bedStarCounts` is false from 03:00 to 06:59 and true at 20:30 and 00:20 with wake 07:00;
  - **the invariant:** drive every kind as often as possible for 60 minutes (needs reset to 0 before each try) and get no more than 5 stars, or no more than 4 without the tuck-in;
  - two slots' `Pacing` are independent.

  Verify: `bun native` passes.
- [x] 1.3 Add `dayStart(wakeMin)` and pass the day start to `groveDay` and `dayNow` (design D5). Update the wake-boundary tests (`test_late_tuck_in_and_early_meal_belong_to_the_evening_day` and the dayNow 07:00 rollover cases) to 03:00. Add:
  - 00:20 and 02:59 belong to the evening's day; 03:00 and 06:45 belong to the next;
  - wake 02:00 makes the day change at 02:00;
  - switching the day start from 07:00 to 03:00 on a saved `DayClock` never steps back.

  Verify: `bun native` passes.
- [x] 1.4 Update `docs/architecture.md`:
  - §12b: counted stars, the "counts" rule, pacing, 6 for a good day, the 03:00 day, the hook table;
  - the `"grove"` NVS row: same v1 layout, count in the upper nibble of `stars`, legacy bits converted at load.

  Verify: the doc no longer says "wake-to-wake" or "three or more stars".

## 2. The six-star bar

- [x] 2.1 In `src/ui/stars.{h,cpp}`, implement the bar (design D6):
  - `set(count)`; six plain stars across the strip (gold from the left, cream with a grey rim after); the flower mark on the sixth; the sparkle on the newest slot;
  - one tap target, so `TapFn` loses its slot argument;
  - no pictures, and the header comment updated.

  Drop the `star_*_14` entries from `tools/ui_icons.py` and run `bun run icons`. Update `tools/sim/app.cpp`'s `setStars`. Verify: the sim builds, and `grep -r icon_star src tools/sim` finds nothing.
- [x] 2.2 Add sim shots of the bar at 0, 4 and 8 stars (`tools/sim/shots.sh`). Verify: open the PNGs. Six stars fit in the strip with clear gaps, gold and pale read apart at device size, and the flower mark is intact on the sixth.

## 3. Care hooks and the device

- [x] 3.1 In `src/main.cpp`:
  - `careStar(Care, needBefore)` replaces `earnStar` at every hook in the design D4 table, including a new DRINK hook and `s_cdFun0` for cuddles.
  - Tuck-in reads `!pet.tucked()` before `tuckIn()` and `bedStarCounts` while the clock is known.
  - `s_pacing[CARE_SLOTS]` sits beside `s_careCap`.
  - `grove_save::begin()` runs `upgradeLegacy` on every slot.
  - `groveToday()` passes `dayStart(...)`.
  - `grove_save::log` prints the count.
  - The bar tap calls `neededRoom()` through `shortcutTo`.
  - The `~8` debug key clears pacing (design D7), documented in `docs/development-guide.md` beside `~9`.

  The "no star" log lines name the reason (green N / paced / not the first tuck-in / early morning). Verify: `bun compile` and `bun native` pass.
- [x] 3.2 Update the `README.md` grove paragraph:
  - a star for each care that fixes a meter that wasn't green, plus the night's tuck-in;
  - six stars make a good day;
  - one star per kind of care an hour;
  - the day changes at 03:00.

  Verify: the README no longer mentions four stars with pictures or wake-to-wake days.
- [ ] 3.3 Device check, short serial capture under `openspec/runs/<date>-grove-steady-care/device-checks.md`. Use `~9` first if a sixth star would credit a day on the kid's panda, and turn it off for the star steps.
  - Boot: the `[grove]` lines show the converted count. Record the before state.
  - `F` until Hunger is below 60, then `f`: a star and a pop. `f` again (refused or green): no star, with the reason logged.
  - `F` until Fun is below 40, then `p`: a star. `p` again: "paced, no star". `~8`, then `p`: a star if Fun is still below 60.
  - In the Grove, tap the bar: the room for the lowest meter is shown. Top the needs up, tap again: nothing.
  - Reboot: the count is kept.

  Verify: the log lines match, and the gold-star fill is checked by eye on the device.

  Note (2026-12-06): the serial part passed (run log, section 3.3): conversion 0x7 → 6, meal, drink, bath and play stars, the paced/green reasons, `~8`, the bar tap to the Kitchen and "nothing needed", and the count kept over a reboot. The night branch of the bar tap was not exercised. Still open: the gold fill, the pop and the twinkle checked by eye on the device.
- [ ] 3.4 Maintainer's check, batched over a normal school day and a weekend day: a morning sitting gives about 2–3 stars and no more; six is reachable with care after school and in the evening; breakfast before 07:00 starts a new day. Verify: star counts per sitting are noted in the run log. If a school day falls short, raise it before archiving (the `GOOD_DAY_STARS` knob, design Risks).

## Workflow follow-up

- Archive the change after the device checks, syncing the `grove-progression` and `world-rooms` deltas into `openspec/specs/`, and update `grove-progression`'s Purpose bullet "the daily care stars and their pictures" by hand.
