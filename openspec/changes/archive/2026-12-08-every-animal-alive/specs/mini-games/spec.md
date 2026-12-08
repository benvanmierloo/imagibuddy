# Spec Delta

## MODIFIED Requirements

### Requirement: No care decay while playing
While a game is open, no need SHALL decay, no poop SHALL appear and no sick or away timer SHALL advance, for the playing animal and for every other hatched animal alike. The time spent in the game SHALL NOT be charged to any animal's needs when the game ends.

#### Scenario: Long memory game
- **WHEN** Hunger is 50 and the child plays memory for 4 minutes
- **THEN** Hunger is 50 when the child leaves the game, apart from what the game itself gives

#### Scenario: The others wait too
- **WHEN** the duck is off screen with Thirst 40 and the child plays memory with the panda for 4 minutes
- **THEN** the duck's Thirst is still 40 when the game ends
