# Spec Delta

## ADDED Requirements

### Requirement: Every hatched animal is alive
Every hatched animal SHALL follow the care rules on its own, whether or not it is the active animal: need decay at its own stage's rate, poop, weight drift, school at 1/4 speed, the night pause, morning appetite, sickness, recovery timers and going to grandma's. An egg or an animal not yet started SHALL stay frozen.

#### Scenario: Swap back later
- **WHEN** on a Saturday at 10:00 the child swaps from a grown-up panda with Hunger 80 to the duck, and swaps back to the panda at 12:00
- **THEN** the panda's Hunger is 50, as if it had been on screen

#### Scenario: Night pauses everyone
- **WHEN** the duck is not on screen and sleeps through the night window
- **THEN** its needs, poop and sick timers do not advance during that night

#### Scenario: Everyone wakes hungry
- **WHEN** the panda is on screen, the duck is not, and the night ends at 07:00
- **THEN** both have Hunger at most 25 and Thirst at most 30

#### Scenario: Off screen and forgotten
- **WHEN** the duck is not on screen and its Hunger has been 0 for 2 hours of world time
- **THEN** the duck is sick, and after 24 more hours of world time sick it goes to grandma's

#### Scenario: Eggs wait
- **WHEN** the flamingo has been picked once and is still an egg, and the child swaps away from it for a day
- **THEN** the flamingo's egg and its needs are exactly as they were

#### Scenario: First boot after the update
- **WHEN** the duck was saved frozen with Hunger 60 under the previous firmware, and the device boots the new firmware in the daytime a few minutes after it was last on
- **THEN** the duck starts living from Hunger 60, with no reset

### Requirement: Care reaches only the animal on screen
Care actions SHALL apply only to the active animal. To feed, clean, play with, cure, tuck in or call home another animal, the child SHALL swap to it first.

#### Scenario: Feeding one
- **WHEN** the panda is on screen with Hunger 30, the duck is off screen with Hunger 30, and the child gives a meal
- **THEN** the panda's Hunger is 100 and the duck's Hunger is still 30

### Requirement: An off-screen grumpy mood waits
Each hatched animal SHALL be tucked in on its own. An animal that missed its bedtime and is not on screen at the wake time SHALL keep its grumpy mood until it is next shown. Its 30 minutes of grumpy awake time SHALL count only while it is on screen. A grumpy mood that was never shown SHALL end at the next bedtime.

#### Scenario: Only one tucked in
- **WHEN** at 20:10 the child tucks in the panda and does not tuck in the duck before 21:00
- **THEN** the next morning the panda is not grumpy and the duck is

#### Scenario: Seen after school
- **WHEN** the duck missed its bedtime, and at 16:00 the child swaps to it while none of its needs is low and it is not sick
- **THEN** the duck shows its grumpy mood

#### Scenario: Never shown that day
- **WHEN** the duck missed its bedtime and the child does not swap to it before the next bedtime
- **THEN** its grumpy mood ends at that bedtime, and it is not grumpy the morning after if it was tucked in that night

### Requirement: Picker shows who needs care
In the species picker, each hatched animal's tile SHALL show at most one small badge:
1. the house while it is at grandma's;
2. else, in the night window, the moon while it is not tucked in, and nothing once it is;
3. else its wish: medicine while it is sick, or its lowest need below 40.

No badge SHALL show at school or when nothing is needed. Eggs SHALL show none.

#### Scenario: Hungry duck
- **WHEN** the duck is home, well, awake in the daytime with Hunger 20 and every other need above 40, and the picker is opened
- **THEN** the duck's tile shows the food badge

#### Scenario: Bedtime round
- **WHEN** it is 20:15, the panda is tucked in and the duck is not, and the picker is opened
- **THEN** the duck's tile shows the moon and the panda's tile shows no badge, even if one of its needs is below 40

#### Scenario: At grandma's
- **WHEN** the giraffe is at grandma's and the picker is opened
- **THEN** the giraffe's tile shows the house

#### Scenario: School day
- **WHEN** it is 10:00 on a school day and the picker is opened
- **THEN** no tile shows a badge

### Requirement: The animals button shows when another animal needs care
While any hatched animal other than the active one has a moon or wish badge, the Grove's animals button SHALL show a small dot, on both the home and the away page. An animal at grandma's or at school SHALL NOT light the dot. The dot SHALL appear or hide within a minute of the change.

