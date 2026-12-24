# Tasks

One group is one story and one commit. On the child's own board, back up the saves (NVS) first and write them back
afterwards.

## 1. The release and hold rules

- [x] 1.1 Add `src/core/tap.{h,cpp}` with `ReleaseJudge` and `HoldTracker` (design D1, D7) and add it to the native build filter; verify with `bun native` that it compiles
- [x] 1.2 Add `test/test_tap`: release inside, outside and in the 8 px margin; press elsewhere and lift on the box; one 150 px jump on lift; a real slide of several samples; a hold with a 100 ms dropout, a hold with a 200 ms dropout, a hold that began outside, a hold let go at 2 s; verify with `bun native`, all green
- [x] 1.3 Add `src/ui/taps.{h,cpp}` (`onTap`, pressed look removed while the finger is outside); verify with `bun compile`

## 2. Covering screens act on release

- [x] 2.1 Use `taps::onTap` for the picker's tiles, back and more, the wardrobe's tiles and side buttons, and the games' close button (`src/main.cpp`, `src/ui/wardrobe.cpp`, `src/ui/gameshell.cpp`); verify with `bun compile`, and on the device that each acts on lift and that sliding off does nothing
- [x] 2.2 Use it in the `button()` helpers of `src/setup/grownups.cpp` and `src/setup/setup_mode.cpp`, leaving the erase hold and the gear hold alone; verify on the device that the settings question reacts on lift and both holds still work
- [x] 2.3 Add `s_holdTouch` and `holdTouch()` to `touchRead` and call it where covering screens open or close (design D3); verify on the device that closing the picker above a care button with a resting, wiggling finger triggers no care action, and that catch still steers with the finger that started it
- [x] 2.4 Describe the touch rule in `docs/architecture.md` (the "Touch" bullet, and §6 as an invariant for new screens); verify that it names `ui/taps` and `holdTouch()`

- [x] 2.5 Remove the BOOK hold that opens the picker from `src/main.cpp` (statics, `LONG_PRESS_MS`, the loop block), rename `BOOK_GRACE` to `HOLD_GRACE_MS` for the gear, and correct the four places in `docs/architecture.md` that mention it; verify on the device that holding BOOK only reads, that the animals button opens the picker with the pet awake and asleep, and that the gear's 3 s hold and its hint still work

## 3. Questions: no left, yes right

- [x] 3.1 Add the `yesButton` style and `src/ui/question.{h,cpp}` with the 0.6 s guard (design D4), and use it for the egg question; verify with a new simulator shot that "terug" is left and a green "Ja!" is right
- [x] 3.2 Swap the buttons and colour yes green in the grown-ups' settings question and the "set up later" question; verify on the device with serial `O`, and in first-time setup with "Later"

## 4. A way back from the egg

- [x] 4.1 Add the round back arrow to `src/ui/egg.{h,cpp}`, hidden by default, with a simulator option to show it; verify with simulator shots with and without the arrow, in day and night colours
- [x] 4.2 In `src/main.cpp`, show it when an animal has hatched, remember `s_beforeEgg`, and go back through `s_pendingSwap` (design D5); add a debug key that taps the arrow and list it in `docs/development-guide.md`; verify over serial: open an egg, warm it past the first crack, go back, open it again and see the same warmth
- [x] 4.3 Verify on the device that a restart on the egg screen followed by the arrow shows a hatched pet, and that after the `E` reset (only an egg) there is no arrow
- [x] 4.4 Add the arrow to the egg rows in `docs/game-logic.md`; verify that the text matches the `life-stages` delta

## 5. Naming and renaming

- [x] 5.1 In `src/ui/namepad.cpp`, order the bottom row delete, accents, OK, and make letters, accents, delete and OK act on release, with hold-to-delete kept (design D2); verify with a simulator shot, and on the device by typing a name, sliding off a letter and holding delete
- [x] 5.2 Add the `NameAsk` text and the naming question with `question::row` (design D6); verify that `bun native` (test_text) passes, with simulator shots in Dutch and English using an 8-letter accented name, and on the device that "terug" keeps the letters and "Ja!" saves
- [x] 5.3 Add the optional `cancel` with the back arrow, `hud::nameRect()`, `hud::setNameHeld()` and the 3 s hold on the name in `src/main.cpp` (design D7); update debug key `8` for the question and add one that holds the name, both listed in `docs/development-guide.md`; verify over serial that a rename changes only the name, that the arrow keeps the old name, and that letting go after 2 s only turns the name pink for that time
- [x] 5.4 Verify that a rename left open closes by itself and does not reopen, and that a new pet's keyboard does reopen (serial `Z`)
- [x] 5.5 Add the name question and renaming to `docs/game-logic.md` and the README's naming sentence; verify that both match the `life-stages` delta

## 6. Whole-flow check

- [x] 6.1 Run `bun native`, `bun compile` and `bun run sim:shots` and look at the PNGs; verify that everything passes and that the flash size and the `[heap]` lines stay close to 1.2.0
- [ ] 6.2 With the maintainer on the device, replay the accident: open an egg, go back; open it again, hatch it, press OK by mistake, go back, name it, rename it; verify each step against the specs, then restore the saves

Notes (2026-12-24): checked on a spare board with a scripted finger that goes through the real touch code
(`openspec/runs/2026-12-24-safer-choices/device-checks.md`). Open for 6.2, with real fingers: the buttons of setup
mode (no touch has gone through them yet), typing and holding delete, and closing the picker with a resting, wiggling finger.

## Workflow follow-up

- Run `graphify update .` after the code changes.
- Archive the change and sync the deltas into `openspec/specs/`. Also take "long-press" out of the `touch-controls`
  Purpose line, which a delta cannot change.
- Release as 1.2.1 through the usual tag, board test and publish steps.
