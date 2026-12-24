# Spec Delta

## MODIFIED Requirements

### Requirement: Games fit the device
Games SHALL NOT allocate more than about 4 KB in any single allocation at runtime. They SHALL NOT need more free heap than the species picker. With a full catch round running, motion SHALL stay smooth and the close control SHALL respond as soon as the finger lifts from it.

#### Scenario: Repeated games
- **WHEN** the child plays ten catch rounds and ten memory games in a row
- **THEN** the device never reboots or freezes, and free heap after the last game matches free heap before the first

#### Scenario: Steering over the close button
- **WHEN** the child steers in catch, slides the finger onto the close button and lifts it there
- **THEN** the round goes on
