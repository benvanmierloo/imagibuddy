# Proposal

## Why

Hatching takes 3–8 minutes today and happens even if nobody touches the egg. That is too long for a child
waiting to meet their pet, and an egg that hatches on its own takes away the feeling that the child hatched
it. Hatching should be short and earned: about a minute of tapping, and nothing without it.

## What Changes

- The egg gains warmth only from taps. An untouched egg waits and never hatches on its own (no passive
  warmth while the device is on).
- 50 counted taps hatch the egg. At most 2 taps per second are counted, so the fastest hatch is about
  25 s. A calm child tapping about once a second takes about a minute.
- Every press still wobbles the egg, including taps beyond the counting limit.
- Unchanged: cracks at about one third, two thirds and nine tenths, warmth saved across power loss, the egg
  screen blocking the care buttons and picker, and the hatching moment.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `life-stages`: "Egg warms and hatches" changes from time plus capped taps (3–4 min with taps, 8–10 min
  untouched) to taps only (50 counted taps, at most 2 a second, no hatching untouched).

## Impact

- `src/core/life.{h,cpp}`: egg constants and `eggStep` (no passive warmth, tap-rate limit, no tap cap).
  The saved `LifeRec` layout stays the same.
- `src/main.cpp`: comments on the egg step state only.
- `test/test_life/test_life.cpp`: the egg timing test.
- No art, UI or save-format change.
