# Spec Delta

## MODIFIED Requirements

### Requirement: Play menu
The device SHALL offer three play choices as large controls: Catch, Memory and Quick play. They SHALL be the Games corner's buttons (`world-rooms`), each with a touch area of at least 56 × 44 px, and there SHALL be no separate menu panel. Quick play SHALL run the next supported short play animation, excluding the kick, which lives in the Grove.

#### Scenario: Open and close
- **WHEN** the child goes to the Games corner and then leaves it without pressing anything
- **THEN** the corner's bar showed catch, memory and quick play, and the pet and its needs are unchanged

#### Scenario: Quick play
- **WHEN** the child presses quick play twice
- **THEN** each press runs the next supported play animation for the active animal and counts as a play

### Requirement: When games are available
Games and Quick play SHALL NOT start while the pet is an egg, at school or at grandma's. While the pet sleeps after a tuck-in, the Games corner's buttons SHALL show a sleepy picture bubble and start nothing. A sick pet SHALL be able to play.

#### Scenario: Play at bedtime
- **WHEN** the pet is tucked in, the child goes to the Games corner and presses catch
- **THEN** a sleepy bubble shows, no game opens, and the pet stays asleep

#### Scenario: At grandma's
- **WHEN** the pet is at grandma's
- **THEN** no game can be started
