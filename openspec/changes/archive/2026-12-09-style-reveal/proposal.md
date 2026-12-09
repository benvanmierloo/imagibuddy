# Proposal

## Why

A grown-up's style (sparkly, sporty, sleepyhead, foodie) comes from how the child cared for it as a baby, kid
and teen, but nothing on screen says so. The grown-up party reads "Bao is nu volwassen!" and a hat appears.
The child can't see why it is a chef hat and not a sweatband, so the result feels random instead of earned.
The outcome should stay a surprise, but the child should be able to understand it afterwards, and get a small
hint before it settles.

## What Changes

- **The grown-up party explains the style.** After "Bao is nu volwassen!", a second banner names what the pet
  loves, matching the care that counted for it:
  - sparkly: "Bao houdt van in bad gaan!" / "Bao loves bath time!"
  - sporty: "Bao houdt van spelen!" / "Bao loves to play!"
  - sleepyhead: "Bao houdt van verhaaltjes!" / "Bao loves bedtime stories!"
  - foodie: "Bao houdt van snoepjes!" / "Bao loves snacks!"
- **Teens hint at their style.** On teen days (5–6), the pet now and then does the idle flourish of the style
  it is heading for (sparkle, hop, yawn or snack bubble), less often than a grown-up does. It wears no style
  accessory yet. The hint follows the care: if another style takes the lead, the hint changes with it.
- Unchanged: how style counters count, the weighting and tie order, when the style settles, the gifts, the
  grown-up flourish and its timing. No meters, numbers or style screen are added.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `life-stages`: two added requirements. "Grown-up party names the style" adds the second banner at the
  grown-up party. "Teens hint at their style" adds the leading style's flourish for teens (rarer than a
  grown-up's, no accessory). The existing party and style requirements are unchanged.

## Impact

- `src/core/life.{h,cpp}`: a pure helper for the style a pet shows a flourish for (settled style for a
  grown-up, current leader for a teen, none otherwise) and the flourish interval per stage.
- `src/core/text.{h,cpp}`: four new text entries (NL/EN), one per style.
- `src/main.cpp`: `startParty` queues the second banner for a grown-up; `lifeBehaviourTick` uses the helper;
  the `l` debug key also logs the current leader.
- `test/test_life`, `test/test_text`: the helper, the interval and the new texts.
- `docs/development-guide.md`: the `r` and `l` debug keys mention teens.
- No art, save-format or care-rule change.
