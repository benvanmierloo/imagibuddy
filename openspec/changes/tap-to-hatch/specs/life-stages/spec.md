# Spec Delta

## MODIFIED Requirements

### Requirement: Egg warms and hatches
The egg SHALL gain warmth only from taps on it. It SHALL hatch after 50 counted taps. At most 2 taps per second SHALL be counted, so the fastest hatch takes about 25 seconds; extra taps SHALL still wobble the egg but SHALL NOT add warmth. An egg that is not tapped SHALL NOT gain warmth and SHALL NOT hatch.

#### Scenario: Tapping speeds hatching
- **WHEN** the user taps the egg about once a second
- **THEN** the egg wobbles on each tap and hatches after 50 taps, in about a minute

#### Scenario: Fast tapping is limited
- **WHEN** the user taps the egg as fast as they can
- **THEN** the egg wobbles on every tap, but it hatches no sooner than about 25 seconds

#### Scenario: Left alone
- **WHEN** nobody touches the egg, for any length of time
- **THEN** it does not hatch, and its warmth and cracks stay as they were

#### Scenario: Cracks show progress
- **WHEN** the egg's warmth passes one third, two thirds, and nearly full
- **THEN** a first, second and third crack appear on the egg
