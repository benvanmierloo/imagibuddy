# Proposal

## Why

The maintainer watched the device for a few hours. Only Hygiene lost one heart; the other three meters stayed at four hearts. That has three causes:

- **The pace doesn't match a child's day.** Hunger, Thirst and Fun all empty in 8 h, so the pet asks for food and drink far less often than meal times (07:00, 12:00, 16:00, 18:30) suggest. Drink is no more urgent than food.
- **Mornings are full.** The world clock pauses at night, so at 07:00 the pet is as full as it was after dinner. It never asks for breakfast.
- **The meters hide progress.** Hearts round up, so 76–100 all show four hearts and the first ~2 h of decay are invisible. The 8 px hearts are also hard to read on the 320×240 screen.

On top of that, nothing stops a child from mashing FEED or DRINK to keep everything full. The child should check in now and then, not hold the meters at full by mashing.

## What Changes

- **Hunger decays faster:** 1 point per 4.0 min of world time (was 4.8), empty in 6 h 40. After a meal the pet wishes for food after ~4 h and looks hungry after ~4 h 40, which fits the gaps between meals. Sick after ~8 h 40 without food (was ~10 h).
- **Thirst decays faster and drink gives more:** 1 point per 2.7 min (empty in 4.5 h). A drink adds 50 (was 25). The pet wants a drink every ~2–2.5 h, at least once between meals. Thirst still never causes sickness.
- **Fun and Hygiene are unchanged:** Fun 1 point per 4.8 min, play +25; poop every 70 min, −15 Hygiene, clean +40.
- **Morning appetite:** when the pet wakes in the morning, Hunger and Thirst drop to 25 if they are higher. It wakes with the hungry face (thirsty right after breakfast) and the food wish. A boot after a power-off that spanned a wake time counts as waking.
- **"I'm full" and "I'm not thirsty":** at Hunger 80 or more, the pet refuses a meal; a snack still fits until Hunger is 100. At Thirst 80 or more, it refuses a drink. It says so in a speech bubble (NL/EN), and nothing changes: no need change, no reward burst, no care point, no weight. A refusal does not wake a sleeping pet.
- **FEED and DRINK cool down:** after a meal, FEED rests for 5 min (the snack never rests). After a drink, DRINK rests for 3 min. A resting button is greyed out, and a ring around it, in the button's colour, fills back up as the time passes. A press on a resting button does nothing, except a small wiggle of the button.
- **Colour-bar meters replace the hearts:** each need shows its icon and a short rounded bar whose length is the value. The bar is green from 60, yellow from 30 to 59, and red below 30. Low needs keep the gentle icon wiggle. **This reverses an earlier rule** that meters never turn red or use an alarming colour: the maintainer chose red because it reads most clearly as "low" on the small screen.

## Capabilities

### New Capabilities
None.

### Modified Capabilities
- `care-rules`: "Slow need decay" is replaced by "Need decay rates" (separate Hunger, Thirst and Fun rates). "Meal fills the tummy" and "Snack adds happiness and weight" gain the full-tummy refusal. "Tuck in and lights out" and "Gentle catch-up after power loss" get scenarios that fit the refusal and the morning. New requirements: a drink adds 50 Thirst and is refused when not thirsty; morning appetite.
- `touch-controls`: "Care meters" (hearts) is replaced by "Care bar meters". New requirement: FEED and DRINK rest after use, with a refilling ring. "Action buttons" points to it, and its "Feed press" scenario names a hungry pet and a ready button.
- `visual-feedback`: "Care rewards sparkle" shows no burst for a refused or resting action; the feeding scenario names a hungry pet.
- `ui-theme`: "Top bar" no longer talks about hearts. "Picture icons for every control" no longer needs the meter hearts (heart particles stay). "Shared candy palette" names the three meter colours.

## Impact

- **Core (hardware-free, `bun native`):**
  - `src/pet.*`: per-need decay intervals and accumulators, used by `update()` and `catchUp()`; new drink amount; a refusal check for meal, snack and drink; `morningAppetite()`.
  - `src/core/care.*`: a helper that says whether a wake time lies between last-seen and now (for the boot case).
  - `src/core/hearts.h` is replaced by a pure meter helper for bar length and colour level.
  - New pure cooldown helper.
- **UI:**
  - `src/ui/hud.cpp`: bars instead of hearts.
  - `src/ui/actionbar.*`: a per-button rest state (greyed-out button plus a coloured progress ring).
  - `src/ui/theme.h`: three meter colours.
  - `src/main.cpp`: wiring for refusal, cooldown, the morning-appetite edge and the boot check.
  - String table: two new texts in NL and EN.
- **Tests:** `test_pet` cases that assume one shared decay interval; `test_hearts` becomes a meter test; new tests for refusal, morning appetite, cooldown and the wake-crossing helper.
- **Saves:** no format change. The decay accumulators and cooldowns are runtime only.
- **Simulator:** the top bar renders the new meters, so `bun run sim:shots` shows them.
- **Docs:** `docs/architecture.md` care section (rates and the new rules), README if it quotes rates.
