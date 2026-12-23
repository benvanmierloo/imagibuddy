# care-rules Specification

## Purpose

Defines the pet's care rules: how its four needs change over time, school mode, sickness and recovery, going to grandma's instead of dying, meals, snacks and weight, bedtime, gentle catch-up after power loss, and how care state is saved. The rules are kind: the pet never dies and never punishes.

## Requirements

### Requirement: World clock
All need timers (decay, poop, sick onset, time sick) SHALL run on a world clock. The world clock SHALL be paused while the pet sleeps at night or is at grandma's. It SHALL run at 1/4 speed while the pet is at school. Otherwise it SHALL run at real-time speed.

#### Scenario: Night pauses the world
- **WHEN** the pet sleeps through a 10-hour night
- **THEN** no need decays, no poop appears and no sick timer advances during that night

#### Scenario: School slows the world
- **WHEN** the pet spends 4 real hours at school
- **THEN** its needs, poop and sick timers advance as if 1 hour had passed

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

### Requirement: Hygiene through poop
A poop SHALL appear every 70 minutes of world time, up to 4 on screen. Each poop timer tick SHALL lower Hygiene by 15, also when 4 poops are already showing. Hygiene SHALL NOT decay on a timer of its own. Cleaning SHALL remove all poop and restart the poop timer.

#### Scenario: Poop keeps counting at the cap
- **WHEN** 4 poops are showing, Hygiene is 40 and the poop timer ticks
- **THEN** no fifth poop appears and Hygiene drops to 25

#### Scenario: Hygiene empties in about 8 hours
- **WHEN** Hygiene is 100 and 8 h 10 min of world time pass with no cleaning
- **THEN** Hygiene is 0 and 4 poops are showing

### Requirement: Configured bedtime
The pet's night SHALL run from the configured bedtime to the configured wake time, in local time, every day. The compiled defaults from `care_config.h` are 20:00 and 07:00. The night window SHALL be independent of the sky's sunset/sunrise colours. Outside that window, the pet SHALL NOT sleep for the night.

#### Scenario: Bedtime starts the night
- **WHEN** the local clock reaches 20:00
- **THEN** the pet's night begins and it gets drowsy, waiting to be tucked in

#### Scenario: Summer evening
- **WHEN** it is 20:30 in summer and the sky still shows sunset colours
- **THEN** the pet is in its night window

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

### Requirement: Missed bedtime makes a grumpy morning
If the pet is not tucked in within 60 minutes after bedtime, it SHALL be grumpy after the next wake time. A tuck-in SHALL survive a reboot. A boot during the night SHALL NOT count as a new bedtime. A missed bedtime SHALL only affect the morning that directly follows it. Grumpy SHALL be a mood only. It SHALL show for up to 30 minutes of awake time, and only while no need is low and the pet is not sick. Any care action SHALL end it early. Grumpiness SHALL NOT change any need, weight or timer.

#### Scenario: Forgot to tuck in
- **WHEN** bedtime was 20:00 and nobody tucked the pet in by 21:00
- **THEN** at 07:00 the next morning the pet shows a grumpy mood

#### Scenario: Cheered up
- **WHEN** the pet is grumpy and the child plays with it
- **THEN** the grumpy mood ends and needs are exactly what play alone gives

#### Scenario: Reboot after tuck-in
- **WHEN** the pet was tucked in at 20:15 and the device reboots at 23:00
- **THEN** it is still tucked in and not grumpy the next morning

#### Scenario: Tucked in late but within the hour
- **WHEN** bedtime was 20:00 and the child tucked the pet in at 20:45
- **THEN** the pet is not grumpy the next morning

### Requirement: School mode
On the configured school days, between that day's start and end times (see "School hours per weekday"), the pet SHALL be at school. While it is at school, the pet SHALL be hidden and the after-school message SHALL show (NL "Tot na school!", EN "See you after school!"). The world clock SHALL run at 1/4 speed. At that day's end time, the pet SHALL be home again.

#### Scenario: School morning
- **WHEN** it is Tuesday 08:30
- **THEN** the pet leaves for school and "see you after school!" shows

#### Scenario: Weekend
- **WHEN** it is Saturday 10:00
- **THEN** the pet is home and the world clock runs at normal speed

#### Scenario: After school
- **WHEN** it is Tuesday 15:30
- **THEN** the pet is home, and its needs show the slowed-down school-day decay

### Requirement: School hours per weekday
Each weekday SHALL have its own school start and end time, so school days may have different hours. The compiled defaults from `care_config.h` are Monday–Friday, 08:30–15:30 local, the same on every school day. School mode, call-home, boot catch-up and the dark device's schedule wakes SHALL all use that day's own times.

