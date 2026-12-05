# Proposal: visible-weight

## Why

Weight is tracked, saved and clamped (snack +2, play −1, 10..40), but nothing shows it: it only appears in the serial
log. kind-care-rules left it "without consequence yet" for hatch-and-grow and candy-redesign to give it meaning, and
neither did (the foodie/sporty styles count snacks and play themselves). A sim mock (body 0.85 / 1.00 / 1.25 wide)
showed that a gently slimmer or rounder body reads well on every cut animal and stays cute, so weight gets a look
instead of being removed.

## What Changes

- **Weight shows as body width.** The pet's body (never its head) is drawn narrower or wider with its weight: weight 10
  → 0.85, 18..22 → exactly as cut, 40 → 1.25, in a straight line in between. Parts that ride on the body (tail, book,
  dirt) stay attached. The change animates like the stage proportions do, so a snack visibly "fills the pet out".
  Weight is never shown as a number or a word, and a rounder or slimmer pet is never sad about it.
- **Weight drifts back toward 20.** Every 2 hours of world time, weight moves 1 step toward 20. The world clock already
  pauses at night and at grandma's and runs at 1/4 at school, so a treat-heavy day fades over about a day of awake time.
  Boot catch-up applies the drift too.
- **Rig: a body-width axis.** The rig gets a fourth proportion, body width, tweened with the other proportions. Only the
  body slot, its dirt overlay and the held book are stretched sideways; a part riding on the side of the body keeps its body-side edge glued to
  the widened body. The pet's box (blanket, bath, catch zone, grove visits) follows the width.
- **Frame time.** A widened or narrowed body is a scaled draw. The grown-up budget for that case is set to the baby
  budget, and weights 18..22 keep the grown-up's plain-blit path.
- **Panda shoulders.** At 1.25 the panda body's top corners, normally hidden behind the head, poke out beside the chin.
  The panda's body cut is trimmed so that no longer happens.
- **Simulator:** a `--width F` flag and a weight look-check in `sim:shots`.

## Capabilities

### New Capabilities
_(none)_

### Modified Capabilities
- `care-rules`: adds "Weight drifts back toward the start" and "Weight shows as body width" (never a number or word). The existing "Weight" requirement is unchanged.
- `pet-rig`: "Adjustable proportions" gains a body-width axis; "Rig frame time" covers a widened or narrowed grown-up.

## Non-goals

- No number, scale, weigh-in, word or badge for weight anywhere, and no emotion or need tied to it.
- No change to how weight is earned (snack +2, play −1) or to its range and start value.
- No new art per weight; the same parts are stretched.
- Weight does not feed the style choice (foodie/sporty keep their own counters).

## Impact

- `src/pet.{h,cpp}`: drift accumulator and drift step in `update()` and `catchUp()`; constants.
- `src/core/`: the pure weight → body-width mapping (native-tested).
- `src/rig/pet_rig.{h,cpp}`: `RigProportions::width`, body-only stretch, rider edge anchoring, neck offset.
- `src/anim/pet_view.{h,cpp}`, `src/main.cpp`: compose stage proportions with the width; re-apply on weight change, stage
  change and species swap; widen `stagePetBox()`.
- `tools/parts/panda.toml` → re-cut `src/art/panda_parts.{c,h}`.
- `tools/sim/` (flag + shots), `test/test_pet/` (drift, catch-up drift, mapping).
- Save format unchanged: the drift accumulator is not saved (like the need accumulators).
