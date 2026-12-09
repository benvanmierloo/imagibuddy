# Design

## Context

`life::eggStep(r, remMs, elapsedMs, taps)` runs from `eggTick` about every 250 ms (`EGG_STEP_MS`). Today it
adds 1 passive point per `EGG_PASSIVE_MS` (5 s), using `remMs` as the passive remainder. It also adds
`EGG_TAP_PTS` (2) per tap, capped at `elapsedMs / EGG_TAP_GAP_MS + 1` taps per call, and tap points are
capped in total at `EGG_TAP_CAP` (60). `onEggPress` counts every press and wobbles the egg right away;
`eggTick` hands the count to `eggStep` and resets it.

## Goals / Non-Goals

**Goals:** warmth from taps only, 50 counted taps (2 points each, 100 total), and a strict limit of 2
counted taps per second that holds whatever the step rate is. The rule logic stays in the hardware-free
core and is covered by `bun native`.

**Non-Goals:** no change to the egg art, wobble, cracks, hatching moment, save layout or the power-saving
behaviour around the egg.

## Decisions

- **The tap limit becomes a credit, carried in `remMs`.** Each call adds `elapsedMs` to `remMs` and caps it
  at one `EGG_TAP_GAP_MS` (500 ms). Each counted tap spends 500 ms of credit; taps without credit are dropped.
  This gives at most one counted tap per 500 ms with steps of any length, and a pause banks at most one
  tap, so you can't save up taps. The old `elapsed / gap + 1` formula would let 4 taps a second through
  with 250 ms steps (the `+1` alone allows one per step). A step rate of exactly 500 ms without the `+1`
  would also work, but it would tie the rule to `main.cpp`'s timing. `remMs` stays runtime-only and starts
  at 0 on the egg screen, so a tap in the first ~0.5 s after the egg appears may not count. That's harmless.
- **`EGG_PASSIVE_MS` and `EGG_TAP_CAP` are removed.** With no passive warmth, a cap below 100 would stop
  the egg from ever hatching. The `tapPts` field stays in `LifeRec` (saved layout, 40 B, `static_assert`) and
  keeps counting tap points. `sanitize` caps it at `warmth` instead of the removed constant.
- **`eggTick`'s "full egg waits in the dark" path is left as is.** The egg can only fill from taps now, so
  the screen is always lit when that happens. The path is harmless and stays as a guard.

## Risks / Trade-offs

- [An old save mid-egg] → its warmth carries over and the child finishes it with fewer taps. That's fine
  for a one-time gift.
- [A child taps steadily faster than 2/s and feels the extra taps are ignored] → every press still wobbles
  the egg, and the cracks show progress. On-device check: hatch time and feel with fast and calm tapping.
