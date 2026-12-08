# Design

## Context

The care rules live in `Pet` (`src/pet.{h,cpp}`, hardware-free, covered by `test_pet`). `main.cpp` holds one global `Pet pet`: the active animal. Every world-clock input goes only to `pet`:

- **The care tick.** `chargeCare` calls `pet.update` in steps of at most 60 s. It returns early while an egg is on screen or a game is open.
- **Flags.** `feedNight`/`feedSchool` set `setNight`/`setSchool`. `feedSchool` applies the hatch-day exemption from the active life record.
- **Stage rate.** `applyNeedRate` sets the active stage's rate.
- **Morning.** `pet.takeWake()` leads to `morningAppetite`.
- **Boot.** `runCatchUp` catches up the active animal only.
- **Naps.** The offline nap (`setNap`) and the stage nap (main-owned).
- **Holiday mode** (boot) and **call-home**.

**The save.** The `pet` blob (v2, 104 B) already holds one 12-byte `CareBlockV2` per registry slot. A swap does `save::captureActive(pet)` → `setActiveSpecies` → `save::loadActive(pet)`. `Pet::restore` sets only the saved fields and keeps everything else, so the old animal's runtime fields carry over to the new one:

- the decay, poop and weight accumulators;
- the school remainder;
- `sinceFeed_`, `grumpyMs_`, the night level.

`CareState` keeps the sick timers in whole minutes and no accumulators at all.

**Dirty marking.** `main` marks the save dirty when the active meters, poop or `CareState` change, plus a 5-minute heartbeat (last-seen). Writes are throttled to one every 5 s.

**Rests.** `s_feedRest`/`s_drinkRest` are single globals in `main`.

## Goals / Non-Goals

**Goals:**
- Every hatched animal runs the exact same `Pet` rules, with no second rule set to keep in step.
- Ticking the off-screen animals costs nothing visible: no LVGL work, no heap allocation, no extra NVS writes as animals are added.
- The rules for many animals stay in the hardware-free core and are covered by `bun native`.

**Non-Goals:**
- No save layout change and no migration.
- No change to the grove, stars, life records or the egg flow.
- No new art: the badges reuse the existing 20 px icons.
- The off-screen animals do not light the screen at schedule edges. The power-saving edges stay driven by the active animal.

## Decisions

### D1. One live `Pet` per hatched slot, held in RAM
`src/core/herd.{h,cpp}` holds `Pet pets[MAX_SLOTS]` plus a `live` flag per slot (live = hatched) and the active index. The global `pet` in `main` stays the active animal, so its ~3,800 lines of `pet.` calls do not change. The herd holds every other slot.

- **Each off-screen animal is a real `Pet` object that keeps its runtime state.** That includes the per-need accumulators, the school remainder and the grumpy countdown. Ticking it uses the same 60 s steps as the active animal, so it matches the on-screen rules exactly.
- **Rejected: ticking with a round trip through one scratch `Pet`** (`restore → update → state`). `CareState` drops the accumulators and rounds the sick timers to minutes. With 60 s steps against intervals of 162–288 s, every step would be lost.
- **Rejected: a lazy catch-up on swap** (a time stamp per animal, charged when it becomes active). It needs a clock, so it would not work offline. It also cannot drive the picker badges or the button marker without the same simulation. And it would need a second "full" catch-up rule beside the kind, floored one.
- **Cost.** A `Pet` is about 80 bytes, so 8 slots take about 640 B of static memory, with no heap use. An `update` is a few dozen integer operations, so 7 animals per 60 s step cost almost nothing.

### D2. A swap exchanges whole objects
`applySpeciesSwap` replaces the save round-trip with:
- `herd.store(old, pet)`;
- `pet = herd.take(new)` when the new animal is hatched;
- otherwise (an egg or a first pick) `save::loadActive(pet)` as today.

Both animals keep their own accumulators, wake window, grumpy countdown and night level. Today the old animal's runtime fields leak into the new one. This fixes that, so a swap no longer resets a need's progress toward its next point.

The rest of the swap sequence (AD-13) is unchanged:
- `applyNeedRate` (now per slot);
- `setStageNap(false)` on the outgoing animal before it is stored;
- `pet.setShown(true)`, and `setShown(false)` on the stored one (see D5).

