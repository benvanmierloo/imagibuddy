# Spec Delta

## ADDED Requirements

### Requirement: Weight drifts back toward the start
Every 2 hours of world time, weight SHALL move 1 step toward 20. A weight of 20 SHALL stay 20. Like every world-clock timer, the drift SHALL pause at night and at grandma's and run at 1/4 speed at school. Boot catch-up SHALL apply the drift for the caught-up world time. The time carried toward the next drift step need not survive a reboot.

#### Scenario: A treat day fades
- **WHEN** weight is 30 and 8 hours of world time pass with no snack or play
- **THEN** weight is 26

#### Scenario: A lean pet fills back out
- **WHEN** weight is 12 and 4 hours of world time pass with no snack or play
- **THEN** weight is 14

#### Scenario: Night keeps the shape
- **WHEN** a pet with weight 30 sleeps through a 10-hour night
- **THEN** its weight is still 30 in the morning

#### Scenario: Catch-up drifts too
- **WHEN** the device was off and boot catch-up applies 4 hours of world time to a pet with weight 25
- **THEN** its weight is 23

### Requirement: Weight shows as body width
The pet's body SHALL be drawn narrower or wider with its weight: 0.85 times as wide at weight 10, exactly as cut from 18 to 22, and 1.25 times as wide at 40, in a straight line between 10 and 18 and between 22 and 40. Only the body's width SHALL change; the head, the height and the feet stay as they are. Weight SHALL NOT be shown as a number, word or badge, and SHALL NOT change any expression or emotion.

#### Scenario: Normal pet
- **WHEN** a grown-up has weight 20
- **THEN** its body is drawn exactly as cut

#### Scenario: Round pet
- **WHEN** a grown-up has weight 40
- **THEN** its body is drawn 1.25 times as wide, its head is unchanged and it stands on the same spot

#### Scenario: Slim pet
- **WHEN** a grown-up has weight 10
- **THEN** its body is drawn 0.85 times as wide

#### Scenario: A snack fills it out
- **WHEN** a pet with weight 30 is given a snack
- **THEN** after the snack its body smoothly widens to the width for weight 32

#### Scenario: Each animal keeps its own shape
- **WHEN** the child swaps from a round panda to a duck with weight 20
- **THEN** the duck is drawn exactly as cut, and swapping back shows the panda round again
