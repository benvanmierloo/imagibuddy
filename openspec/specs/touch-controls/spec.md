# touch-controls Specification

## Purpose

Defines the pet's on-screen controls and their touch behavior: the care meters, the five action buttons, the long-press species picker, tap handling while dead, screen wake, and touch mapping.

## Requirements

### Requirement: Care bar meters
The top bar SHALL show four meters: tummy (Hunger), drink (Thirst), Fun and clean (Hygiene), each the need's icon and a rounded bar on a faint track. The fill length SHALL be proportional to the 0–100 value; above 0 it shows at least a small stub, at 0 only the track. The fill SHALL be green from 60, yellow from 30 to 59 and red below 30. Below the low threshold the icon SHALL also wiggle gently. The meters SHALL update whenever a value changes.

#### Scenario: Meter goes low
- **WHEN** the Hunger value drops below the low threshold
- **THEN** the tummy bar turns red, its length matches the value, and the tummy icon starts to wiggle gently

#### Scenario: Meter refills
- **WHEN** FEED is pressed and Hunger rises to 100
- **THEN** the tummy bar is full and green, and its icon stops wiggling

#### Scenario: Colours at the boundaries
- **WHEN** the four needs are 29, 30, 59 and 60
- **THEN** their bars are red, yellow, yellow and green

#### Scenario: Empty and almost empty
- **WHEN** Hygiene is 0 and Fun is 1
- **THEN** the clean meter shows only the empty track, and the Fun meter shows a small red stub

#### Scenario: Progress is visible
- **WHEN** Hunger falls from 100 to 90
- **THEN** the tummy bar is visibly shorter than it was

### Requirement: Action buttons
The bottom of the screen SHALL show round picture buttons: FEED, DRINK, PLAY, CLEAN, BOOK, and the care-rules context button, whose picture shows its current action. A press SHALL trigger the action and its animation on the press edge, not on release. PLAY SHALL open the play menu, and CLEAN SHALL start the sponge bath. While the pet is away, the care buttons SHALL do nothing except the context button and BOOK's hold.

#### Scenario: Feed press
- **WHEN** the user presses FEED while the pet is home, Hunger is below 80 and FEED is not resting
- **THEN** the pet is fed and the eat animation starts on that press

#### Scenario: Play press rotates play kinds
- **WHEN** the user presses PLAY and chooses Quick play, again and again
- **THEN** each choice runs the next supported play animation in rotation for the active animal

#### Scenario: Play press opens the play menu
- **WHEN** the user presses PLAY
- **THEN** the play menu opens on that press, offering Catch, Memory and Quick play

#### Scenario: Clean press starts a bath
- **WHEN** the user presses CLEAN
- **THEN** a sponge appears and the bath starts on that press, and Hygiene changes only when the bath completes

#### Scenario: Buttons show pictures
- **WHEN** the main screen is shown
- **THEN** the buttons are round, spaced evenly across the bottom, and show the pictures:

  | Button | Picture |
  |---|---|
  | FEED | food bowl |
  | DRINK | water drop |
  | PLAY | ball |
  | CLEAN | soap bubbles |
  | BOOK | open book |

#### Scenario: Context button picture follows the state
- **WHEN** the pet is at grandma's, then home and sick, then home at bedtime before tuck-in, then home otherwise
- **THEN** the context button shows a house, then medicine, then a moon, then a treat, and each press performs the matching action

#### Scenario: Care buttons rest while away
- **WHEN** the pet is at school and the user presses FEED
- **THEN** nothing happens, and pressing the context button (house) calls the pet home

### Requirement: Care buttons rest after use
After a meal, FEED SHALL rest for 5 minutes. After a drink, DRINK SHALL rest for 3 minutes. The snack button SHALL never rest. A refused meal or drink SHALL NOT start a rest. A resting button SHALL be greyed out (grey circle, grey icon) so it reads as not available, with a ring around it in the button's colour that fills as the rest passes; when the ring is full the button looks normal again. A press on a resting button SHALL do nothing except a small wiggle of that button. Rests SHALL use real time and SHALL NOT be saved.

#### Scenario: Feed, then mash
- **WHEN** the child gives a meal and presses FEED again 10 seconds later
- **THEN** the second press does nothing except a small wiggle of FEED, which is greyed out with a nearly empty coloured ring

#### Scenario: Ready again
- **WHEN** 5 minutes have passed since the last meal
- **THEN** FEED looks normal and a press gives a meal (or a refusal, if the pet is still full)

#### Scenario: The snack never rests
- **WHEN** the child gives a meal at Hunger 50 and then presses the snack button
- **THEN** FEED is resting, the snack button looks normal, and the pet says it is full (Hunger is 100)

#### Scenario: Snacks until full
- **WHEN** Hunger is 70 and the child presses the snack button three times
- **THEN** each snack is taken (Hunger 80, 90, 100), with no rest between them

#### Scenario: Drink rests on its own
- **WHEN** the child gives a drink and then presses FEED
- **THEN** DRINK is resting for 3 minutes and FEED still works

#### Scenario: A refusal leaves the button ready
- **WHEN** Hunger is 90 and the child presses FEED
- **THEN** the pet says it is full and FEED does not start resting

#### Scenario: Restart clears rests
- **WHEN** the device restarts while DRINK is resting
- **THEN** DRINK is ready after the restart

### Requirement: BOOK tap and hold
While the pet is alive, a BOOK tap SHALL start reading immediately. Holding BOOK for the long-press duration SHALL open the species picker. Brief touch dropouts during a hold, as at the flaky panel edge, SHALL NOT cancel it.

#### Scenario: Hold opens picker
- **WHEN** the user holds BOOK for at least the long-press duration with momentary contact flicker
- **THEN** the species picker opens

### Requirement: Species picker
The picker SHALL take over the screen and show one tile per shipped animal, each with its icon and display name, plus a back control. Tapping a tile SHALL show a brief swapping indication and then swap to that animal. Tapping back SHALL return to the unchanged scene. Taps SHALL NOT reach the care buttons while the picker is open.

#### Scenario: Pick an animal
- **WHEN** the picker is open and the user taps the duck tile
- **THEN** a swapping indication appears and the duck becomes the active animal with its own saved stats

#### Scenario: Back out
- **WHEN** the picker is open and the user taps back
- **THEN** the picker closes and the same animal and scene are shown

#### Scenario: Picker layout adapts to species count
- **WHEN** the number of shipped animals changes
- **THEN** every animal still has a tile and the back control stays visible and tappable, with no tile overlapping another or going off-screen

### Requirement: Screen wake
The backlight SHALL dim after the idle timeout with no touch. Any tap on a dimmed screen SHALL restore full brightness, and the same tap SHALL still be handled as normal input. A tap on a dark (sleeping) screen SHALL only wake it: the screen lights at full brightness and the tap SHALL NOT be handled as input.

#### Scenario: Tap while dimmed
- **WHEN** the screen is dimmed and the user presses FEED
- **THEN** the backlight returns to full and the pet is fed

#### Scenario: Tap while dark
- **WHEN** the screen is dark and the user presses where FEED is
- **THEN** the screen lights at full brightness and the pet is not fed

### Requirement: Accurate touch mapping
The firmware SHALL use a single upright display orientation, and touch coordinates SHALL map to the control under the finger anywhere on the screen.

#### Scenario: Corner taps
- **WHEN** the user taps the leftmost button at bottom-left, the rightmost button at bottom-right, and the top bar's top-left and top-right corners
- **THEN** each button tap is handled by the button drawn under the finger, and the top-bar taps trigger no action
