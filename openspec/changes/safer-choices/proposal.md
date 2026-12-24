# Proposal

## Why

A child tapped an egg by accident and could not leave the egg screen. The question before it had "yes" on the
left, where she expected "no", and while naming the animal her finger hit OK instead of delete. She ended up
with an animal she did not want yet, called "L", and neither could be undone. One slip should never decide
something that stays.

## What Changes

- **A way back from the egg.** The egg screen gets a round back arrow at the top left. It returns to the pet
  that was on screen before; the egg keeps its warmth and cracks. The very first egg has no arrow, because
  there is no other pet to go back to.
- **"No" left, "yes" right.** Every question on the device puts no / cancel / back on the left and yes / open /
  go on on the right, with yes in green. Three questions change: the egg, the grown-ups' settings and "set up
  later".
- **Naming is harder to get wrong.** The keyboard's bottom row becomes delete, accents, OK, so delete and OK
  no longer touch. After OK the device asks "Heet ik ...?", with "terug" and "Ja!".
- **A name can be changed later.** Holding the name in the top bar for 3 s opens the keyboard with the
  current name; the name is pink while held. Here the keyboard also has the back arrow, which keeps the old name.
- **Holding the book no longer opens the picker.** The Grove's animals button does that everywhere it is needed,
  so a book held too long cannot open it by accident. A tap still starts reading.
- **One touch rule.** The home screen and the games keep reacting on touch. Every screen that opens on top
  (picker, questions, naming keyboard, wardrobe), the egg's back arrow and a game's close button react when
  the finger lifts. Sliding off before lifting cancels, and one touch never also presses something on the next
  screen.

Not included: putting a hatched animal back in its egg on the device, the "erase everything" screen (one big
hold button, unchanged), and the setup web page.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `touch-controls`: new rules for when a touch acts, for sliding off, for touches carrying over to the next
  screen, for the order of a question's buttons, and for asking before an egg is opened; BOOK only reads.
- `life-stages`: the egg screen gets a way back; the naming keyboard's bottom row changes; naming asks for
  confirmation; a name can be changed later.
- `mini-games`: a game's close button responds when the finger lifts.
- `world-rooms`: the picker opens only from the Grove's animals button.
- `play-activities`, `animal-parts`, `pet-rig`: their scenarios no longer use the BOOK hold.

## Impact

- **Code:** `src/main.cpp` (picker, egg, naming, touch reader), `src/ui/{egg,namepad,wardrobe,gameshell,hud,theme}`,
  `src/setup/{grownups,setup_mode}.cpp`, `src/core/text.*`; new small modules for the release rule and the
  question row.
- **Tests:** a new host test for the release and hold rules; new simulator shots.
- **Docs:** `docs/game-logic.md`, `docs/architecture.md`, `docs/development-guide.md`.
- **Saves:** no layout change. Existing pets, names and settings stay as they are.