### D3. Every world-clock input goes to the herd too, through one core API
`herd::` functions apply main's world-clock facts to every live off-screen pet:

| `herd::` function | What it does for each live off-screen pet |
|---|---|
| `update(ms)` | ticks it |
| `setNight(bool)` | sets the night; a wake edge is applied at once with `if (p.takeWake()) p.morningAppetite()` (all live pets are hatched) |
| `setSchool(slot, bool)` | per slot, because the hatch-day exemption reads each animal's own life record |
| `setRate(slot, q8)` | sets the stage rate |
| `setNap(bool)` | the offline nap is the world's, not one animal's |
| `sleepNow()` | a boot inside the night |
| `callHomeFromSchool()` | brings it home for the rest of the school window |
| `sendAllAway()` | holiday mode |
| `catchUp(worldMs)` | boot catch-up, skipping grandma's; the same floored `Pet::catchUp` |

`main` calls each next to the call it already makes on `pet`. The order is unchanged: charge first, then the flags (power-saving D7).

`chargeCare` changes:
- a game still returns early for everyone (mini-games: the whole world pauses);
- an egg on screen skips only `pet.update`, and the herd still ticks.

`herd::update` returns true when any off-screen animal's sick, away, tucked or missed-bedtime flag changed. Only then does `main` mark the save dirty (D6).

### D4. Call-home from school brings every animal home; call-home from grandma's brings one
On a sick day or holiday the child is home, so all the animals are too. At the BTN_HOME press, `main` calls `pet.callHome()` and, when the pet was at school, `herd.callHomeFromSchool()`. Coming home from grandma's stays a per-animal act: she swaps to each animal and taps the house. This keeps "nothing is lost" one animal at a time.

### D5. The grumpy countdown counts only while the animal is shown
`Pet::setShown(bool)` is runtime only and defaults to true, so every existing test still passes. `update` lowers `grumpyMs_` only while it is shown. The bedtime edge already clears `grumpyMs_`, so a mood that was never shown ends at the next bedtime without new code.

Each animal keeps its own tuck-in, as the user chose. The bedtime lamp tucks in only `pet`.

**Rejected: one lamp tucks in everyone.** The user chose a tuck-in for each animal.

### D6. Saves: every write covers every animal; off-screen decay does not mark dirty
- **Writes.** `save` gets `captureSlot(i, const Pet&)` and `loadSlot(i, Pet&)`. `writeNow` captures the active animal and every live herd slot (`save::attachHerd(const herd::Herd*)` at boot). Each write still stamps last-seen, so every block and the last-seen always belong to one moment.
- **What marks dirty.** Off-screen meter changes do not mark the save dirty. Only their flag changes do, plus the existing heartbeat. A power cut then loses at most 5 minutes of off-screen decay, and the boot catch-up applies that time again from last-seen. NVS writes stay as they are today however many animals hatch.
- **Rejected: marking dirty on every off-screen decay step.** With 7 animals that is a write about every 20 s instead of about every 2.7 min.

### D7. Boot order
1. `save::restore`, then `restoreLife` (as today).
2. `herd.load`: every hatched slot except the active one, from its block. Stage rates come from `lifeRefreshAll`, which already walks every slot.
3. Holiday mode: `sendAllAway` plus the active pet.
4. The first night and school flags (level only).
5. `runCatchUp`: `herd.catchUp(worldMs)` next to `pet.catchUp`. Then morning appetite for every hatched animal when a wake time lies in the gap. "I napped" stays tied to the active animal.

A boot inside the night calls `herd.sleepNow()` next to `pet.sleepNow()`.

### D8. Rests are per slot
`s_feedRest[CARE_SLOTS]` and `s_drinkRest[CARE_SLOTS]` follow the precedent of `s_pacing` and `s_careCap`. `restFor(button)` indexes the active slot. The loop's ring update already runs every pass and reads the active slot, and `actionbar` caches the step it last drew, so no reset is needed: the first pass after a swap (the swap runs at the top of the same pass) draws the new animal's ring, or leaves it as is when it already matches. The loop forgets every slot's expired rest, not just the shown one's, so an off-screen rest cannot wrap back into resting. Rests still use `millis()` and are never saved, so an off-screen rest keeps running.

