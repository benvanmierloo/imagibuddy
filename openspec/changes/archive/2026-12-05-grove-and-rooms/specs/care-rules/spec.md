# Spec Delta

## MODIFIED Requirements

### Requirement: Every care action is reachable
Every care action SHALL be reachable as a button in its room (`world-rooms`): meal, drink and snack in the Kitchen; medicine in the Bathroom; tuck-in (bedtime) in the Bedroom; call-home in the Grove. There SHALL be no context control. Medicine SHALL be offered while the pet is sick and shown as not applicable otherwise. Tuck-in SHALL be offered during the night window before tuck-in and shown as not applicable outside it. The snack SHALL always be offered while the pet is home.

#### Scenario: Sick pet
- **WHEN** the pet is home and sick and the child goes to the Bathroom
- **THEN** the medicine button is offered, and pressing it gives medicine

#### Scenario: Ordinary afternoon
- **WHEN** the pet is home, well and it is daytime, and the child goes to the Kitchen
- **THEN** the snack button is offered, and pressing it gives a snack

#### Scenario: Bedtime
- **WHEN** it is 20:10, the pet has not been tucked in, and the child goes to the Bedroom
- **THEN** the bedtime button is offered, and pressing it starts the tuck-in

### Requirement: Care while away or at school
While the pet is at school or at grandma's, the view SHALL stay in the Grove, and the Grove's bar SHALL offer only call-home and the animals button. No care action SHALL be possible. The animals button SHALL still open the species picker.

#### Scenario: Buttons rest while away
- **WHEN** the pet is at grandma's
- **THEN** no meal, drink, play, bath or book can be given, and the needs are unchanged

#### Scenario: Picker still works
- **WHEN** the pet is at school and the child taps the animals button
- **THEN** the species picker opens