#### Scenario: Wednesday half day
- **WHEN** Wednesday's school time is 08:30–12:00, the other school days are 08:30–15:30, and it is Wednesday 13:00
- **THEN** the pet is home and the world clock runs at normal speed

#### Scenario: Each day its own end
- **WHEN** Wednesday's school time is 08:30–12:00 and Thursday's is 08:30–15:30
- **THEN** the pet comes home at 12:00 on Wednesday and at 15:30 on Thursday

#### Scenario: Catch-up across a short day
- **WHEN** the device was off from Wednesday 09:00 to 14:00, and Wednesday's school time is 08:30–12:00
- **THEN** 09:00–12:00 counts at 1/4 speed and 12:00–14:00 at full speed

### Requirement: Calling home early from school
While the pet is at school, a call-home action SHALL bring every hatched animal home for the rest of that day's school window, so that holidays and sick days still work. The world clock SHALL then run at normal speed for each of them. The early return SHALL end when the school window ends.

#### Scenario: Holiday
- **WHEN** it is a weekday holiday at 10:00 and the child uses call-home
- **THEN** the pet comes home, care works normally, and it does not leave for school again until the next school day

#### Scenario: Everyone comes home
- **WHEN** on a sick day at 10:00 the child calls the panda home and then swaps to the duck
- **THEN** the duck is home too, its needs run at normal speed, and it can be cared for

### Requirement: Sickness starts after two hours at zero
The pet SHALL become sick after Hunger or Hygiene has stayed at 0 for 2 hours of world time. The onset timer SHALL reset whenever neither need is at 0. Once sick, the pet SHALL stay sick, even after the needs rise, until it recovers. Thirst and Fun at 0 SHALL NOT cause sickness.

#### Scenario: Two hours hungry
- **WHEN** Hunger has been 0 for 2 hours of world time
- **THEN** the pet becomes sick

#### Scenario: Fed in time
- **WHEN** Hunger has been 0 for 1 h 50 min and the child gives a meal
- **THEN** the onset timer resets and the pet does not become sick

#### Scenario: Sickness is not cured by the stat alone
- **WHEN** the pet is sick and only one meal raises Hunger to 100
- **THEN** the pet is still sick

### Requirement: Recovering from sickness
A sick pet SHALL recover when it is given medicine, or after it has received two care actions since becoming sick. Care actions are meal, snack, drink, play, clean and tuck-in. Reading does not count. On recovery, the sick state and both sick timers SHALL reset. Medicine SHALL do nothing when the pet is not sick.

#### Scenario: Medicine
- **WHEN** the pet is sick and the child gives medicine
- **THEN** the pet is no longer sick

#### Scenario: Two care actions
- **WHEN** the pet is sick and the child gives a meal and then cleans it
- **THEN** the pet is no longer sick after the second action

#### Scenario: Still empty after recovery
- **WHEN** the pet recovers through two drinks while Hunger is still 0
- **THEN** it is not sick, and the 2-hour onset timer starts again from zero

### Requirement: Going to grandma's instead of dying
The pet SHALL never die. After the pet has been sick for 24 hours of world time, it SHALL go to grandma's. At grandma's, the world clock SHALL be paused: no decay, poop or sickness. The pet SHALL be hidden, and a house the child can tap SHALL show.

#### Scenario: A day sick
- **WHEN** the pet has been sick for 24 hours of world time without recovering
- **THEN** it goes to grandma's, the pet is hidden and the house shows

#### Scenario: Nothing changes while away
- **WHEN** the pet has been at grandma's for three days
- **THEN** its needs, poop count and weight are exactly what they were when it left

### Requirement: Coming home from grandma's
Tapping the house SHALL bring the pet home. Each of Hunger, Thirst, Fun and Hygiene SHALL become at least 50 (a need already above 50 keeps its value). Poop SHALL be 0. The pet SHALL not be sick, and both sick timers SHALL be 0. Weight, name, age and every progress or care counter SHALL keep their values: nothing is lost.

#### Scenario: Half needs
- **WHEN** the pet comes home with Hunger 0, Thirst 12, Fun 70 and Hygiene 0
- **THEN** Hunger is 50, Thirst is 50, Fun is 70, Hygiene is 50, and poop is 0

#### Scenario: Nothing lost
- **WHEN** the pet comes home after a week at grandma's
- **THEN** its weight and all saved progress counters equal their values before it left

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

### Requirement: Care while away or at school
While the pet is at school or at grandma's, the view SHALL stay in the Grove, and the Grove's bar SHALL offer only call-home and the animals button. No care action SHALL be possible. The animals button SHALL still open the species picker.

