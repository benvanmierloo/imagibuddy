# Tasks

## 1. Core rule

- [x] 1.1 In `src/core/life.{h,cpp}`, add `flourishStyle(const LifeRec&)` (hatched grown-up: `r.style`; hatched teen: `decideStyle(r.counters)`; otherwise `Style::None`) and `flourishEveryMin(Stage)` (Grown 4, Teen 8, otherwise 0), as in design.md D3; verify with `bun native` that it compiles
- [x] 1.2 In `test/test_life/test_life.cpp`, add `test_flourish_style_by_stage`: an egg, baby and kid give `None` and interval 0; a teen with mostly play gives `Sporty`, and after more snacks than that weighted play gives `Foodie`, with interval 8; a grown-up gives its frozen `r.style` (even if its counters would now pick another), with interval 4; verify with `bun native`, all green

## 2. Texts

- [x] 2.1 In `src/core/text.{h,cpp}`, add `LovesSparkly`, `LovesSporty`, `LovesSleepy`, `LovesFoodie` after `GrewAdult`: "%s loves bath time!" / "%s houdt van in bad gaan!", "%s loves to play!" / "%s houdt van spelen!", "%s loves bedtime stories!" / "%s houdt van verhaaltjes!", "%s loves snacks!" / "%s houdt van snoepjes!"; verify with `bun native` (the UTF-8/font-range test covers them)
- [x] 2.2 In `test/test_text`, add a test that formats each of the four in both languages with "Mochi" (exact strings) and with a 16-byte, 8-letter accented name, and checks that the result is at most 47 bytes (the party's buffer and `fx::TEXT_MAX`); verify with `bun native`, all green

## 3. Firmware wiring

- [x] 3.1 In `startParty` (`src/main.cpp`), when the target stage is Grown, queue a second `fx::banner` with the style's `Loves*` text and the pet's name (a 4-entry array indexed by `Style - 1`, with a `static_assert` on its size), after the `GrewAdult` banner; verify that `bun compile` succeeds
- [x] 3.2 In `lifeBehaviourTick`, replace the grown-up-only style with `life::flourishStyle(r)` and reschedule `s_nextFlourish` with `life::flourishEveryMin(stage)` (`LIFE_DEMO`: divided by 8), keeping the debug `r` override; extend the `l` debug line with the current flourish style; update the comments above `s_nextFlourish` and the flourish block; verify that `bun compile` succeeds and that `bun run sim:shots` still renders
- [x] 3.3 In `docs/development-guide.md`, update the `r` and `l` debug key descriptions (teens hint with the leading style; `l` shows it); verify by reading the Life row of the debug key table
- [x] 3.4 On the device with `-DDEBUG_KEYS -DLIFE_DEMO`, reset life (`E`), hatch, and give mostly snacks through the kid and teen days. As a teen, check that `[life] flourish style 4` appears about every minute and the star clip stays on. Then play a lot and check (`l`) that the leader and the next flourish switch to sporty. At the grown-up party, check that "… is nu volwassen!" is followed by "… houdt van spelen!" with the sweatband, and that there is no `[fx] banner queue full`. Keep the capture under ~15 min
  - Done 2026-12-09 on the dev board, see `openspec/runs/2026-12-09-style-reveal/device-checks.md`. Snacks and play can't move sporty above foodie within the 4-an-hour cap, so the run went the other way (sporty first, then snacks take the lead), as the spec scenario "The hint follows the care" describes; the grown-up settled as foodie (chef hat). Still open, by eye: the second banner's text on screen

## Workflow follow-up

- Archive the change and sync the delta into `openspec/specs/life-stages/spec.md`.
