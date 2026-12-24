# Spec Delta

## MODIFIED Requirements

### Requirement: Egg screen replaces the care controls
While the active animal is an egg, the care buttons SHALL NOT be usable and the species picker SHALL NOT open. A press anywhere on the egg SHALL count as warming it. The only other control on the egg screen SHALL be the back arrow, when there is a pet to go back to.

#### Scenario: Press where a button would be
- **WHEN** the active animal is an egg and the user presses where the FEED button normally is
- **THEN** no care action happens and no picker opens

### Requirement: Hatch day is a home day
School mode SHALL NOT apply to an egg, SHALL NOT interrupt hatching or naming, and SHALL NOT apply to a baby on day 1. From day 2, the pet SHALL follow school mode as usual.

#### Scenario: Hatched on a school morning
- **WHEN** the egg hatches at 09:00 on a Tuesday and the baby is named
- **THEN** the baby stays home for the rest of Tuesday and goes to school on Wednesday at the usual time

#### Scenario: School starts while naming
- **WHEN** the naming keyboard or its question is open for a new pet on day 2 and the school start time passes
- **THEN** it stays open, and school mode begins only after the name is saved

### Requirement: Naming keyboard
The naming screen SHALL show an on-screen keyboard of the letters A–Z, an accent key, a delete key, an OK key, and the name typed so far. The bottom row SHALL be delete, accents, OK from left to right, so delete and OK are never next to each other. It SHALL accept at most 8 letters, counted as letters (an accented letter counts as one), and no digits, spaces or symbols. The first letter SHALL be shown in upper case and the rest in lower case.

#### Scenario: Type a name
- **WHEN** the user types M, O, C, H, I
- **THEN** the name field shows "Mochi"

#### Scenario: Ninth letter refused
- **WHEN** the name already has 8 letters and the user presses another letter
- **THEN** the name stays at 8 letters

#### Scenario: Eight letters with accents
- **WHEN** the user types "Anaïsëlé" (8 letters, three of them accented)
- **THEN** all 8 letters are accepted and shown

#### Scenario: Delete a letter
- **WHEN** the user presses delete
- **THEN** the last letter is removed

#### Scenario: Bottom row
- **WHEN** the naming keyboard is shown
- **THEN** delete is at the bottom left, the accent key in the middle and OK at the bottom right

### Requirement: Naming is confirmed with OK
OK SHALL ask whether the typed name is right, and saving SHALL need a yes to that question. OK SHALL do nothing while the name is empty. For a new pet the keyboard SHALL open pre-filled with the animal's default name, so OK and then yes keeps that name.

#### Scenario: Accept the suggestion
- **WHEN** the keyboard opens for the newly hatched panda and the user presses OK at once and then "Ja!"
- **THEN** the panda is named with its default name and the keyboard closes

#### Scenario: Empty name
- **WHEN** the user deletes every letter and presses OK
- **THEN** the keyboard stays open, no question appears and no name is saved

## ADDED Requirements

### Requirement: A way back from the egg
The egg screen SHALL show a round back arrow of at least 44 × 44 px in the top left corner whenever another animal has already hatched. It SHALL return to the pet that was on screen before the egg, or after a restart to a pet that has hatched. A tap on the arrow SHALL NOT warm the egg. The egg SHALL keep its warmth and cracks, and SHALL NOT change while it is off screen.

#### Scenario: Opened by accident
- **WHEN** the panda is on screen, the child opens the duck's egg and then taps the back arrow
- **THEN** the panda is on screen again, and the duck is still an egg in the picker

#### Scenario: Going on later
- **WHEN** the child leaves an egg that has two cracks and opens it again the next day
- **THEN** the egg shows its two cracks and hatching goes on from there

#### Scenario: The very first egg
- **WHEN** no animal has hatched yet
- **THEN** the egg screen shows no back arrow

#### Scenario: Restart on the egg screen
- **WHEN** the device restarts while an egg is shown and the panda has hatched, and the child taps the back arrow
- **THEN** a hatched pet is on screen

### Requirement: The name is asked back before it is saved
After OK, the device SHALL show the typed name in a question, "Heet ik L?" / "Am I called L?", with back on the left and yes on the right. Yes SHALL save the name and close the keyboard. Back SHALL return to the keyboard with the typed letters still there. The yes button SHALL NOT lie where OK was. Until yes is pressed, a new pet SHALL count as not named.

#### Scenario: OK pressed by accident
- **WHEN** the child typed "L", hits OK by accident and taps "terug"
- **THEN** the keyboard is shown again with "L", and no name was saved

#### Scenario: Yes
- **WHEN** the question shows "Heet ik Mochi?" and the child taps "Ja!"
- **THEN** the pet is named "Mochi" and the home screen is shown

#### Scenario: Power lost at the question
- **WHEN** the battery runs flat while the question for a new pet is shown
- **THEN** after power returns, the naming keyboard opens again

### Requirement: A name can be changed later
Holding the pet's name in the top bar for 3 s SHALL open the naming keyboard with the current name, for a hatched and named pet on the home screen. The same question SHALL follow OK. This keyboard SHALL also show a back arrow at the top left, which closes it and keeps the old name. The keyboard for a new pet SHALL NOT have that arrow. While held, the name SHALL be pink. Letting go early SHALL change nothing.

#### Scenario: Fix a typo
- **WHEN** the pet is called "L", and the child holds the name, types "Lola", presses OK and taps "Ja!"
- **THEN** the top bar and the picker show "Lola", and the pet's age, tricks, gifts and needs are unchanged

#### Scenario: Change of mind
- **WHEN** the child holds the name, deletes two letters and taps the back arrow
- **THEN** the home screen is shown and the pet still has its old name

#### Scenario: Left open
- **WHEN** the renaming keyboard is left open without a touch until it closes by itself
- **THEN** the pet keeps its old name, and the keyboard does not open again on its own

#### Scenario: Let go early
- **WHEN** the child holds the name for 2 seconds and lets go
- **THEN** the name was pink while held, gets its normal colour back, and no keyboard opens

#### Scenario: Cuddle that reaches the bar
- **WHEN** the child rubs the pet and the finger slides onto the name and rests there
- **THEN** the name does not turn pink and no keyboard opens
