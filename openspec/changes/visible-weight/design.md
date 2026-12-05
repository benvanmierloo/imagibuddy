# Design: visible-weight

## Context

- Weight lives in the hardware-free core (`Pet::weight_`, `addWeight`, 10..40, start 20) and is saved per animal in
  the care block. Nothing reads it except the serial log.
- All care timers run on one world clock in `Pet::update()` (paused at night and at grandma's, 1/4 at school, with a
  remainder carried). `Pet::catchUp(worldMs)` applies boot catch-up with a floor on needs. Need accumulators
  (`accum_`, `poopAccum_`) are not saved.
- The rig draws 15 slot `lv_image`s under one container. `PetRig::show()` already sets `scale_x` and `scale_y` per
  image; `RigProportions {body, head, eye}` tween over 0.6 s (smoothstep). At exactly 1.0 every scale is 256 and LVGL
  does a plain blit; any other value is a transformed draw. Architecture §6: scale only per `lv_image`, never on the
  container or a parent.
- Stage proportions are applied in `main.cpp` (`applyStageProfile`, the party tween) through
  `pet_view::setProportions`. `stagePetBox()` (blanket, grove visits) scales the sprite box about the
  feet by `s_bodyScale`.
- A working mock (`PetRig::setBodyWidth`, sim `--width F`) is in the working tree, uncommitted. It proved the look and
  found two rig details: the neck's x offset must widen with the body, and a rider part (the dragon's tail) must move by
  its body-side edge, not its centre.

## Goals / Non-Goals

**Goals:** weight visible as body width on every rig-drawn animal and stage; drift rule in the core under native tests;
the grown-up at normal weight keeps its plain-blit frame cost.

**Non-Goals:** per-weight art; widening the head or any head-attached part; changing the save layout.

## Decisions

### D1. Drift runs on the world clock, in the core
`Pet` gets `WEIGHT_DRIFT_MS = 7200000` (2 h) and a `weightAccum_` that `update()` feeds with the same `worldMs` the
needs use (after the night / grandma early returns and the school slowdown). Each full interval moves weight one step
toward `WEIGHT_START`. `catchUp(worldMs)` does the same in one division (no floor: drift only ever moves toward 20).
No stage factor: babies don't change shape faster.
- *Not saved*, like the need accumulators: a reboot loses at most 2 h of drift progress. Saving it would need a care
  block change and a version bump for no visible gain.
- *Alternative:* real-time drift (ignoring night/school). Rejected: every other care timer uses world time, and a
  sleeping pet changing shape overnight would be surprising.

### D2. The weight → width mapping is pure core code
`care::bodyWidth(uint8_t weight) -> float` in `src/core/care.{h,cpp}`: 10 → 0.85, 18..22 → exactly `1.0f`, 40 → 1.25,
linear on each side, clamped outside 10..40. Native-tested, including that 18..22 return exactly 1.0 (so the rig's
`lroundf(1.0 * 256) == 256` keeps the plain blit). The asymmetric slopes (≈ −0.019 per point below 18, ≈ +0.014 per
point above 22) are intended: the lean side is reached sooner, the round side builds up over several snacks.

### D3. Body width is a fourth tweened proportion
`RigProportions` gains `width = 1.f`; `GROWN_UP`/`BABY` keep 1.0. The tween lerps it with the others. In `update()`
the neck's x offset from the feet is multiplied by `sb * width`. In `show()`, for BODY-attached parts:
- `S_BODY`, `S_DIRT_BODY` (which includes the kick bodies, drawn in `S_BODY`) and any other BODY-attached part whose
  rectangle straddles the feet line (the book) multiply their x position and their `scale_x` by `width`;
- a BODY-attached part off to one side (tail, body-attached ears/crest) keeps its scale and moves by
  `edge * (width − 1)`, where `edge` is its rectangle's edge nearest the feet line, so it stays touching the widened
  body.

