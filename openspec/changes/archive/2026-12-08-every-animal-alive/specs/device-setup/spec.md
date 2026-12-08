# Spec Delta

## MODIFIED Requirements

### Requirement: Holiday mode sends the pet to grandma's
In settings mode, a one-shot "holiday mode" option SHALL be offered. When saved with it ticked, every hatched animal SHALL be at grandma's on the next boot, exactly as if each had gone there by itself, and the option SHALL clear. The child SHALL bring each animal home with the house action, after swapping to it.

#### Scenario: Family trip
- **WHEN** the parent saves settings with holiday mode ticked before a trip
- **THEN** the device restarts with every hatched animal at grandma's and their needs frozen

#### Scenario: Coming home
- **WHEN** the child taps the house after the trip
- **THEN** the pet comes home under the normal call-home rules, with nothing lost, and the other animals stay at grandma's until each is called home

#### Scenario: Egg not yet hatched
- **WHEN** holiday mode is saved while the active pet is still an egg and the panda is hatched
- **THEN** the panda goes to grandma's, the egg is unchanged, and the option clears

#### Scenario: Nothing hatched
- **WHEN** holiday mode is saved while no animal has hatched yet
- **THEN** the option has no effect and clears
