# Design

## Context

See proposal.md for the why. What shapes the approach:

- **The touch panel is noisy.** `touchRead` hands LVGL raw pressed / released states without debounce, because
  egg taps and rubs need exact edges. Contact can drop for a moment while the finger rests, and one position can
  jump far away as it lifts (play-and-games design).
- **LVGL's `CLICKED` is not enough.** It fires on any release of a pressed object. LVGL 9.6 does not check that
  the finger is still on it, so sliding off still clicks.
- **Handlers are mixed today.** The picker's tiles and row, the wardrobe, the keypad and a game's close button act
  on `PRESSED`. The egg question and `src/setup/` act on `CLICKED`.
- **The egg question exists because there was no way back** (comment at `onPickerTile` in `src/main.cpp`).
- **Heap is tight.** Panels on `lv_layer_top()` are built on open and deleted on close (architecture §6).

## Goals / Non-Goals

**Goals:** one tested release rule, used by every covering screen; one place that decides a question's button
order in the pet; no save-format change; the home screen's touch path unchanged.

**Non-Goals:** debouncing the panel globally; drawing cracks on the picker's small eggs; an "un-hatch" on the
device; the erase screen; the setup web page.

## Decisions

### D1. A pure release rule in `core/tap`, and an LVGL wrapper in `ui/taps`

`core/tap.{h,cpp}` (hardware-free, `bun native`) holds `ReleaseJudge`: `press(box, x, y)`, `move(x, y)`,
`inside()`, `release()`. The press counts when the last position is inside the box, grown by 8 px on each side
because the panel jitters. One sample more than 40 px from the last believed
position is treated as a glitch and skipped, on lift or halfway; a second one in a row is a real move (while a game
draws, a quick swipe is only a few samples, all far apart).

`ui/taps::onTap(obj, cb, userData)` feeds it from `PRESSED`, `PRESSING`, `RELEASED` and `PRESS_LOST`, and calls
`cb` on a counted release. While the finger is outside it removes `LV_STATE_PRESSED`, so the child sees the press
is off. There is one pointer, so one static judge is enough.

- *`CLICKED` with a hit test in each handler:* rejected, it repeats the rule about twelve times and is not testable.
- *Clearing `LV_OBJ_FLAG_PRESS_LOCK`:* rejected. LVGL then presses the object under the moved finger, so sliding
  would press a neighbour, and one glitch sample would lose the press.

Users: picker tiles / back / more, the question row, the keypad's accents, delete, OK and arrow, the wardrobe's
tiles and side buttons, `gameshell`'s close button, the egg's arrow, and the `button()` helpers in
`src/setup/grownups.cpp` and `src/setup/setup_mode.cpp`. The picker's gear and the erase button are holds and stay
as they are.

### D2. Keyboard letters: the pressed key, if the finger stayed near

The keys are one `lv_buttonmatrix`, whose `VALUE_CHANGED` fires on press. The keypad instead stores the selected
key on `PRESSED` and types it on `RELEASED` when the judge says the finger is still within 20 px of where it
landed. A small box around the landing point replaces the key's own box, which LVGL keeps private.

- *`LV_BUTTONMATRIX_CTRL_CLICK_TRIG`:* rejected, a jitter across a key border drops the letter.

Delete removes one letter on a counted release. `LONG_PRESSED_REPEAT` keeps deleting while held, and the release
after a repeat removes nothing more.

### D3. A touch that changes the screen is held back until it lifts

`touchRead` already has this behaviour for the tap that wakes a dark screen (`s_swallowTouch`): LVGL sees RELEASED
until the finger has been up for 100 ms. That flag also means "waking tap" to the morning dream and the grove
reveal, so a second flag, `s_holdTouch`, gets the same rule without that meaning. `holdTouch()` is called where
the picker, a question, the keypad and the wardrobe open or close, where the egg's arrow swaps, and where a game
is closed by its button. Starting a game does not call it, so catch still steers with the finger that started it.

This also covers a contact drop: LVGL sees a release, the button acts, and the finger that comes back is ignored
until it really lifts. The 0.6 s guard on "yes" stays, for a real second tap.

Setup mode has its own touch reader and rebuilds its whole screen. It gets D1 but not D3.

### D4. One question row, `ui/question`

