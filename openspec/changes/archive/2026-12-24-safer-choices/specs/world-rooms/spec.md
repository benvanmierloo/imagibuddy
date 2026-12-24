# Spec Delta

## MODIFIED Requirements

### Requirement: Species picker stays reachable
The species picker SHALL open from the Grove's animals button with one tap, also while the pet is away or at school. Holding a button SHALL NOT open it. It SHALL NOT open while a bath, the bedtime blanket and lamp, or a game is open, or while the animal is an egg.

#### Scenario: Pick from home
- **WHEN** the Grove is shown and the child taps the animals button
- **THEN** the species picker opens

#### Scenario: Pick at night
- **WHEN** the pet is tucked in and asleep, and the child goes from the Bedroom to the Grove and taps the animals button
- **THEN** the species picker opens

#### Scenario: Pick while away
- **WHEN** the pet is at school and the child taps the animals button
- **THEN** the species picker opens
