# Proposal

## Why

The child's feedback on 1.1.0: "the visitors only stay for a very short time… what do they do? I can't do
anything with them." A tap is the only thing to do with a visitor, and that tap sends it away: it does its
move, the pet sends a few hearts, and 3 seconds later it leaves for the day. The thing a child does first
is the thing that ends the fun. The maintainer approved a mockup of the fix (artifact
`7beb51d4-007f-4305-b6d8-67132a492ac0`).

## What Changes

- **The visitor stays all day.** A tap no longer sends it away. The visitor stays in the Grove while the pet
  is home and awake, until the night window or the end of the day, however often it is tapped. When the
  night window starts while it is on screen, it does its move as a goodbye wave and leaves by the nearest
  edge. The first tap of the day still counts as meeting it, so the morning dream is unchanged. A restart
  no longer makes a met visitor disappear.
- **The pet plays with it.** When the pet is free to visit (awake, well, home, idle: the same rule as for the
  pond, swing and treehouse), a tap on the visitor starts a short moment together. The pet hops over and the
  visitor comes to meet it, they play one moment that fits the critter, then the pet hops back and the
  visitor goes on wandering:
  - butterfly: it flutters around the pet's head and lands near its ear;
  - ladybug: it climbs up onto the pet's side, and the pet giggles;
  - snail: a slow race, and the snail wins;
  - bird: they hop together, three hops;
  - hedgehog: it rolls up into a ball and pops out again (peekaboo);
  - frog: leapfrog, it jumps over the pet and back.

  The moment ends with hearts and counts as a quick play, exactly like a visit to an unlock or the puddle.
- **When the pet can't come** (asleep, sick, eating, busy, or already on a visit), a tap does what it does
  today: the visitor does its own move and the pet looks at it with a few hearts. The visitor stays.
- **During its moment the visitor draws in front of the pet**, so it can sit by the pet's ear or on its side.
  The rest of the time it stays in the critter layer, behind the pet.

Not in this change: a visitor book (a collection of the visitors met). It was offered as a later extra and is
not decided.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `daily-surprises`: "The visitor" changes: it stays all day, and a restart no longer drops a met visitor.
  "Surprise texts and pictures" changes so the visitor may draw in front of the pet during its moment. Three
  requirements are added: "Playing with the visitor" (the moment, counted as a quick play), "A visitor the pet
  can't play with" (only its move), and "The visitor's goodbye" (at the night window).

## Impact

- `src/main.cpp`: `visitorDue` no longer drops a met visitor; `onVisitorTap` and `visitorTick` start and run
  the moment (quick-play accounting like `onPuddleTap`), mark it met on the first tap, and send the goodbye at
  the night window.
- `src/core/critter.{h,cpp}` (and `test/test_critter`): each kind's path to the meeting point, its moment, and
  the way back to wandering, in whole pixels on 100 ms steps.
- `src/play/tricks.{h,cpp}` (and `test/test_play`): six new visit tables, one per visitor kind, on the shared
  go/back hops.
- `src/ui/visitor.{h,cpp}`: the moment, and a front twin image in the foreground layer for while it plays.
- `tools/sim`: a flag for the moment, for look-check shots of each kind.
- Added during apply: `src/rig/pet_rig.*` and `src/anim/pet_view.*` (`petBodyBox`, the body slot's box, so the
  meeting spots follow the body of thin animals, not the pet box), and `src/ui.cpp` (`ui::roomChanged` hides the front
  twin when the Grove is left).
- `docs/game-logic.md` (the visitor paragraph) and `docs/architecture.md` (the visitor bullet in §12b).
- No new save data: the `"today"` blob keeps its layout, and `FLAG_MET` keeps its meaning (met = tapped once
  today).