### D9. Badges and the marker: one pure rule, two views
`herd::badge(const Pet&, bool hatched, bool nightWindow)` returns `None | House | Moon | Wish(w)`:
- `None` for an egg, or at school;
- `House` at grandma's;
- in the night window: `Moon` while not tucked in, else `None` (a sleeper's wishes wait for morning, as the thought bubble does);
- otherwise `pet.wish()` (Medicine when sick, else the lowest need below 40).

`herd::othersNeedCare(...)` is true when any other live animal's badge is a Moon or a Wish. Both are native-tested.

- **Picker.** `pickerFill` adds one 20 px `lv_image` to each tile's top-right corner and sets it from the badge:

  | Badge | Icon |
  |---|---|
  | Food | `icon_bowl` |
  | Drink | `icon_drop` |
  | Play | `icon_ball` |
  | Clean | `icon_soap` |
  | Medicine | `icon_medicine` |
  | Moon | `icon_moon` |
  | House | `icon_house` |

  The active animal's tile is computed from `pet`. The picker is built on open and deleted on close (invariant 10), and the badges are set when a page fills. They do not update live while it is open.
- **Marker.** `actionbar` gets a 10 px plain dot (`PINK_DEEP`, radius full, no opacity, no children) on the BTN_ANIMALS hit container. It is not on the circle, so it does not sink with the press (invariant 12). It is shown or hidden through `actionbar::setMarker(bool)`, which touches LVGL only on a change (invariant 11). `main` recomputes it every pass; 8 `wish()` calls are trivial. That is well inside the spec's "within a minute".

The morning lights the marker every day, because every animal wakes hungry. That is intended: it is the morning round.

### D10. Off-screen animals take no stage naps
The stage nap is driven by `main`'s awake counter for the shown animal (`s_napAwakeMs`, the dark-gap handling). Herd pets never get `setStageNap(true)`, so their needs keep running, as the life-stages delta says.

**Rejected: an awake counter per slot.** It adds state and dark-wake edges for a pause nobody sees.

### D11. Logging and a debug key
- A `[herd]` line: slot, name, needs, poop, sick, away, tucked, missed, grumpy time left and badge. It prints at boot, on a herd flag change, after a catch-up, and on the new DEBUG_KEYS key `I`. `I` covers every hatched animal, the active one included, from `pet`; `i` stays the active animal's trace.
- The debug keys that drive the world clock reach the herd at the key press: `N`/`D` (night/day), `S` (school) and `F` (+1 h). Otherwise they would reach the herd only at the next minute's flag refresh. `K` (8 h catch-up) goes through `runCatchUp`, so it covers the herd already. Serial checks can then drive every animal in a short capture.

## Risks / Trade-offs

- **[A busier game.]** With several hatched animals, more of them will reach grandma's. → Kindness is unchanged: no death, call-home at 50+ needs, nothing lost. The badges and the marker show who needs her before that happens.
- **[An unfair grumpy mood.]** "Each one tucked in separately" could make a grumpy crowd every morning. → The mood waits until she sees it and ends at bedtime (D5). It never changes a need, so it only costs a mood.
- **[The swap changes runtime state.]** A swap now carries each animal's own accumulators instead of the previous animal's. → The behaviour gets more correct. `test_herd` covers a swap round trip that keeps an accumulator.
- **[Main and herd drift apart.]** A future world-clock input might reach `pet` but not the herd. → Each `herd::` call sits next to its `pet.` call. `docs/architecture.md` §12 states the rule ("every world-clock input goes to `pet` and the herd"). `test_herd` asserts that an off-screen animal and an on-screen one, given the same inputs, end in the same `CareState`.
- **[Heap.]** The picker grows by 8 small `lv_image` objects while it is open, and the dot is one object at boot. → Check `logHeap("picker open")` before and after on the board.

## Migration Plan

- **First boot.** No save change. Each hatched animal's saved block becomes its live starting point. The boot catch-up then applies the gap to every animal (capped at 4 h, floor 25). Eggs and unstarted animals are untouched.
- **Rollback.** Flashing the previous firmware reads the same v2 blob. Every animal is frozen again from whatever was last saved. Nothing breaks.

## Open Questions

None. The user settled the bedtime, the signal and the sickness choices.
