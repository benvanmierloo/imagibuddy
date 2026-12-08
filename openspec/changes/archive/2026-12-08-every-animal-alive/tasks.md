# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` stays green after every group.

- **Look-checks** are headless sim shots you actually open.
- **Device checks** are short serial captures (≤ 15 min) driven by the debug keys, and are batched in group 6:
  - `s` / `-`: next / previous animal;
  - `f`: meal; `d`: drink; `b`: tuck-in;
  - `N` / `D`: force night / day; `S`: school;
  - `K`: 8 h catch-up; `F`: +1 h (now for every animal);
  - `i`: the active animal's state; `I` (new): every animal.

Log each device result in `openspec/runs/<date>-every-animal-alive/device-checks.md`.

## 1. The herd in the core

- [x] 1.1 Add `Pet::setShown(bool)` (runtime only, default true) to `src/pet.{h,cpp}`. `update()` lowers the grumpy countdown only while shown (design D5). In `test/test_pet`, add tests:
  - a missed bedtime with `setShown(false)`: after 2 h of day the pet is still grumpy, and with `setShown(true)` the mood ends after 30 min;
  - an unshown grumpy mood ends at the next bedtime edge.

  Verify: `bun native` passes, with every existing pet test unchanged.
- [x] 1.2 Add `src/core/herd.{h,cpp}` (design D1, D3, D9). It holds `Pet pets[MAX_SLOTS]`, a `live` flag per slot and the active index, with these functions:
  - `store`, `take` and `load`;
  - `update(ms)`, which returns whether any flag changed (sick, away, tucked, missed);
  - `setNight`, which takes the wake edge and applies morning appetite;
  - `setSchool(slot, bool)`, `setRate(slot, q8)`, `setNap`, `sleepNow`;
  - `callHomeFromSchool`, `sendAllAway`, `catchUp(worldMs)`;
  - `badge(pet, hatched, nightWindow)` and `othersNeedCare`.

  Every function skips the active slot and non-live slots. Verify: it compiles under `env:native`, with no Arduino include.
- [x] 1.3 Add `test/test_herd` with these tests:
  - **Same rules.** An off-screen pet and a lone `Pet`, given the same steps, flags and rate, end in the same `CareState` (2 h day, a night, a school morning).
  - **Inactive slots.** The active slot and non-live slots are never touched.
  - **Wakes.** A wake edge gives every live pet Hunger ≤ 25 and Thirst ≤ 30, but not one at grandma's.
  - **Catch-up.** Grandma's is skipped and the floor of 25 holds.
  - **Call-home from school.** It brings home only pets at school.
  - **Holiday.** `sendAllAway` sends every live pet away.
  - **Swap round trip.** `store` then `take` keeps a need's accumulator (one step short of a point stays one step short).
  - **Flags.** `update` returns true only on a flag change.
  - **Badges.** The order is house > moon > wish. In the night window only the moon shows (a tucked-in pet with a low need gets none). There is none at school, none for an egg, and none when nothing is needed.
  - **`othersNeedCare`.** It ignores the active slot, grandma's and school.

  Verify: `bun native` passes.
- [x] 1.4 In `docs/architecture.md` §12, add a "Herd" paragraph:
  - one live `Pet` per hatched slot;
  - every world-clock input goes to `pet` and the herd;
  - the grumpy countdown counts only while shown;
  - badges and the marker come from the one rule.

  Verify: the paragraph names `core/herd`, and §1's layer table lists it.

## 2. Off-screen animals live

The order matters: each task leaves a firmware that is safe to flash, because the herd is loaded and saved before anything ticks or swaps through it. A herd that was never loaded must never be written over a saved block.

