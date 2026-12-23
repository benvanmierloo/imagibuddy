# Tasks

## 1. Texts

- [x] 1.1 In `src/core/text.{h,cpp}`, change `MsgGrandma` to "On holiday at grandma's! Tap HOME" / "Op vakantie bij oma! Tik op THUIS" and add `HomeFromGrandma` after `IdeaPresent`: "It was fun at grandma's!" / "Het was leuk bij oma!". Add a test in `test/test_text` with both texts in both languages (exact strings, and the banner text at most 47 bytes); verify with `bun native`, all green

## 2. Coming home

- [x] 2.1 In `src/main.cpp`, move the shared steps of `BTN_HOME` and the debug key `H` into one helper, and add the welcome banner with hearts when the pet was at grandma's and is `Home` after `callHome()` (design D3, D4); verify that `bun compile` succeeds
- [x] 2.2 In `docs/game-logic.md`, "Sick and grandma's": the pet is told to be on holiday there, and tapping the house brings it home with a welcome; also name holiday mode as the other way there; verify by reading the table against the spec
- [ ] 2.3 On the device with `-DDEBUG_KEYS`: `A` (off to grandma's) shows the holiday message on one line in Dutch and in English; the house button brings the pet home with the banner and hearts, once. In school hours, `A` and then the house shows the school message and no banner. Home early from school shows no banner. Check that there is no `[fx] banner queue full`, and save the short capture under `openspec/runs/`
  - Note (2026-12-23): every case passes on serial, see `openspec/runs/2026-12-23-welcome-home/`. Open: the look on the screen (one line in both languages, the banner and hearts), listed there under "By eye".

## Workflow follow-up

- Archive the change and sync the delta into `openspec/specs/care-rules/spec.md`.
- Make the "holiday at grandma's" clip for social media.
