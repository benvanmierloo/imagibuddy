# Spec Delta

## ADDED Requirements

### Requirement: A stay at grandma's is a holiday
While the active pet is at grandma's, the screen SHALL say that it is on holiday at grandma's and how to bring it home. The message SHALL be the same whether the pet went there after being sick or through holiday mode. It SHALL NOT mention sickness, neglect or being forgotten.

#### Scenario: Holiday mode
- **WHEN** the family comes back from a trip and the panda is at grandma's through holiday mode, with the device in Dutch
- **THEN** the screen reads "Op vakantie bij oma! Tik op THUIS"

#### Scenario: After a long sickness
- **WHEN** the pet went to grandma's after being sick for a day, with the device in English
- **THEN** the screen reads "On holiday at grandma's! Tap HOME"

### Requirement: Welcome home from grandma's
When the child calls the pet home from grandma's and it appears in the Grove, a banner with hearts SHALL say that it had a good time: "It was fun at grandma's!" in English or "Het was leuk bij oma!" in Dutch. It SHALL show once for each call home. The welcome SHALL NOT change any need, counter or save, and SHALL NOT count as care.

#### Scenario: A happy reunion
- **WHEN** the pet is at grandma's and the child taps the house
- **THEN** the pet is back in the Grove and the banner "Het was leuk bij oma!" shows once, with hearts

#### Scenario: Called home during school hours
- **WHEN** the pet is at grandma's on a school day during school hours and the child taps the house
- **THEN** the pet is at school, the school message shows, and no welcome banner shows

#### Scenario: Home from school
- **WHEN** the pet is at school and the child calls it home early
- **THEN** no welcome banner shows

#### Scenario: A party is waiting
- **WHEN** the pet comes home from grandma's while it is owed a growing-up party
- **THEN** the welcome banner shows first, and the party plays after it at the next touch
