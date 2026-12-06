# Spec Delta

## MODIFIED Requirements

### Requirement: Room action bars
The bottom bar SHALL show only the current room's actions:

| Room | Actions, left to right |
|---|---|
| Kitchen | meal, drink, snack |
| Bathroom | bath, medicine |
| Bedroom | bedtime, BOOK |
| Games corner | catch, memory, quick play |
| Grove | today's star bar (six stars), animals |
| Grove, pet away or at school | call-home, animals |

Each button's touch area SHALL be at least 56 × 44 px.

#### Scenario: Kitchen bar
- **WHEN** the Kitchen is shown
- **THEN** the bar shows meal, drink and snack buttons, with meal leftmost

#### Scenario: Grove bar
- **WHEN** the Grove is shown and the pet is home
- **THEN** no care button is shown; the bar shows the six-star bar and the animals button

### Requirement: Stars lead to their room
A tap anywhere on the Grove's star bar SHALL move to the room for what the pet needs most now:
- the Bedroom during the night window while the pet is not tucked in;
- otherwise, the room that fixes the lowest meter below 60: tummy and drink to the Kitchen, fun to the Games corner, clean to the Bathroom.

When no meter is below 60 and it is not bedtime, the tap SHALL do nothing. The whole bar SHALL be one touch area.

#### Scenario: Where does the moon star come from
- **WHEN** it is 20:15, the panda is not tucked in, the Grove is shown, and the child taps the star bar
- **THEN** the Bedroom is shown

#### Scenario: Thirsty pet
- **WHEN** it is 16:00, the panda's Thirst is 20 and its other meters are green, and the child taps the star bar
- **THEN** the Kitchen is shown and nothing has been drunk

#### Scenario: Nothing needed
- **WHEN** every meter is green outside the night window and the child taps the star bar
- **THEN** the view stays in the Grove
