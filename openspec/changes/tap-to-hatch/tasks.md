# Tasks

## 1. Core rule

- [x] 1.1 In `src/core/life.h`, remove `EGG_PASSIVE_MS` and `EGG_TAP_CAP`, set `EGG_TAP_GAP_MS = 500`, and update the `eggStep` and `tapPts` comments (`remMs` is now the tap credit); verify with `bun native` that it compiles
- [x] 1.2 In `src/core/life.cpp`, make `eggStep` tap-only, using the credit limit from design.md (add `elapsedMs` to `remMs`, cap it at one gap, spend one gap per counted tap, drop the rest), and make `sanitize` cap `tapPts` at `warmth`; verify with `bun native`
- [x] 1.3 Replace `test_egg_cannot_hatch_faster_than_tap_cap` in `test/test_life/test_life.cpp` with tests for: tapping on every 250 ms step hatches after exactly 50 counted taps in about 25 s, with 3 cracks; calls with no taps never add warmth (e.g. 1 h of steps); a burst of 50 taps in one call counts at most one; a long pause banks only one tap; verify with `bun native`, all green

## 2. Firmware wiring

- [x] 2.1 In `src/main.cpp`, update the comments on `s_eggRem` ("tap-rate credit") and `EGG_STEP_MS`, leaving behaviour unchanged; verify that `bun compile` succeeds
- [x] 2.2 On the device, start a new egg (serial `E`). Leave it untouched for about 2 min and check that no warmth or cracks are logged. Tap fast and check that it hatches after about 25 s. Then start another egg, tap about once a second and check that it hatches in about a minute, with three cracks logged on the way

## Workflow follow-up

- Archive the change and sync the delta into `openspec/specs/life-stages/spec.md`.