- [x] 2.1 Make saves cover every animal, and load the herd at boot (design D6, D7):
  - add `save::captureSlot`, `loadSlot` and `attachHerd`;
  - at boot, after `restoreLife`, load every hatched slot except the active one into the herd, then `attachHerd`;
  - `writeNow` captures the active animal and every live herd slot;
  - off-screen decay alone does not mark dirty.

  Log one `[herd]` line per animal at boot. Update `docs/architecture.md` §5 (the `"pet"` row: every write captures all live animals; off-screen decay rides the heartbeat). Verify: `bun compile` passes. On the board, two reboots in a row show identical `[herd]` lines.
  - Done: `save::captureSlot`, `save::slotState(slot)` (returns the block as a `CareState`, the form `Herd::load` takes; the design's `loadSlot`) and `save::attachHerd`. The boot `[herd] boot` lines print after the first night/school flags, before the catch-up.
  - Board (2026-12-08): PASS. Two reboots in a row printed identical `[herd] boot` lines; the boots before and after `K` (6.3) and the final boot match the state saved before them too (openspec/runs/2026-12-08-every-animal-alive/device-checks.md).
- [x] 2.2 Wire the herd next to every `pet.` world-clock call in `main.cpp` (design D3):
  - `chargeCare` ticks the herd in the same ≤ 60 s steps; an egg on screen skips only `pet.update`, and a game still skips both;
  - `feedNight` → `herd.setNight`;
  - `feedSchool` → `herd.setSchool` for each slot, with that slot's own `schoolExempt`;
  - `applyNeedRate` covers every hatched slot;
  - the offline nap and the touch that ends it → `herd.setNap`;
  - a boot inside the night → `herd.sleepNow()`;
  - BTN_HOME at school → `herd.callHomeFromSchool()` (design D4).

  Mark the save dirty when `herd.update` reports a flag change. Verify: `bun compile` passes.
- [x] 2.3 Make the swap exchange whole objects (design D2):
  - the outgoing pet: `setStageNap(false)`, `setShown(false)`, `herd.store`;
  - the incoming pet: `herd.take` when hatched (else `save::loadActive`), then `setShown(true)`;
  - the egg screen's hatch makes the slot live with full needs.

  Update `docs/architecture.md` §4 (swap: objects exchanged). Verify: `bun compile` passes, and the swap still logs `[swap] now <name>` with no heap change in `logHeap("swap")`.
  - Done: the hatch needs no herd call (`hatchNow` gives `pet` full needs; `life::hatch` makes the record Hatched, so the next swap-away stores it live). The egg path starts from a fresh `Pet()` and re-feeds the night level, the slot's school flag and the offline nap at once.
  - Board (2026-12-08): PASS. Every swap logs `[swap] now <name>`. Over 17 swaps, `[heap] swap` stays at 76.6–77.4 KB free with no trend: it depends on the animal, with no growth, and the largest block is unchanged by swaps.
- [x] 2.4 Add the `[herd]` log line and the DEBUG_KEYS key `I` (design D11):
  - the line holds slot, name, needs, poop, sick, away, tucked, missed, grumpy time left and badge;
  - `I` prints every hatched animal, the active one included.

  Make the world-clock keys reach the herd at the key press: `N` / `D` (night / day), `S` (school) and `F` (+1 h). Update `docs/development-guide.md`'s debug key table (`I`, and the `N` / `D` / `S` / `F` changes). Verify: `bun compile` passes, and the table lists them.

## 3. Catch-up and holiday mode for every animal

- [x] 3.1 Update `runCatchUp` (design D7):
  - `herd.catchUp(worldMs)` next to `pet.catchUp`;
  - morning appetite (boot) for every live hatched animal when `care::wakeBetween` is true;
  - "I napped" stays tied to the active animal;
  - the clock-unknown path skips the herd too;
  - the grandma early return applies only to the active pet's catch-up, so the herd still catches up.

  Verify: `bun compile` passes, and `K` logs a `[herd]` line for every animal.
  - Done: the herd catches up (and gets boot morning appetite) before the one save at the end; `setup()` always calls `runCatchUp`, which skips only the active pet while it is an egg or at grandma's; `logHerd("caught up")` follows.
  - Board (2026-12-08): PASS. `K` gives `gap 28800s -> world 14400s` (the 4 h cap, as computed) and a `[herd] caught up` line for all four hatched animals. The three at home are floored at H25 T25 F25 C25, and the one off screen at grandma's is skipped (unchanged). A boot without NTP logs `skipped (clock unknown)` with no herd catch-up.
- [x] 3.2 Holiday mode sends every hatched animal to grandma's (`herd.sendAllAway()` plus the active pet when hatched). It still clears when nothing is hatched. Verify: `bun compile` passes, and the boot log says `[setup] holiday mode: N animals went to grandma's`.
  - Board (2026-12-08): PASS. Saved through `G` then settings-mode `Z`; the flag cleared afterwards (0x07 → 0x05). The boot logs `[setup] holiday mode: 4 animals went to grandma's`, and all four `[herd] boot` lines show `away1 ... at=grandma badge=house`. Everyone was called home afterwards. Side note: the first `update` after a flag set outside `load`/`store` (`sendAllAway`, `setNight`) logs one harmless `[herd] change` burst.

## 4. Rests per animal

- [x] 4.1 Make `s_feedRest` / `s_drinkRest` arrays indexed by slot (`CARE_SLOTS`). `restFor`, the FEED/DRINK starts and the loop's `clearIfReady` and ring updates all use the active slot. Make sure a swap refreshes the ring on the first frame (design D8). Verify: `bun compile` passes. The touch-controls scenarios "Feeding round" and "Back to the panda" are checked in group 6.
  - Board (2026-12-08): PASS, through the real button path (`#1` in the Kitchen). The duck (the dragon stood in) eats while the panda's FEED rests. Back on the panda 120 s after its meal, the ring shows `rest step 9/24` (expected 9.6, about two-fifths). See 6.4.

## 5. Picker badges and the animals-button marker

- [x] 5.1 In `pickerFill`, add a 20 px badge image to each tile's top-right corner from `herd::badge`. The active tile is computed from `pet`. Use the design D9 icon map. There is no badge for eggs, the sleeping egg, school or nothing needed. Verify: `bun compile` passes, and `logHeap("picker open")` is noted before and after on the board in group 6.
  - Done: the icon map and the corner placement live in `src/ui/pickerbadge.{h,cpp}`, shared with the sim; no badge creates no object. The night-window flag is `pet.night()`, as in `logHerd`.
  - Board (2026-12-08): PASS. The picker costs about 17.2 KB while open, plus about 200 B per badge (18,068 B with four badges, 17,256 B with none), and free heap returns after the close. Note: the first open after a boot leaves the largest block at about 14 KB (from 26.6 KB), with or without badges, and it then stays flat. The badges do not cause it; I did not test whether it predates this change. Worth a look separately.
- [x] 5.2 Add the marker dot to `ui/actionbar` (`setMarker(bool)`, LVGL touched only on a change). It is a plain 10 px dot on the BTN_ANIMALS hit container, not on the circle (invariants 11 and 12). `main` sets it from `herd::othersNeedCare` every pass. Verify: `bun compile` passes.
  - Done: `ActionDef.marker` (set on Animals) builds the dot hidden at boot, as a child of the hit container; `moveSlot` places it on the circle's top-right rim for both Grove pages. `applyStatus()` sets it every pass.
- [x] 5.3 Add sim options for the picker with badges (`--picker-badges`: one tile each of food, moon, house and none) and for the marker (`--animals-dot`). Add both shots to `tools/sim/shots.sh`. Verify: open the PNGs. Each badge reads at device size and does not cover the face or the name. The dot sits on the animals button's rim and does not clash with the face.
  - Done: `--picker-badges [all]` and `--animals-dot` (also `--page 5 --away`); the shots are `picker_badges`, `picker_badges_all`, `animals_dot` and `animals_dot_away`. The badge sits in the tile's true corner (offset by the active ring's border). Eyes, nose, mouth and the name are clear, but a 20 px corner badge still covers the tip of a corner ear (panda, cheetah): a 64 px face box in a 72 px tile cannot clear it (D9 fixes both). Kept open: the maintainer decides whether the ear-tip overlap is fine, or wants a smaller inset or a 16 px badge.
