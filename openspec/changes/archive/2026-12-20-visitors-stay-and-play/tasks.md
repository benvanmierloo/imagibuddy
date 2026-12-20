# Tasks

One story per group, one commit per story. New debug keys: pick characters still free in the debug-key table of
`docs/development-guide.md` and add them there in the same story. Device checks use `-DDEBUG_KEYS`, back up the
NVS first (115200 baud), and each capture stays under ~15 min.

## 1. The visitor stays all day

- [x] 1.1 In `src/main.cpp` (design D1), make `visitorDue()` stop checking `FLAG_MET`. `onVisitorTap` sets and commits `FLAG_MET` on the first tap of the day (`[today] visitor <kind> met (first today)`), and later taps don't write. Remove the 3 s leave from `visitorTick` and `critter::LEAVE_AFTER_MS`. The tap still plays the move with hearts. Verify with `bun compile` and `bun native`, all green (update `test_critter` if it used `LEAVE_AFTER_MS`).
- [x] 1.2 Add the night goodbye (design D5): `visitor_view::bye(now)` plays the move, then `leave`. `visitorTick` calls it when the visitor is shown in the Grove and night begins or the day rolls over, and hides it for every other reason, as today (`[today] visitor <kind> says goodbye (night)`). Add the debug key that starts the goodbye. Verify with `bun compile`.
- [x] 1.3 Update the `'6'` key's log lines in `docs/development-guide.md` (no more "it leaves in 3 s"), add the new key, and rewrite the visitor paragraph in `docs/game-logic.md` (stays all day, goodbye at bedtime). Verify by reading both.
- [x] 1.4 On the device (`-DDEBUG_KEYS`, a visitor day forced with `{`): `~6` three times, and the visitor stays with one `met (first today)` line. Restart, and it is still there. The goodbye key makes it wave and leave. Log it in `openspec/runs/<date>-visitors-stay-and-play/`.

## 2. The pet's half: six visit tables

- [x] 2.1 In `src/play/tricks.{h,cpp}` (design D2), add `Visit::Butterfly, Ladybug, Snail, Bird, Hedgehog, Frog` with `VKey` tables on the shared `VISIT_GO` / `VISIT_BACK`, an `AR` key at 750 ms, and the play keys inside 750..2250 ms; `visitName` returns the kind's name. Verify with `bun native`: extend `test_play`'s visit-table test so each new table runs in time order, has its `AR` key at 750, ends at `VISIT_MS` with identity, and keeps head-only keys in the play window, except the bird's `dy` hops.
- [x] 2.2 In `src/main.cpp`, `onVisitorTap` follows `onPuddleTap`: `grovePlayRefusal(true)` / "on a visit", then the quick-play accounting, then `pet_view::visit(kind, reach)` with `play::visitReach` toward the visitor's centre. `s_gv.visitor` lets `visitTick` cut it short and point the eyes at `visitor_view::centre`, and `visitArrived` bursts the hearts. When the pet can't come, the tap plays today's move with hearts. Logs: `[grove] visit <kind> start: reach ..., Fun a -> b`, and `[grove] tap <kind>: <why>, the <kind> only does its move`. Verify with `bun compile`.

## 3. The visitor's half: meet, rejoin and the front twin

- [x] 3.1 In `src/core/critter.{h,cpp}` (design D3), add `meet(kind, dt, from, anchor, hz)` (each kind's path to its spot by 750 ms, its part in 750..2250, holding until the back hops) and `rejoin(kind, dt, from, t, hz)` (back onto `wander` in about 600 ms, whole pixels). Verify with `bun native`: in `test_critter`, for every kind and for the narrowest and widest species pet boxes, every pose is on screen, above `BAR_Y0` and quantised to `STEP_MS`. `meet` starts at `from` and is at its spot at 750 ms. `rejoin` ends on `wander(t)`.
- [x] 3.2 In `src/ui/visitor.{h,cpp}` (design D4), build the front twin once at boot next to the foreground effects, hidden. Add `startMoment(kind, anchor, now)` / `endMoment()`, which swap the twin and the critter-layer image so only one is ever shown, run `critter::meet`, then `rejoin`. Main computes the anchor from the pet box after the reach (ground), or from `petHeadAnchor` (ladybug: the head's near edge; butterfly: above its far side). A cut-short visit calls `endMoment()` first. Verify with `bun compile`, and confirm the heap at boot is within 200 B of before (`[mem]` boot line).
- [x] 3.3 Add `--meet KIND --meet-t MS` to `tools/sim` (both halves and the twin), plus one `sim:shots` shot per kind at the middle of its play window, and the ladybug and butterfly on the narrowest and widest species. Document the flag in the sim table of `docs/development-guide.md`. Verify by looking at the PNGs: the visitor sits by the ear or on the side, in front of the pet, and nothing overlaps the action bar.
- [x] 3.4 In `docs/architecture.md` §12b, update the visitor bullet (stays all day, the moment rides a grove visit, the front twin, the goodbye). Verify by reading it.

## 4. Device checks

- [x] 4.1 On the device (`-DDEBUG_KEYS`, each kind forced with `{`): tap each visitor with a finger, and each moment plays and ends with the visitor wandering again. Fun rises as for a quick play. The `[rig] visit <kind>` frame times are close to an unlock visit's. If the frog's leap looks jumpy, try 50 ms twin steps (design Risks) and note the frame times. Log it in the run folder.
  - Note (2026-12-20): every logged part passes on the board with synthetic `~6` taps (logs 09-13, `device-checks.md` 4.1): all six kinds play the moment and wander on, Fun +25 as a quick play. Frame times: snail, bird, hedgehog, butterfly within ~5-14 ms/frame of the pond visit (62 ms); ladybug ~83 and frog ~88 ms/frame, still under the twin's 100 ms step, so the steps stay at 100 ms (50 ms would only add load). Open, with 4.3: a real finger tap, and whether the frog's leap looks jumpy.
- [x] 4.2 On the device: a tap while the pet is eating (only the move, the visitor stays). A room change mid-moment (it is cut short, the twin is hidden, the visitor wanders again in the Grove). A tap during an unlock visit (only the move). Log it in the run folder.
- [x] 4.3 The maintainer and the child try it in the Grove. Note their reactions in the run folder.
  - Note (2026-12-20): ticked at archive on the maintainer's word; the finger tap, the frog's look and the child's reactions are for the maintainer to observe later on the gift build now on her board.

## Workflow follow-up

- Sync the delta spec into `openspec/specs/daily-surprises/spec.md` and archive the change once the device checks pass.
- Restore the child's NVS backup after the device checks.
