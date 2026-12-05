# Tasks

Each numbered group is one story. For each: build it, `bun upload`, check it on the device, then commit. `bun native` must stay green after every group. For look-checks, take `bun run sim` headless shots and look at the PNGs. Device checks stay short (≤ ~15 min serial captures); use the debug keys to skip the waiting.

## 1. Per-need decay rates and a bigger drink

- [x] 1.1 In `src/pet.{h,cpp}`, replace `DECAY_INTERVAL_MS` and the shared `accum_` with per-need intervals (`DECAY_MS`: Hunger 240000, Thirst 162000, Fun 288000, Hygiene none) and one runtime accumulator per decaying need. Each interval gets the stage factor (design D1). Port `update()` and `catchUp()`; `catchUp()` keeps the floor of 25. Set `DRINK_AMOUNT = 50`.
- [x] 1.2 Update `test/test_pet` (and any other suite that uses `DECAY_INTERVAL_MS`) to the per-need constants. Add tests:
  - 6 h 40 empties Hunger from 100
  - 4 h 30 empties Thirst from 100
  - 8 h empties Fun from 100
  - 4.8 min from 80 leaves all three at 79
  - a drink from 30 gives 80, from 70 gives 100
  - a baby (`setStageRateQ8(384)`) empties Hunger ×1.5 faster
  - catch-up of 4 h from 100 with per-need steps still floors at 25

  Verify: `bun native` passes.
- [x] 1.3 Grep the docs and README for the old "4.8 min / 8 h" and "+25 drink" claims about Hunger and Thirst, and fix them (`docs/architecture.md` care section). Verify: no doc quotes the old Hunger or Thirst rate.
- [x] 1.4 Device check (`-DDEBUG_KEYS`): `i` (state), then `F` (+1 h), then `i` again. Over the hour Hunger drops 15, Thirst ~22 and Fun 12–13. `d` from a low Thirst adds 50.

## 2. "I'm full" and "I'm not thirsty"

- [x] 2.1 In `src/pet.{h,cpp}`, add `FULL_AT = 80`, `refusesFood()`, `refusesSnack()` (Hunger 100) and `refusesDrink()`. Make `meal()`, `snack()` and `drink()` return `bool` and do nothing (no `careHook`) when refused (design D2). Add native tests:
  - Hunger 85 meal → unchanged, false
  - Hunger 79 meal → 100
  - Hunger 100 snack → Fun, Hunger and weight unchanged; Hunger 90 snack → taken (Hunger 100)
  - Thirst 80 drink → unchanged
  - a sick pet with Hunger 90 stays sick after a refused meal, and two refused meals don't cure it
  - a refused meal at night keeps `nightSleeping()` true
- [x] 2.2 Add `TextId::SayFull` ("Ik zit vol!" / "I'm full!") and `TextId::SayNotThirsty` ("Ik heb geen dorst!" / "I'm not thirsty!") to the string table. Verify: `test_text` passes and both texts are ≤ 18 characters.
- [x] 2.3 In `src/main.cpp`, check the refusal first for FEED, DRINK, the context snack and the debug keys `f` (meal), `x` (snack) and `d` (drink). On refusal, `fx::say(need icon 16, text)` and return before `wakeFromStageNap`, `careNote`, the eat or drink animation and the reward (design D2). Log `[care] refused meal|snack|drink`.
- [x] 2.4 Device check (`f`, `d` or the buttons): feed twice. The second press shows "Ik zit vol!" with no eat animation and no hearts. Drink twice from a low Thirst (the second is taken if Thirst is still < 80). Drink at Thirst ≥ 80 shows "Ik heb geen dorst!".

## 3. Morning appetite