*Book (changed during apply):* every book part has the paws or wings that hold it drawn in. Left unscaled (the first
version of this rule), a round pet showed its own arms outside the book's paws and a slim pet's paws hung over the
body. Stretching the straddling book like the body keeps the paws on the arms; the book is at most 25% wider.

HEAD-attached parts are untouched; they hang off the neck, which already moved.
- *Alternative:* the mock's separate `setBodyWidth()` with its own state. Rejected: a stage tween and a weight change
  would need two tween clocks, and the party would snap the width. One tween keeps both smooth and mid-tween changes
  start from the current shape (`from_ = cur_`).

### D4. `pet_view` composes stage and width
`pet_view` keeps the last stage proportions and the last width, and pushes `{body, head, eye, width}` to the rig on
either change. New `pet_view::setBodyWidth(float w, uint32_t tweenMs, uint32_t now)`; `setProportions` keeps the
current width. `main.cpp` calls `setBodyWidth(care::bodyWidth(pet.weight()), …)`:
- with `tweenMs = 0` in `applyStageProfile()` (boot, species swap, sprite→rig);
- with `tweenMs = 600` in the existing "care-state changed" block when `weight` changed (snack, play, drift).

The snack widening therefore starts at the snack tap and runs during the eat animation; that reads as "filling out".

### D5. The pet's box follows the width
`stagePetBox()` additionally scales its x extent about the feet x by the current width, so the blanket covers a round
pet and the grove-visit placement uses the drawn shape. It reads the width target (not the tweening value): these
consumers already use the stage target. *Found during apply:* the bath uses `petBox()` (the full grown-up sprite box)
and the catch game hits the mouth, so neither ever used the stage box and neither follows the width.

### D6. Panda shoulders are fixed in the cut, not the rig
At 1.25 the panda's neck fill and shoulder outline (the strip `[base]` adds under the chin: `neck_top_y`, `body_top_y`,
`neck_inset`) stick out beside the head. Fix in `tools/parts/panda.toml` (lower `body_top_y`/`neck_top_y` or raise
`neck_inset` so the hidden strip is narrower) and re-cut. Check every species at 1.25 in the sim; any other animal
showing it gets the same treatment. *Alternative:* cap the width per species. Rejected: one rule for all animals is
simpler and the cut is the real cause.

### D7. Frame-time budget for a widened grown-up
A widened body is a transformed draw on the biggest part. The baby already pays this, inside its 33 ms budget; a round
grown-up gets the same budget (spec "Rig frame time"). The 18..22 dead zone keeps the most common state on the plain
blit. Measured with the debug sweep on the board.

*Metric (changed during apply):* in December the snow decor alone makes the whole refresh ~19 ms, and a grown-up panda's
whole refresh is ~44 ms even at width 1.0 (an older scene cost, `openspec/runs/2026-12-04-glow-up/frame-time-regression.md`).
The rig limits therefore apply to the pet's own cost: the average refresh minus the same scene with the pet hidden
(`a`), with the season decor off (`1`). Measured 2026-12-05 (grown-up proportions via `Y`): panda 19.9 ms at 1.0 and
20.2 ms at 1.25; widening adds no measurable cost.

## Risks / Trade-offs

- [Scaled body draws slower than budget at 1.25 on the grown-up] → measure first (task); if over, fall back to
  nearest-neighbour (`antialias` off) for the body slot only, or lower the max width to 1.2.
- [Stretched pixel art shows uneven doubled columns] → acceptable at ≤ 1.25 in the mock; nearest-neighbour keeps edges
  crisp. Re-check after the panda re-cut.
- [A weight change during the growing-up party restarts the tween from the current shape] → smooth by construction
  (`from_ = cur_`); the party's own tween continues to its stage target with the new width.
- [Body-image message for a 9-year-old] → no number or word, no emotion tied to it, drift back toward normal, and the
  round pet stays happy. The maintainer reviewed the mock and chose the range.

## Migration Plan

None: the save layout is unchanged, existing weights (10..40) simply start showing. A pet saved at weight 40 shows
round on first boot and drifts back. Rollback = revert; weight stays saved as before.
