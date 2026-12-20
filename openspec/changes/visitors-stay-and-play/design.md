# Design

## Context

See proposal.md for the why. The current visitor (fresh-days-and-wardrobe D7) works like this:

- `ui/visitor` owns one `lv_image` in the Grove's critter layer, behind the pet. Its paths come from the pure
  `core/critter` (`wander`, `move`, `leave`), in whole pixels on 100 ms steps (architecture §6 invariant 11).
- `main` owns the gate and the meeting. `visitorDue()` drops the visitor once `FLAG_MET` is set.
  `onVisitorTap` plays its move and bursts hearts. `visitorTick` saves `FLAG_MET` 3 s later
  (`critter::LEAVE_AFTER_MS`) and calls `visitor_view::leave`.
- Grove visits to the pond, swing and treehouse (grove-and-rooms D11) are the model for "the pet goes
  somewhere and plays". `onGroveTap` / `onPuddleTap` check `grovePlayRefusal(true)`, do the quick-play
  accounting (`careStar(CARE_PLAY)`, `pet.play()`, `careNote(Play)`) and start `pet_view::visit(kind, reach)`.
  That is a keyframe overlay (`play::visitPose`, `VKey` tables) with shared go and back hops, a play window
  from 750 to 2250 ms that opens with a `POSE_ARRIVE` key, and `VISIT_MS` = 3100. `visitTick` cuts a visit
  short when something needs the pet. `visitArrived` runs at the arrive cue.
- A visit's reach is `play::visitReach`: half the way to the target, at most `VISIT_REACH_MAX` (48 px), with the
  pet's box kept on screen.
- The ground lane (x 2..62) lies left of the pet's box (x 85..234). The butterfly's air lane (x 236..318,
  y 40..85) lies to its right. Both are behind the pet.

## Goals / Non-Goals

**Goals:**
- Reuse the grove visit machinery for the pet's half of the moment, so the one-pet-writer rule, the cut-short
  rules and the quick-play accounting stay as they are.
- Keep the visitor's motion pure and native-tested (`core/critter`), like its wander, move and leave.
- No new save data, no new heap at runtime, no new per-frame invalidation beyond what a visit already costs.

**Non-Goals:**
- No visitor book or collection (not decided).
- No new texts. The moment has no banner or caption.
- No change to how the day's visitor is picked, or to the morning dream.

## Decisions

### D1: Met on the first tap, and the visitor stays

`visitorDue()` stops checking `FLAG_MET`. A visitor day keeps its visitor until the night window or the day's
end. `onVisitorTap` sets `FLAG_MET` and commits on the first tap of the day, not 3 s later, and logs
`[today] visitor <kind> met (first today)`. Later taps don't write. `critter::LEAVE_AFTER_MS` and the 3 s
leave go away. `FLAG_MET` keeps its meaning ("tapped today"), so `today::dreamFor` and the `"today"` blob
are unchanged.

*Alternative:* count it as met only after a full moment with the pet. Rejected: a sick or sleepy pet would
then never "meet" it, and the dream would lose it for a reason the child can't see.

### D2: The pet's half is a grove visit with one table per kind

`play::Visit` gains six kinds: `Butterfly`, `Ladybug`, `Snail`, `Bird`, `Hedgehog`, `Frog`. Each gets a `VKey`
table on the shared `VISIT_GO` and `VISIT_BACK`, so `VISIT_MS`, the arrive cue and the identity end key are
the same as for the unlocks. Each table's play window (750..2250 ms) is that kind's moment for the pet:

- butterfly: the head tilts up toward it and turns, then a grin with ear flicks;
- ladybug: a giggle, with quick head rocks, a grin and the eyes shut, ear and tail flicks;
- snail: slow head bobs (the race), then a grin;
- bird: three small whole-pet hops in place (`dy` keys, like the go hops);
- hedgehog: the head leans down to look ("O"), then the ears go up and it grins (peekaboo);
- frog: a crouch (head down) under each of the frog's two leaps, then a grin.

`onVisitorTap` follows `onPuddleTap`: `grovePlayRefusal(true)` (plus "on a visit"), then the quick-play
accounting, then `pet_view::visit(kind, reach)` with `reach = play::visitReach(..., visitor centre x, ...,
VISIT_REACH_MAX)`. `s_gv` gains a `visitor` flag beside `puddle`. That way `visitTick` cuts the moment short
for the same reasons, and `visitArrived` bursts the hearts. While the moment plays, `visitTick` points the
eyes at `visitor_view::centre`. When the pet can't come, the tap does today's move with hearts, and the
visitor stays.

*Alternative:* a separate "meet" overlay in `pet_view`. Rejected: it would be a second pet writer path, with its
own cut-short rules to keep in step.

