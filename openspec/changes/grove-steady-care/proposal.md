# Proposal

## Why

On 2026-12-06 a morning feed, a drink and a quick play (about a minute) left the panda with three gold stars (bowl, ball and soap), which is a good-care day. Two things allow that:

- **Every star is a single tap.** A meal, any play, a bath or a tuck-in each earns its star at once, whether or not the pet needed it. So three stars take three taps in one sitting.
- **A star doesn't care whether the pet needed it.** The device log (task 0.1) shows all three stars (tummy, fun, clean) were earned on 2026-12-06 after the 07:00 wake time, and the day itself rolled over correctly. The soap star was a bath completed that day.

A separate hole remains: the grove day changes at the wake time, so care before 07:00 joins yesterday's open day. It wasn't the cause here, but this change closes it too (the 03:00 day change).

An earlier version of this change kept the four stars and split them into morning and evening halves. That works, but the rules (half stars, a midday split) got harder to explain than the problem. The simpler idea: **count the times the child met a real need.** The pet's needs already refill slowly, so needed care cannot be done six times in one sitting. Care spreads over the day without any clock rules.

## What Changes

- **A star for each care that meets a need.** Care earns a star when the meter it fills was not green (below 60, yellow or red):
  - a meal (tummy);
  - a drink (thirst);
  - a play (fun): quick play, a kick, a grove visit, a cuddle session or a finished game;
  - a finished bath (clean).

  The first tuck-in of the night earns a star too, because bedtime itself is the need. Care on a green meter still happens as usual, but no star pops. Snacks, books and medicine earn no star.
- **One star per kind of care per hour.** A very low need can take two plays or two baths to turn green. Only the first one in an hour earns a star, so one sitting gives at most five stars.
- **Six stars make a good-care day.** This replaces "3 of 4 stars". **BREAKING** (a game rule).
- **The star bar shows six plain stars that fill up gold.** The sixth carries the flower mark. The four pictures (bowl, ball, soap, moon) go.
  - A tap on the bar goes to the room for what the pet needs most now: Bedroom at bedtime, otherwise the room of the lowest non-green meter. It does nothing when everything is fine.
- **The grove day changes at 03:00** instead of at the wake time, or at the wake time if that is earlier. A tuck-in after midnight still counts for that evening, and breakfast always starts the new day. A tuck-in between 03:00 and the wake time earns no star.
- **Unchanged:** levels and unlocks, the reveal, one grove per animal, "a quiet day is never a failure" and "nothing is ever taken away".

**The effect.** This morning's minute gives 2–3 stars: the meal, the drink, and the play if Fun was low. A good day needs care again after school or in the evening.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `grove-progression`: what earns a star, the pacing, the good-care day (6 stars), the star bar, the 03:00 day change, and the requirements that quote star counts (swap, ball, power loss, device fit).
- `world-rooms`: the Grove bar shows the six-star bar, and a tap on it goes to the room for the pet's biggest need instead of a per-star room.

## Impact

- `src/core/grove.{h,cpp}`:
  - a star count instead of star bits;
  - the "counts" rule (need below 60; tuck-in first of the night and not in the early morning);
  - an hourly pacing per kind (`Pacing`, RAM only, per animal);
  - the good-care day at 6;
  - the 03:00 day start;
  - converting a saved record from the old star bits.

  The rules stay pure and get native tests in `test/test_grove`.
- `src/io/grove_save`: same v1 layout and size. The count lives in the upper four bits of `stars`, and the old bits are converted at load. No version bump, and older firmware still reads the record.
- `src/main.cpp`: `earnStar` becomes `careStar(kind, needBefore)` at the existing hooks; the tuck-in check; `groveToday` passes the 03:00 day start; the bar's tap target; a debug key that clears the pacing.
- `src/ui/stars.{h,cpp}`: six smaller plain stars and a count; one tap target. `tools/sim/app.cpp` and the sim shots follow.
- The four `icon_star_*_14` pictures are no longer used. Their entries are dropped from `tools/ui_icons.py` and the icons regenerated (`bun run icons`).
- Docs: `README.md` (grove paragraph), `docs/architecture.md` (§12b, the `grove` NVS row), `docs/development-guide.md` (debug key).
