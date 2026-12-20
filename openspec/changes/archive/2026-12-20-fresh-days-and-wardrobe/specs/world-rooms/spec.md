# Spec Delta

## MODIFIED Requirements

### Requirement: Room action bars
The bottom bar SHALL show only the current room's actions:

| Room | Actions, left to right |
|---|---|
| Kitchen | meal, drink, snack |
| Bathroom | bath, medicine |
| Bedroom | bedtime, BOOK, wardrobe |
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

#### Scenario: Bedroom bar
- **WHEN** the Bedroom is shown
- **THEN** the bar shows the bedtime, BOOK and wardrobe buttons, with bedtime leftmost