#### Scenario: Another animal is thirsty
- **WHEN** the panda is on screen and well, and the duck is home with Thirst 25
- **THEN** the animals button shows the dot

#### Scenario: All cared for
- **WHEN** the child swaps to the duck, gives it a drink, and no other animal has a badge
- **THEN** within a minute the animals button shows no dot

#### Scenario: Only grandma's
- **WHEN** the only other animal that needs anything is the giraffe, at grandma's
- **THEN** the animals button shows no dot

## MODIFIED Requirements

### Requirement: Calling home early from school
While the pet is at school, a call-home action SHALL bring every hatched animal home for the rest of that day's school window, so that holidays and sick days still work. The world clock SHALL then run at normal speed for each of them. The early return SHALL end when the school window ends.

#### Scenario: Holiday
- **WHEN** it is a weekday holiday at 10:00 and the child uses call-home
- **THEN** the pet comes home, care works normally, and it does not leave for school again until the next school day

#### Scenario: Everyone comes home
- **WHEN** on a sick day at 10:00 the child calls the panda home and then swaps to the duck
- **THEN** the duck is home too, its needs run at normal speed, and it can be cared for

### Requirement: Gentle catch-up after power loss
On boot, if network time is known and a valid last-seen time is saved, every hatched animal SHALL catch up the time it was off. The rules for the gap SHALL be the same as for awake time: night counts 0, school counts 1/4, and the result is capped at 4 hours of world time. If the device was off for at least 15 minutes, the active pet SHALL say "I napped while you were gone!" A shorter gap, such as an ordinary reset or reflash, SHALL be caught up silently.

#### Scenario: Battery died overnight
- **WHEN** the battery died at 21:00 and the device is plugged in at 07:30 the next day
- **THEN** only the 30 minutes after wake time count, so Fun and Hygiene barely change, and the pet wakes hungry and thirsty (see "Morning appetite")

#### Scenario: Off for a weekend
- **WHEN** the device was off for two days
- **THEN** at most 4 hours of world time is caught up and the pet says it napped

#### Scenario: Every animal catches up
- **WHEN** the duck is a grown-up off screen with Hunger 90, and the device is off from 13:00 to 16:00 on a Saturday
- **THEN** after boot the duck's Hunger is 45, and only the active pet says it napped

### Requirement: Care runs on while the screen is dark
While the device sleeps with its screen dark, every hatched animal SHALL follow the care rules exactly as if the screen were on: night counts 0, school counts 1/4, and decay, poop, sickness, grandma's and the missed-bedtime rule all apply. The catch-up cap and its floor of 25 SHALL NOT apply to time spent dark, and waking SHALL NOT show "I napped".

#### Scenario: Dark through a school day
- **WHEN** the device goes dark at 08:00 on a school day with every need at 100, and the child taps it at 16:30
- **THEN** the needs show 30 minutes at full speed, 7 hours at 1/4 speed and 1 hour at full speed, exactly as if the screen had stayed on

#### Scenario: Dark overnight
- **WHEN** the device goes dark at 19:50 and wakes at 07:10
- **THEN** only the 10 minutes before bedtime and the 10 minutes after the wake time count against the needs

#### Scenario: Forgotten for two days
- **WHEN** the device is dark and untouched for two days with network time known
- **THEN** the pet gets hungry, can get sick and can go to grandma's exactly as if the screen had been on, and it never dies

#### Scenario: Missed bedtime while dark
- **WHEN** the device is dark from 19:00, lights up at bedtime, and nobody tucks the pet in within the hour
- **THEN** the pet is grumpy after the next wake time, as with the screen on

#### Scenario: Off-screen animals in the dark
- **WHEN** the device is dark from 13:00 to 15:00 on a Saturday and the duck, a grown-up, is off screen with Hunger 80
- **THEN** when the child swaps to the duck, its Hunger is 50

## REMOVED Requirements

### Requirement: Inactive animals stay frozen
**Reason**: The child wants every hatched animal to be alive, not only the one on screen. Replaced by "Every hatched animal is alive".
**Migration**: Nothing to do. The save already holds a care block per animal. At the first boot after the update, each hatched animal starts living from its saved values, and the boot catch-up applies to it like any other (capped at 4 hours, floor 25).
