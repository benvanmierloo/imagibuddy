## MODIFIED Requirements

### Requirement: Meal fills the tummy
The FEED action SHALL be a meal: it SHALL set Hunger to 100 and leave weight unchanged. When Hunger is 80 or more, the pet SHALL refuse the meal (see "Full or not thirsty pets refuse").

#### Scenario: Meal
- **WHEN** Hunger is 20 and the child gives a meal
- **THEN** Hunger is 100 and weight is unchanged

#### Scenario: Meal refused when full
- **WHEN** Hunger is 85 and the child gives a meal
- **THEN** Hunger stays 85 and the pet says it is full

### Requirement: Snack adds happiness and weight
A snack SHALL add 15 Fun, 10 Hunger and 2 weight, each clamped to its range. Unlike a meal, a snack SHALL be taken until Hunger is 100; only at Hunger 100 SHALL the pet refuse it (see "Full or not thirsty pets refuse").

#### Scenario: Snack
- **WHEN** Fun is 40, Hunger is 50, weight is 20 and the child gives a snack
- **THEN** Fun is 55, Hunger is 60 and weight is 22

#### Scenario: A snack still fits after a meal
- **WHEN** Fun is 40, Hunger is 90, weight is 20 and the child gives a snack
- **THEN** Fun is 55, Hunger is 100 and weight is 22

#### Scenario: Snack refused when completely full
- **WHEN** Fun is 40, Hunger is 100, weight is 20 and the child gives a snack
- **THEN** Fun stays 40, Hunger stays 100, weight stays 20 and the pet says it is full

### Requirement: Tuck in and lights out
During the night window, a tuck-in care action SHALL put the pet to sleep at once and turn the lights out: the screen dims at once. A tap SHALL restore full brightness, and normal idle dimming then applies. A care action at night SHALL still wake the pet for 5 minutes, then it SHALL sleep again. Outside the night window, the tuck-in action SHALL NOT be offered. The world SHALL be paused at night whether or not the pet is tucked in.

#### Scenario: Tucked in
- **WHEN** it is 20:10 and the child uses tuck-in
- **THEN** the pet sleeps immediately and the screen dims

#### Scenario: Night snack after tuck-in
- **WHEN** the pet is tucked in with Hunger 60 and the child gives it a meal at 22:00
- **THEN** it eats, stays awake for 5 minutes, then sleeps again without needing another tuck-in

#### Scenario: A full pet keeps sleeping
- **WHEN** the pet is tucked in with Hunger 85 and the child gives it a meal at 22:00
- **THEN** the meal is refused and the pet stays asleep

#### Scenario: Untucked night still pauses needs
- **WHEN** it is 21:30, nobody has tucked the pet in, and an hour passes
- **THEN** the pet dozes and none of its needs change

### Requirement: Gentle catch-up after power loss
On boot, if network time is known and a valid last-seen time is saved, the active pet SHALL catch up the time it was off. The rules for the gap SHALL be the same as for awake time: night counts 0, school counts 1/4, and the result is capped at 4 hours of world time. If the device was off for at least 15 minutes, the pet SHALL say "I napped while you were gone!" A shorter gap, such as an ordinary reset or reflash, SHALL be caught up silently.

#### Scenario: Battery died overnight
- **WHEN** the battery died at 21:00 and the device is plugged in at 07:30 the next day
- **THEN** only the 30 minutes after wake time count, so Fun and Hygiene barely change, and the pet wakes hungry and thirsty (see "Morning appetite")

#### Scenario: Off for a weekend
- **WHEN** the device was off for two days
- **THEN** at most 4 hours of world time is caught up and the pet says it napped

## ADDED Requirements

### Requirement: Need decay rates
Each need SHALL lose 1 point per its own interval of world time: Hunger every 4.0 minutes (empty in about 6 h 40), Thirst every 2.7 minutes (empty in about 4 h 30) and Fun every 4.8 minutes (empty in about 8 hours). Hygiene SHALL have no timer of its own (see "Hygiene through poop"). Each need SHALL stay within 0–100. The stage factor and school mode SHALL apply to each interval alike.

#### Scenario: Hunger empties between breakfast and a late lunch
- **WHEN** Hunger is 100 and 6 h 40 min of world time pass with no care
- **THEN** Hunger is 0