#### Scenario: Buttons rest while away
- **WHEN** the pet is at grandma's
- **THEN** no meal, drink, play, bath or book can be given, and the needs are unchanged

#### Scenario: Picker still works
- **WHEN** the pet is at school and the child taps the animals button
- **THEN** the species picker opens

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

### Requirement: Weight
Weight SHALL be a whole number between 10 and 40. A new pet SHALL start at 20. Play SHALL burn 1 weight per play, and a snack SHALL add 2. Weight SHALL have no penalty and SHALL NOT make the pet sick, sad or leave.

#### Scenario: Play burns weight
- **WHEN** weight is 22 and the child plays
- **THEN** weight is 21 and Fun rises as play always does

#### Scenario: Clamped
- **WHEN** weight is 40 and the child gives a snack
- **THEN** weight stays 40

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

### Requirement: Catch-up is kind
Catch-up SHALL NOT lower any need below 25, and SHALL NOT lower a need that is already below 25. It SHALL NOT advance the sick-onset or time-sick timers. It SHALL NOT send the pet to grandma's, and it SHALL NOT make the pet grumpy. Poop and Hygiene SHALL follow the normal poop timer for the caught-up time, within the same floor.

#### Scenario: Catch-up never empties a need
- **WHEN** Hunger was 30 and 4 hours of world time are caught up
- **THEN** Hunger is 25 and the pet is not sick

#### Scenario: A pet at grandma's stays there unchanged
- **WHEN** the pet was at grandma's when power was lost
- **THEN** nothing is caught up and it is still at grandma's on boot

### Requirement: Implausible gaps are ignored
Catch-up SHALL be skipped if the saved last-seen time is unknown, earlier than 2025-01-01, or later than the current time.

#### Scenario: Clock went backwards
- **WHEN** the saved last-seen time is later than the network time at boot
- **THEN** nothing is caught up and the pet loads exactly as saved

### Requirement: Clock-unknown fallback
When network time could not be set at boot, the pet SHALL skip catch-up, school mode and bedtime grumpiness, and SHALL save last-seen as unknown. Instead of the night window, the pet SHALL fall asleep (world paused) after 2 hours without a touch, and wake on the next touch.

#### Scenario: Offline night
- **WHEN** there is no WiFi at boot and nobody touches the device from 21:00 until 07:00
- **THEN** the pet sleeps from about 23:00, its needs pause, and it is not sick in the morning

#### Scenario: Offline then online
- **WHEN** the device ran offline, lost power, and later boots with network time
- **THEN** no catch-up happens, because last-seen was saved as unknown

### Requirement: Care state survives power loss
For each animal, the save SHALL hold these values:
- the four needs and the poop count;
- weight;
- whether the pet is sick or at grandma's;
- the sick-onset and time-sick timers to the minute;
- tonight's tuck-in and grumpy-morning flags.

It SHALL also hold the active animal and a last-seen time. Last-seen SHALL be rewritten at least every 5 minutes while the clock is known.

#### Scenario: Reboot doesn't cure
- **WHEN** the pet is sick and the device reboots
- **THEN** it is still sick, and its time-sick timer continues from the saved minute

#### Scenario: Last-seen stays fresh
- **WHEN** the device runs for 30 minutes with no need changing
- **THEN** the saved last-seen time is no more than 5 minutes old

### Requirement: Save migration keeps every animal
On the first boot after the update, a save in the previous format SHALL be migrated, not reset. Each animal's needs and poop SHALL be kept. Weight SHALL start at 20. Sick SHALL be cleared. A pet saved as dead SHALL become at grandma's. Last-seen SHALL be unknown. A save in neither format SHALL start fresh, without a boot loop.

#### Scenario: Upgrade keeps stats
- **WHEN** the giraffe was saved in the previous format with Hunger 40 and 2 poops
- **THEN** after the update it boots with Hunger 40, 2 poops and weight 20

#### Scenario: Prank-dead pet
- **WHEN** the panda was saved as dead in the previous format
- **THEN** after the update the panda is at grandma's and can be called home

### Requirement: Configured care settings
The care rules SHALL read their schedule from one configured schedule. Its defaults SHALL be compiled in from one configuration header (`care_config.h`):
- the school days, and one school start and end time that applies to every school day;
- bedtime and wake time;
- the child's birthday (month and day).

This change offers no on-device editing. A later change, such as first-time setup, MAY override the configured values at runtime, including a different start and end time for each weekday.

#### Scenario: Change the school schedule
- **WHEN** a developer changes the school end time in the configuration header and reflashes
- **THEN** the pet comes home from school at the new time on every school day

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
