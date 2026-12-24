# Spec Delta

## MODIFIED Requirements

### Requirement: Counted books
Every BOOK tap SHALL start reading as today. A read SHALL count as one book when it ends, if at the tap the pet was hatched, home, awake (before the tap wakes it from a nap) and not already reading, and at the end the same animal is active and home with the picker closed. Each animal SHALL keep its own count, and its counted books SHALL be at least 20 minutes apart. The first read after power-up SHALL not wait. Reading keeps its care and style effects.

#### Scenario: First book counts
- **WHEN** the hatched panda is awake at home, the child taps BOOK, and the reading ends
- **THEN** the panda's book count rises by one

#### Scenario: Tapping again right away
- **WHEN** the panda's last counted book was 3 minutes ago and the child taps BOOK again
- **THEN** the panda reads, and its book count stays the same

#### Scenario: Tap while already reading
- **WHEN** the panda is reading and the child taps BOOK again
- **THEN** the read goes on and counts at most once

#### Scenario: Reading in bed
- **WHEN** the pet is asleep and the child taps BOOK
- **THEN** the book does not count

#### Scenario: Holding BOOK for the picker
- **WHEN** the hatched panda is awake at home, no book counted in the last 20 minutes, and the child holds BOOK for 5 seconds
- **THEN** the species picker does not open, and the read counts as one book when it ends, as after a tap

#### Scenario: Picker opened during the read
- **WHEN** the child taps BOOK, goes to the Grove, and has the species picker open when the reading ends
- **THEN** that read does not count

#### Scenario: Swapped during the read
- **WHEN** the child taps BOOK on the panda and swaps to the duck before the reading ends
- **THEN** neither the panda nor the duck gains a book

#### Scenario: After a power cut
- **WHEN** the panda's last counted book was 5 minutes before the device lost power, and the child reads right after it boots
- **THEN** that book counts

#### Scenario: Books per animal
- **WHEN** the panda has read 5 books and the child swaps to the duck, which has read none
- **THEN** the duck's book count is 0 and the panda's stays 5

#### Scenario: Each animal waits on its own
- **WHEN** the panda's book counted 2 minutes ago and the child swaps to the duck and reads a book
- **THEN** the duck's book counts
