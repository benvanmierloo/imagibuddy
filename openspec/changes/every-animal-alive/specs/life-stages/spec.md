# Spec Delta

## MODIFIED Requirements

### Requirement: Every animal keeps its own life
Every animal SHALL keep its own life record: hatch time, name, stage, egg warmth, style counters, style, gifts and pending party. Swapping animals SHALL NOT change another animal's record. A hatched animal's age SHALL follow its own hatch date, whether or not it is active. An inactive hatched animal's needs SHALL follow the care rules at its own stage's rate (care-rules "Every hatched animal is alive"). An inactive egg's needs SHALL stay frozen, and it SHALL NOT gain warmth.

#### Scenario: Away for a day
- **WHEN** the baby panda is swapped out on day 2 and picked again on day 3
- **THEN** the panda is a kid with its kid party pending, and the duck's record is unchanged

#### Scenario: Needs and age both move
- **WHEN** the kid duck is swapped out at 10:00 on a Saturday with Hunger 60, and picked again at 11:04
- **THEN** its Hunger is 40, at the kid's rate, as if it had been on screen

#### Scenario: Needs frozen, age not
- **WHEN** the kid duck is at grandma's with Hunger 60 for three days, and the child then picks it
- **THEN** it is three days older, with Hunger still 60

#### Scenario: Inactive egg waits
- **WHEN** the flamingo's egg is one-third warm and the child swaps away from it for a day
- **THEN** when picked again the egg is still one-third warm and its needs are unchanged

#### Scenario: Swap during a pending party
- **WHEN** a party is pending for the panda and the user swaps to the duck
- **THEN** no party plays for the duck, and the panda's party plays the next time it is active, awake and touched

### Requirement: Egg pauses care
While the active animal is an egg, its needs SHALL NOT change, it SHALL NOT become sick or go away, and boot catch-up SHALL NOT apply to it. When it hatches, its needs SHALL start full. Every other hatched animal SHALL keep following the care rules while the egg is on screen.

#### Scenario: Egg overnight
- **WHEN** the egg sits through a night, or the device is off for a day before the egg hatches
- **THEN** the egg is unchanged apart from its warmth, and the hatched baby starts with full needs

#### Scenario: The others live while an egg warms
- **WHEN** the duck's egg is on screen for 8 minutes in the daytime, and the panda is a hatched grown-up with Hunger 80
- **THEN** after the duck hatches, the panda's Hunger is 78

### Requirement: Little ones nap
During the day, outside school-mode hours, a baby SHALL nap for about 20 minutes after about 90 minutes awake, and a kid after about 3 hours awake. While napping, the pet SHALL look asleep and its needs SHALL NOT drop. Any tap or care action SHALL end the nap gently. Teens and grown-ups SHALL NOT nap. Only the active animal SHALL nap: an off-screen baby or kid takes no daytime nap, and its needs keep running.

#### Scenario: Baby nap
- **WHEN** a baby has been awake for about 90 minutes in the daytime
- **THEN** it falls asleep for about 20 minutes, and its needs hold steady meanwhile

#### Scenario: Tap ends a nap
- **WHEN** the user taps a napping baby
- **THEN** it wakes, and its next nap is a full awake period away

#### Scenario: Off screen, no nap
- **WHEN** a baby duck is off screen for 2 hours in the daytime
- **THEN** it takes no nap, and its needs drop for the whole 2 hours at the baby's rate