- [x] 3.1 In `src/pet.{h,cpp}`, add `MORNING_HUNGER = 25`, `MORNING_THIRST = 30` and `morningAppetite()` (lowers Hunger to 25 and Thirst to 30 when higher; no-op at grandma's; not a care action). In `setNight()`, latch a wake edge (not on the first call after boot) and read it with `takeWake()` (design D3). Add native tests:
  - a night → day edge with Hunger 77 and Thirst 60 gives 25 and 30, with Fun and Hygiene unchanged
  - Hunger 20 stays 20
  - 20 min later it is still hungry with a food wish; a meal then leaves it thirsty
  - the first `setNight(false)` after boot does not latch a wake
  - away → no change
- [x] 3.2 Add `care::wakeBetween(schedule, lastSeenUtc, nowUtc, tz)` to `src/core/care.{h,cpp}` with `test_care` cases:
  - off 21:00 → 07:30 next day = true
  - 14:00 → 14:02 = false
  - off 05:00 → 06:30 = false
  - a gap spanning two nights = true
  - a wrap-past-midnight wake = true
  - invalid last-seen = false
- [x] 3.3 In `src/main.cpp`, each loop, if `pet.takeWake()` and the active animal is hatched, call `morningAppetite()` and log `[care] morning appetite`. In `runCatchUp`, after `pet.catchUp()`, apply it when `wakeBetween(...)` is true and the animal is hatched, before the save write.
- [x] 3.4 Device check: with the debug keys `N` then `D` (forced night, then day), the pet turns hungry with Hunger 25 and Thirst 30 and shows the food wish (still after a few minutes). After a meal it shows the thirsty face.

## 4. Feed and drink rests

- [x] 4.1 Add `src/core/rest.h` (`Rest` with `start`, `ready` and `progress(now, steps)`, wrap-safe) and the rest lengths `FEED_REST_MS = 300000` and `DRINK_REST_MS = 180000` (design D4). Add a native suite covering:
  - ready before any start
  - not ready at 10 s
  - ready at exactly the length
  - progress 0 → 24 across the rest
  - `millis()` wrap-around
- [x] 4.2 In `src/ui/actionbar.{h,cpp}`, build one hidden `lv_arc` ring per button at boot. Add `setRest(id, step)` (greyed-out circle and icon, ring in the button's colour, arc angle `step × 15°`; normal again at 24, touching LVGL only on a step change), `nudge(id)` and `tick(now)` for the 300 ms `translate_x` wiggle (design D5). Add a sim flag `--rest BTN,STEP` (e.g. `--rest feed,8`) to `tools/sim/main.cpp` and the dev guide's sim section, so a resting button can be shot headless. Watch the heap and frame time in the sim and the `[rig]` lines on the device: the arcs are new LVGL objects.
- [x] 4.3 In `src/main.cpp`, own a FEED rest and a DRINK rest (the snack never rests). Start them only after a taken action, and gate `onButton` (a press while resting = `nudge`, nothing else). Each loop, push `progress()` to `actionbar::setRest` for FEED and DRINK. The debug keys stay ungated.
- [x] 4.4 Sim and device check: a sim shot with FEED mid-rest shows the greyed-out button and a partial coloured ring. On the device, mashing FEED after a meal only wiggles the button, the ring fills over 5 min, and DRINK's over 3 min. A refused meal leaves FEED ready.

## 5. Colour-bar meters

- [x] 5.1 Replace `src/core/hearts.h` with `src/core/meter.h` (`meterFillPx`, `meterLevel`, design D6), and `test/test_hearts` with a meter suite. It covers:
  - 0 → 0 px
  - 1 → minimum stub
  - 100 → full width
  - 50 → half
  - levels at 29, 30, 59 and 60
  - clamping above 100
- [x] 5.2 Add `need_*_12` icons to `tools/ui_icons.py` and drop `heart_full` and `heart_empty` (keep the `p_heart` particle). Run `bun run icons`. Add `METER_OK`, `METER_MID`, `METER_LOW` and the day and night track colours to `src/ui/theme.h`.
- [x] 5.3 In `src/ui/hud.cpp`, build each meter as a 12 px icon plus a 30 × 8 px rounded track and fill (46 px wide, layout unchanged). `setNeeds` updates the fill width and colour only on a change. The night chrome restyles the tracks. The low-icon hop stays.
- [x] 5.4 Sim look-check: `bun run sim -- --shot ... --needs 85,55,35,15` by day and by night, plus `--needs 0,1,100,30` and a 12-character name. Look at the PNGs: the colours are right, the stub and empty track show, the meters stay on-screen, and they are readable on navy. Refresh `bun run sim:shots`.
- [x] 5.5 Device check: the bars are readable at arm's length, a meal turns the tummy bar full green at once, and the hop still shows on a low need.

## 6. Docs

- [x] 6.1 Update `docs/architecture.md` with:
  - the per-need decay
  - the refusal rule
  - morning appetite (wake edge plus the boot check)
  - rests
  - meters

  Update `docs/development-guide.md`: the new `--rest` sim flag, and note that `f`, `x` and `d` now obey the refusal (the rests do not apply to keys). Update the README's care description if it mentions hearts or rates. Update the test count wherever it is quoted. Verify: no doc mentions heart meters.

## Workflow follow-up

- Archive with `openspec archive need-pacing` after the device checks, syncing the deltas into `openspec/specs/care-rules`, `touch-controls` and `ui-theme`.