### D3: The visitor's half is a pure meet path in core/critter

`core/critter` gains:

- `Pose meet(kind, dt, from, anchor, hz)`, the moment `dt` ms after the tap. It goes from `from` to its
  meeting spot by the arrive time (750 ms), plays its part in the play window, and holds there until
  the back hops start (2250 ms). The ground critters walk or hop to their spot; the butterfly flies. The parts
  are:
  - butterfly: a loop around the head, then it settles by the ear;
  - ladybug: it climbs from the ground up onto the side;
  - snail: it creeps a few pixels ahead of the pet (it wins);
  - bird: three hops in step with the pet's;
  - hedgehog: a curl, shown with frame swaps and a 2-3 px squat, never scaled;
  - frog: it leaps over the pet's head to the far side and back, two arcs.
- `Pose rejoin(kind, dt, from, t, hz)`, from where the moment left it back onto its `wander` path at loop time
  `t`, in whole-pixel steps over about 600 ms. The wander runs on the absolute clock, so the visitor has to
  walk back to where its path now is.

`main` hands `ui/visitor` the anchor when the moment starts:

- ground critters: the body's near edge after the reach (`petBodyBox`, the rig's body slot; the pet box when the
  rig has none), on the grass;
- the ladybug: up the body's near side to a perch on its side, or on the near cheek of a head wide enough for it
  (`petHeadAnchor`), never over the face;
- the butterfly: over the head to its far side, settling on the outer part of the head's top.

(Changed during apply: the first cut used the pet box and the head only, and the sim shots showed the critters far
from thin animals and the ladybug floating or covering a baby's face, so the body box was added to the anchor.)

These come from the live pet box and the head anchor, not from per-species numbers (invariant 2). Every pose
stays inside the screen and above the action bar (`BAR_Y0`). `test_critter` checks that for every kind, for the
narrowest and widest species boxes.

### D4: A front twin for the moment

The visitor lives in the critter layer, behind the pet. That is right for wandering, but "settles by the ear"
and "climbs onto the side" need it in front. `ui/visitor` builds a second `lv_image` once at boot, next to the
foreground effect objects (in front of the pet), with the same picture source and hidden. For the moment it
shows the twin and hides the critter-layer image. When the moment ends (or is cut short) it swaps back. Only one
of the two is ever shown, so the invalidated area stays one small box. Nothing is created or deleted at
runtime (invariant 4), and there is no opacity or scale (invariant 12).

*Alternative:* `lv_obj_move_foreground` on the one image. Rejected: the pet is not in the Grove tile, so the
image can't move in front of it without being re-parented, and re-parenting at runtime is the kind of tree
change the invariants avoid.

### D5: Goodbye at the night window

`visitorTick` tells the two "no visitor" cases apart:

- **Night begins** while the visitor is shown in the Grove (`pet.night()` turns true, or the day rolls
  over): it calls `visitor_view::bye(now)`, which plays the move and then the existing `leave`.
- **Anything else** (away, school, asleep, egg, picker, another room): it hides, as today.

A moment in progress when night begins is cut short first (the pet is put to bed anyway). Logged as
`[today] visitor <kind> says goodbye (night)`.

### D6: Look-check and debug

- `tools/sim` gains `--meet KIND --meet-t MS`, which renders the moment at a time, both halves, with the front
  twin. `sim:shots` adds one shot per kind at the middle of its play window, plus the narrowest and widest
  species for the ladybug and butterfly anchors.
- The `'6'` debug key (tap the visitor) goes through the same path, so it starts a moment.
- A new debug key (a letter still free in the debug-key table of `docs/development-guide.md`) starts the
  night goodbye, to check it without waiting for bedtime.

## Risks / Trade-offs

- [A frog leap at 10 fps looks jumpy (two ~150 px arcs in 1.5 s)] → the moment may step the twin every 50 ms
  while the pet's box is already redrawing (the go and back hops redraw it anyway). Decide from the sim and
  the device, and measure the frame time with the `[rig] visit <kind>: frames ..., renders ...` line.
- [The head-anchor meeting spots look wrong on some species (the giraffe's long neck, the flamingo)] → the sim
  shots for all species, and a per-kind offset clamp in `critter::meet`. No species literals.
- [Unlimited moments make Fun easy to fill] → the same as unlock visits today, which the care-star pacing
  already limits. Fun is not a currency, so nothing to exploit.
- [Cut short mid-moment (a room change) leaves the twin shown] → `visitTick`'s cut-short path calls
  `visitor_view::endMoment()` before anything else, and native tests cover the critter side. The device check
  includes a room change mid-moment.

## Migration Plan

No save change. Flashing the new firmware is the whole migration: a visitor already met today shows again after
the update. Rollback is flashing 1.1.0.