`question::row(parent, noText, yesText, onNo, onYes)` builds the two buttons: no on the left in pink, yes on the
right in a new theme style `yesButton` (the OK key's mint, normal font). It keeps the 0.6 s guard for yes. The egg
question and the naming question use it.

The grown-ups' and "set up later" questions run on plain panels without the candy theme. They keep their own
`button()` and only swap the two x positions and give yes the same green.

### D5. The egg's arrow

`ui/egg` builds a 44 × 44 round button at (4, 4), a child of the overlay and hidden by default, with a drawn arrow
(Fredoka has none). The egg spans x 108-212, so the button is more than 50 px away from it. As a clickable child it
takes its own touch, so the overlay never counts it as an egg tap.

`main.cpp` shows it when any slot is hatched. A tap sets `s_pendingSwap`, so the return is the normal atomic swap at
the top of `loop()`, which already freezes an egg and saves its warmth. The target is `s_beforeEgg`, set in
`applySpeciesSwap` when a hatched animal is left for an unhatched one. It is RAM only; after a restart the first
hatched slot is used.

- *Saving the target:* rejected, a new saved field for a rare case with a harmless fallback.
- *Returning to the picker:* rejected. The picker's back button would lead to the egg again.
- *Dropping the egg question now that there is a way back:* rejected, it is cheap and explains what will happen.

An untouched egg that was opened once stays `Kind::Egg` instead of `Unstarted`. The picker draws both the same.

### D6. The naming question and renaming live in `namepad`

`namepad::open(prefill, done, cancel)`: `cancel` is null for a new pet, and otherwise shows the arrow at the top
left. OK hides the keyboard's widgets and builds the question in the same root: the name in the 20 px font and the
row from D4 at mid height (y about 130), away from OK at y 196. "Terug" deletes the question and shows the keyboard
with its text; "Ja!" calls `done`. New text `NameAsk` {"Am I called %s?", "Heet ik %s?"}. The other two texts exist.

The bottom row becomes delete (x 6), accents (x 108), OK (x 210), with the widths unchanged.

`main.cpp` opens a rename with the current name and the same `onNamed`. `cancel` closes the keypad as
`powerCancelModals` does. That function also sets `s_nameHeld`, but `scheduleNaming` returns at once for a named
pet, so a forgotten rename does not reopen.

### D7. Holding the name; the BOOK hold goes

The hold is read in `loop()` from the raw touch state, because LVGL's long press is cancelled by a contact drop.
`core/tap` gets `HoldTracker`: 3 s, a 160 ms dropout grace, and the touch must have started inside the area, so a
cuddle that drifts up to the bar cannot open the keyboard. `hud::nameRect()` gives the area: x 0-108, y 0-33, left
of the first meter's touch area. 3 s matches the picker's grown-ups button, so both long holds feel the same.

Three seconds without a reaction would feel broken, so `hud::setNameHeld(bool)` colours the name `PINK_DEEP` while the
hold runs. It touches LVGL only when that changes.

It is allowed in `Mode::Normal` with a hatched, named pet and no picker, keypad, party or egg, also while the pet
sleeps or is away. No LVGL object is added, so a short tap still does nothing.

The BOOK hold that opened the picker is removed with its statics and `LONG_PRESS_MS`. It dates from before the
Grove's animals button, which works at every time the hold did. The picker's gear shares `BOOK_GRACE`, which stays
under the name `HOLD_GRACE_MS`. The gear keeps its own code, because a short tap on it also shows a hint.

- *0.8 s, as the BOOK hold had:* rejected, too easy to do by accident.
- *Keeping the BOOK hold as a shortcut:* rejected, it is a hidden second way that a long touch triggers by mistake.

### D8. What stays on touch

The care bar, room tabs, meters, thought bubble, grove, star bar, pet, egg overlay, bath, bedtime and memory cards
keep `PRESSED`. A mistake there is harmless, and the reaction must feel instant.

## Risks / Trade-offs

- [A real tap is dropped because its last samples were bad] → 8 px of margin and the glitch rule; a dropped tap
  changes nothing and can be repeated. Check on the board with many quick taps.
- [`s_holdTouch` eats a quick next tap] → it ends after 100 ms without contact, less than a child's tap interval.
- [Fast typing loses letters] → letters do not go through D3; only screen changes do.
- [Nobody finds the hold on the name] → it is in the game rules and the release notes; the question after OK
  already catches most typos.
- [Someone is used to holding BOOK] → the animals button is in the Grove, two rooms from the Bedroom; noted in the
  release notes.
- [Heap] → the egg's arrow is one small permanent object; the question exists only while shown. Compare the
  `[heap]` lines before and after.