- [x] 5.4 Add a README "Many animals" sentence: every hatched animal lives; the picker shows who needs care; a dot on the animals button. Verify: the README paragraph matches the specs.

## 6. Device checks (batched, each ≤ 15 min)

- [x] 6.1 **Off screen.** On a day with no school: feed the panda to 100, swap to the duck (`s`), and wait about 10 min. Then `I`.
  - Verify: the panda's Hunger dropped by about 2–3 while off screen.
  - Swap back. Verify: its meter shows the same value, and the `[herd]` and `[care]` lines agree.
  - Board (2026-12-08): PASS, with the dragon as the duck (the duck is still an egg). With the panda off screen for 477 s, H100 T80 went to H97 T76 (baby rate: expected 3.0 and 4.4). After the swap back, `[care] state H97 T76` and `[herd] ... (active) H97 T76` agree.
- [x] 6.2 **Night and morning.** Force night (`N`), tuck in only the panda (`b`), `F` (past the 60 min grace), then force day (`D`) and `I`.
  - Verify: both animals woke with Hunger ≤ 25 and Thirst ≤ 30.
  - Verify: the duck's `[herd]` line shows grumpy time left and the panda's shows none.
  - Wait 2 min, then `I`. Verify: the duck's grumpy time has not moved.
  - Swap to the duck, wait 2 min, then `I`. Verify: the duck's grumpy time is now counting down. Its face shows hungry, not grumpy, because a low need outranks grumpy.
  - Board (2026-12-08): PASS, with the dragon as the duck. At wake the panda is H25 T30 and the others H22 T25. The dragon shows `grumpy1800s` and the panda `grumpy0s`. Off screen for 2 min the dragon stays at 1800 s; shown for 118 s it reads 1682 s, with `emo=hungry`.
