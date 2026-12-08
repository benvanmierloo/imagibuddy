# Spec Delta

## ADDED Requirements

### Requirement: Each animal has its own rests
The FEED and DRINK rests SHALL belong to the animal that was fed or given a drink. A rest started for one animal SHALL NOT rest the button for another. Swapping animals SHALL show the new animal's own rests, and a rest SHALL keep running while its animal is off screen.

#### Scenario: Feeding round
- **WHEN** the child feeds the panda, swaps to the duck within a minute, and presses FEED while the duck's Hunger is 30
- **THEN** the duck eats, and FEED rests for the duck

#### Scenario: Back to the panda
- **WHEN** the panda was fed 2 minutes ago, and the child swaps from the duck back to the panda
- **THEN** the panda's FEED is resting, with its ring about two-fifths full