#### Scenario: Hungry by lunch
- **WHEN** a teen is fed at 07:00 on a day without school and has no more food
- **THEN** at 11:00 its Hunger is 40, and soon after it wishes for food

#### Scenario: Thirst empties fastest
- **WHEN** Thirst is 100 and 4 h 30 min of world time pass with no care
- **THEN** Thirst is 0

#### Scenario: Fun keeps its pace
- **WHEN** Fun is 100 and 8 hours of world time pass with no care
- **THEN** Fun is 0

#### Scenario: One step each
- **WHEN** Hunger, Thirst and Fun are 80 and 4.8 minutes of world time pass
- **THEN** Hunger is 79, Thirst is 79 and Fun is 79

### Requirement: Drink quenches thirst
The DRINK action SHALL add 50 Thirst, clamped to 100. When Thirst is 80 or more, the pet SHALL refuse the drink (see "Full or not thirsty pets refuse").

#### Scenario: Drink
- **WHEN** Thirst is 30 and the child gives a drink
- **THEN** Thirst is 80

#### Scenario: Drink clamps
- **WHEN** Thirst is 70 and the child gives a drink
- **THEN** Thirst is 100

#### Scenario: Drink refused when not thirsty
- **WHEN** Thirst is 80 and the child gives a drink
- **THEN** Thirst stays 80 and the pet says it is not thirsty

### Requirement: Full or not thirsty pets refuse
A refused meal, snack or drink SHALL change nothing: no need, weight, sickness or style counter changes, no reward burst and no eat or drink animation. It SHALL NOT count as a care action, so it SHALL NOT count toward recovery and SHALL NOT wake a sleeping pet. The pet SHALL say "I'm full!" for a meal or snack, or "I'm not thirsty!" for a drink, in a speech bubble in the current language.

#### Scenario: A refusal does not cure
- **WHEN** the pet is sick with Hunger 90 and the child gives a meal
- **THEN** the meal is refused, the pet says it is full, and it is still sick with no care action counted

#### Scenario: Just below the line
- **WHEN** Hunger is 79 and the child gives a meal
- **THEN** the pet eats and Hunger is 100

### Requirement: Morning appetite
When a hatched pet that is not at grandma's wakes in the morning, Hunger SHALL drop to 25 and Thirst to 30 if they are higher. A need already at or below its morning value SHALL stay as it is. Thirst wakes a little higher because it drains faster, so the pet wakes hungry and stays hungry until breakfast, and is thirsty right after it. Waking is the end of the night window. A boot whose time off spans a wake time SHALL count as waking, after catch-up. Without a known clock, there is no morning appetite.

#### Scenario: Wakes up hungry and thirsty
- **WHEN** the pet went to sleep with Hunger 77 and Thirst 60, and the night ends at 07:00
- **THEN** at 07:00 Hunger is 25 and Thirst is 30, the pet looks hungry and wishes for food, and Fun and Hygiene are unchanged

#### Scenario: Still hungry before breakfast
- **WHEN** a teen woke at 07:00 and 20 minutes pass with no care
- **THEN** it still looks hungry and wishes for food

#### Scenario: Already hungrier
- **WHEN** the night ends while Hunger is 20 and Thirst is 50
- **THEN** Hunger stays 20 and Thirst is 30

#### Scenario: Breakfast, then a drink
- **WHEN** the pet woke with Hunger 25 and Thirst 30, and the child gives a meal 20 minutes later
- **THEN** Hunger is 100 and the pet now looks thirsty and wishes for a drink

#### Scenario: Plugged in after the night
- **WHEN** the device was off from 21:00 and is plugged in at 07:30 the next day
- **THEN** after catch-up, Hunger is at most 25 and Thirst at most 30

#### Scenario: A daytime reflash is not a morning
- **WHEN** the device is reflashed at 14:00 and was off for 2 minutes
- **THEN** Hunger and Thirst are unchanged by the boot

#### Scenario: Away at grandma's
- **WHEN** the night ends while the pet is at grandma's
- **THEN** its needs stay exactly as they were

## REMOVED Requirements

### Requirement: Slow need decay
**Reason**: Hunger, Thirst and Fun no longer share one 4.8-minute rate; its scenarios ("A full need empties in about a working day", "One step") describe the old shared pace.
**Migration**: Replaced by "Need decay rates" (Hunger 4.0 min, Thirst 2.7 min, Fun 4.8 min per point). No save change.