- [x] 6.3 **Catch-up and reboot.**
  - `K`, then `I`. Verify: every hatched animal caught up with the floor of 25, and grandma's was skipped.
  - Reboot. Verify: every animal's `[herd]` line matches what was saved before.
  - Board (2026-12-08): PASS. After `K`, the animals at home went to H25 T25 F25 C25 (the floor) and the dragon at grandma's was skipped. The boot after a reset prints the same four lines as the last `I`.
- [x] 6.4 **Rests, badges and the marker.**
  - Feed the panda, swap to the duck, and feed it. Verify: the duck eats. Swap back. Verify: the panda's FEED ring is part-filled.
  - Open the picker with a thirsty off-screen duck. Verify: the drop badge shows, and the animals button shows the dot.
  - Feed and water every animal. Verify: within a minute the dot is gone.
  - Verify: the picker heap is noted.
  - Board (2026-12-08): PASS (serial), with the dragon as the duck.
    - Rests: after the swap, the dragon's FEED is `24/24 look normal` and it eats; its own rest then starts. Back on the panda after 120 s, `rest step 9/24`.
    - Badge and dot: the off-screen dragon shows `badge=drink` with `marker on`.
    - Fed and watered: once every other animal is `badge=none`, `marker off` logs in the same pass.
    - Picker heap: in 5.1.
    - Not looked at: the pixels of the badge and the dot (the maintainer's 6.5 round).

- [x] 6.5 **A real bedtime round by touch.** After bedtime, with the screen lit:
  - in the Bedroom, tuck in the panda with the lamp;
  - open the picker (the moon shows on the duck, and no badge on the panda);
  - pick the duck, and tuck it in with the lamp.

  Verify: both `[herd]` lines show tucked, and the picker shows no moon.
  - Board (2026-12-08): rehearsed by debug keys (`b` and swaps, not the lamp or a picker tap). With the panda tucked, the panda reads `badge=none` and the dragon `badge=moon`; after the dragon's `b`, both read `tucked1 ... badge=none`, and `marker off` once every animal was tucked. The real touch round stays open for the maintainer; the board is at night with every animal untucked, ready for it.

## Workflow follow-up

- Sync the delta specs into `openspec/specs/` and archive the change after the device checks pass.
