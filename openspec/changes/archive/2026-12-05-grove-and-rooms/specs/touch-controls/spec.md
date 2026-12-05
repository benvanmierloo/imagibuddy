# Spec Delta

## MODIFIED Requirements

### Requirement: Action buttons
The bottom of the screen SHALL show round picture buttons for the current room's actions, in the order `world-rooms` gives. Changing room SHALL swap the buttons without creating new ones. A press SHALL trigger the action and its animation on the press edge, not on release. While the pet is away or at school, only call-home and the animals button SHALL work.

#### Scenario: Feed press
- **WHEN** the Kitchen is shown and the user presses FEED while the pet is home, Hunger is below 80 and FEED is not resting
- **THEN** the pet is fed and the eat animation starts on that press

#### Scenario: Play press rotates play kinds
- **WHEN** the Games corner is shown and the user presses quick play again and again
- **THEN** each press runs the next supported play animation in rotation for the active animal, never the kick

#### Scenario: Play press opens the play menu
- **WHEN** the Games corner is shown and the user presses catch
- **THEN** the catch game starts on that press; there is no menu panel, because the corner's bar offers catch, memory and quick play directly

#### Scenario: Clean press starts a bath
- **WHEN** the Bathroom is shown and the user presses the bath button
- **THEN** a sponge appears and the bath starts on that press, and Hygiene changes only when the bath completes

#### Scenario: Buttons show pictures
- **WHEN** any room is shown
- **THEN** its buttons are round, spaced evenly across the bottom, and show the pictures:

  | Button | Picture |
  |---|---|
  | FEED | food bowl |
  | DRINK | water drop |
  | snack | treat |
  | CLEAN | soap bubbles |
  | medicine | medicine |
  | bedtime | moon |
  | BOOK | open book |
  | quick play | ball |
  | call-home | house |

#### Scenario: Context button picture follows the state
- **WHEN** the pet is at grandma's, then home and sick, then home at bedtime before tuck-in, then home otherwise
- **THEN** there is no context button; its four actions are in their rooms: call-home in the Grove, medicine offered in the Bathroom, bedtime offered in the Bedroom, and the snack in the Kitchen

#### Scenario: Care buttons rest while away
- **WHEN** the pet is at school
- **THEN** the Grove's bar shows only call-home and animals, and pressing call-home calls the pet home

#### Scenario: Room change swaps the bar
- **WHEN** the user moves from the Kitchen to the Bathroom
- **THEN** the meal, drink and snack buttons are replaced by the bath and medicine buttons, with no button of the Kitchen left

### Requirement: Accurate touch mapping
The firmware SHALL use a single upright display orientation, and touch coordinates SHALL map to the control under the finger anywhere on the screen.

#### Scenario: Corner taps
- **WHEN** the user taps the leftmost button at bottom-left, the rightmost button at bottom-right, the top bar's name at top-left and the clean meter at top-right
- **THEN** each button tap is handled by the button drawn under the finger, the name tap triggers no action, and the clean meter tap moves to the Bathroom
