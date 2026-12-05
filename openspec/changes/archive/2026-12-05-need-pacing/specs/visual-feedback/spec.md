## MODIFIED Requirements

### Requirement: Care rewards sparkle
Each action in the action list SHALL be able to name a reward burst, shown near the pet when the action succeeds: hearts for feeding and drinking, stars for play, sparkles for cleaning. An action that does nothing, for example because the pet is away, full or not thirsty, or the button is resting, SHALL show no burst.

#### Scenario: Feeding earns hearts
- **WHEN** the user presses the feeding action while the pet is home and Hunger is below 80
- **THEN** hearts burst near the pet's mouth during the eat animation

#### Scenario: Cleaning sparkles
- **WHEN** the user presses the cleaning action with two poops on the ground
- **THEN** sparkles twinkle over both poop spots as they disappear

#### Scenario: No reward while away
- **WHEN** the pet is away and a care button is pressed
- **THEN** no burst appears

#### Scenario: No reward for a refusal
- **WHEN** Hunger is 90 and the user presses the feeding action
- **THEN** no burst appears and the pet only says it is full
