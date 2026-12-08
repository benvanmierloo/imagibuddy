# Proposal

## Why

The maintainer's daughter keeps asking for every hatched animal to be "alive", not only the one on the screen. Today only the active animal follows the care rules (care-rules "Inactive animals stay frozen"). An animal she swaps away from waits exactly as it was, even for days. She wants the rules to stay the same, but with every hatched animal getting hungry, thirsty, bored and dirty on its own.

## What Changes

- **Every hatched animal lives.** Each one follows the care rules on its own, on screen or not: need decay, poop, weight drift, its own stage's rate, school at 1/4 speed, the night pause, morning appetite, sickness and grandma's. **BREAKING** (game rule): this replaces "Inactive animals stay frozen".
- **The animal on screen is still the only one you care for.** Care actions, stars, rests and the grove all apply to the active animal. To feed another animal, she swaps to it.
- **Each animal has its own bedtime.** Each one must be tucked in separately, within an hour of bedtime, or it wakes grumpy. An off-screen animal's grumpy mood waits until she next shows it that day, and ends at the next bedtime. Without that, the mood would run out before she ever saw it.
- **She can see who needs her:**
  - **Picker badges.** In the animal picker, each hatched animal's tile shows one small icon:
    - the house, while it is at grandma's;
    - in the night window, the moon until it is tucked in, then nothing (a sleeper's wishes wait for morning);
    - otherwise its wish (food, drink, ball, soap or medicine).

    There is no badge while the animals are at school.
  - **Animals-button marker.** A small dot on the Grove's animals button shows while any other animal has a moon or wish badge. Grandma's alone does not light it.
- **Boot catch-up covers every hatched animal.** The same cap, floor and morning rule apply to each. Only the active animal says "I napped".
- **The dark screen keeps every animal living**, exactly as it does the active one today.
- **Shared moments apply to everyone:**
  - **Call-home from school.** Every animal comes home for the rest of the school window (the child is home on a sick day or holiday). Call-home from grandma's still brings only that animal home.
  - **Holiday mode.** Every hatched animal goes to grandma's.
  - **Games.** A game pauses every animal's care clock, not only the player's.
  - **Eggs.** While the active animal is an egg, the hatched animals keep living. Hatching takes at most about 10 minutes.
- **Rests belong to each animal.** Feeding the panda does not rest FEED for the duck.
- **Daytime naps** stay with the animal on screen. Off-screen babies and kids do not nap, and their needs keep running.
- **Unchanged:**
  - the care rules themselves, their numbers and their kindness (no death; the 25 floor on catch-up);
  - the save layout: the care blob already keeps a block per animal;
  - stars and the grove: only care earns stars, and an animal is cared for only on screen;
  - eggs that are not on screen stay frozen and gain no warmth;
  - only the active animal's state lights the screen at a schedule edge.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `care-rules`:
  - replace "Inactive animals stay frozen" with "Every hatched animal is alive";
  - catch-up and the dark screen cover every hatched animal;
  - grumpy mornings wait for an off-screen animal;
  - call-home from school brings everyone home;
  - new requirements for the picker badges and the animals-button marker.
- `life-stages`: "Every animal keeps its own life" (needs no longer frozen; naps only on screen) and "Egg pauses care" (the others keep living).
- `mini-games`: "No care decay while playing" pauses every animal.
- `device-setup`: "Holiday mode sends the pet to grandma's" sends every hatched animal.
- `touch-controls`: a new requirement, "Each animal has its own rests".

## Impact

- **Core.** `src/pet.{h,cpp}` gets a way to hold an off-screen animal's grumpy countdown. A new hardware-free `src/core/herd.{h,cpp}` keeps one live `Pet` per hatched slot and ticks, flags, catches up and wakes them all. It is covered by a new `test/test_herd` (`bun native`).
- **`src/main.cpp`:**
  - `chargeCare` ticks the herd (an egg on screen no longer stops it);
  - `feedNight`/`feedSchool` set the flags for every animal (each with its own hatch-day exemption and stage rate);
  - `runCatchUp`, `takeWake` and morning appetite run for every animal;
  - the swap exchanges whole `Pet` objects instead of save round-trips;
  - call-home from school, holiday mode, the offline nap, the per-animal rests, the picker badges and the animals-button marker;
  - a `[herd]` log line and a debug key that prints every animal.
- **`src/io/save.{h,cpp}`.** Writes capture every live animal, with no layout change. Off-screen decay does not mark the save dirty, so NVS writes do not grow with the number of animals.
- **UI.** `src/ui/actionbar` gets the marker dot. The picker in `main.cpp` gets the badges, using the existing 20 px icons with no new art. `tools/sim` gets picker-badge and marker shots.
- **Docs.** `docs/architecture.md` §4 (swap), §5 (persistence), §12 (care), and `docs/development-guide.md` (debug key).
