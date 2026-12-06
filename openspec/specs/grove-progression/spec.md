# grove-progression Specification

## Purpose

Defines how each animal's grove grows with good care, and what the child can do there. Covers:
- the daily care stars, what earns one, and the star bar;
- what makes a good-care day;
- the levels and the flowers, pond, swing and treehouse they unlock, and how unlocks are drawn in any biome;
- the ball, visits and show-off tricks;
- the morning reveal, and how progress is kept.

Progress only ever grows.

## Requirements

### Requirement: Daily care stars
Each day, the active animal SHALL collect care stars: one for each care action that meets a need, as defined in "Care that counts" and "One star per kind of care each hour". Stars SHALL be counted, not named: the day holds how many were earned. A star SHALL never be taken away.

#### Scenario: Morning meal
- **WHEN** the panda has no stars today, its Hunger is 25, and the child gives it a meal
- **THEN** the panda has one star today

#### Scenario: Second meal
- **WHEN** the panda got a star for a meal at 07:15, and at 09:30 its Hunger is 66 and it eats another meal
- **THEN** the second meal earns no star, because the tummy meter was green, and the panda still has one star

#### Scenario: One minute in the morning
- **WHEN** the panda has no stars today, it woke with Hunger 25, Thirst 30 and Fun 75, and at 07:15 the child gives it a meal, a drink and a quick play
- **THEN** the panda has two stars: the meal and the drink count, and the quick play does not because Fun was green

### Requirement: Care that counts
A meal, a drink, a play or a finished bath SHALL earn a star only when the meter it fills was below 60 (yellow or red) just before the care. A play is a quick play, a kick, a grove visit, a cuddle session or a game that counts as play. The first tuck-in of the night SHALL earn a star. Snacks, books and medicine SHALL earn no star.

#### Scenario: Green meter
- **WHEN** the panda's Fun is 70 and the child gives it a quick play
- **THEN** the panda plays as usual and earns no star

#### Scenario: A game on a bored pet
- **WHEN** the panda's Fun is 40 and the child finishes a catch round with 4 catches
- **THEN** the panda earns a star

#### Scenario: Tucked in twice
- **WHEN** the child tucks the panda in at 20:10, it is woken for a drink at 21:00, and the child tucks it in again at 21:05
- **THEN** only the 20:10 tuck-in earns a star

### Requirement: One star per kind of care each hour
Each animal SHALL earn at most one star per kind of care in any hour. The kinds are meal, drink, play, bath and tuck-in. A care action within the hour SHALL still happen in full, without a star. After a restart, the hour SHALL start over.

#### Scenario: A very bored pet
- **WHEN** the panda's Fun is 20, and the child gives it a quick play (Fun 45) and another one a minute later
- **THEN** the first play earns a star and the second does not

#### Scenario: One sitting
- **WHEN** at 17:00 every meter of the panda is red, and the child spends twenty minutes giving every kind of daytime care as often as the pet accepts it
- **THEN** the panda earns at most four stars in that time: one each for a meal, a drink, a play and a bath

### Requirement: No bedtime star in the early morning
A tuck-in between the day change and the wake time SHALL put the pet to sleep as usual but SHALL earn no star, so it cannot count toward the day that has just begun.

#### Scenario: Early-morning tuck-in
- **WHEN** the wake time is 07:00 and the child tucks the panda in at 06:30
- **THEN** the panda sleeps as for any tuck-in, and no star is earned for either day

### Requirement: The star bar
The Grove's bar SHALL show six stars in a row. As many stars as were earned today, up to six, SHALL be gold, from the left. The others SHALL be pale with an outline. The sixth star SHALL carry a small flower mark, showing that six stars grow a flower. Stars beyond six SHALL keep the bar full. No text SHALL be needed to read it.

#### Scenario: Checking progress
- **WHEN** the panda earned four stars today and the child opens the Grove
- **THEN** the four left stars are gold, the last two are pale, and the sixth shows its flower mark

#### Scenario: A busy day
- **WHEN** the panda earned eight stars today
- **THEN** all six stars are gold

### Requirement: A star pops where the care happens
When a care action earns a star, a star SHALL pop from the pet in the room where the care happened. If the Grove is shown, the bar's newly filled star SHALL also sparkle. A care action that earns no star SHALL pop no star; its own reactions stay as they are.

#### Scenario: Bath star in the bathroom
- **WHEN** the panda's Hygiene is 40 and the child finishes a bath in the Bathroom
- **THEN** a star pops from the pet there, and one more star is gold the next time the Grove is shown

#### Scenario: No second pop
- **WHEN** the child gives a meal while the tummy meter is green
- **THEN** the pet eats as usual and no star pops

### Requirement: Good-care day
A day SHALL be a good-care day when the animal earned at least six stars on it. A day with fewer stars SHALL simply not count. It SHALL NOT be shown as a failure and SHALL NOT reduce anything.

#### Scenario: Three stars
- **WHEN** the panda earned three stars yesterday
- **THEN** yesterday does not count, its good-care days and level are unchanged, and nothing sad is shown

#### Scenario: A quiet day
- **WHEN** the panda earned only one star yesterday
- **THEN** its good-care days and level are unchanged and nothing sad is shown

#### Scenario: Six stars
- **WHEN** the panda earned two stars in the morning, three after school and one at its tuck-in yesterday
- **THEN** yesterday counts as a good-care day for the panda

### Requirement: What a day is
A grove day SHALL run from 03:00 to the next 03:00, local time, or from the configured wake time when that is earlier than 03:00. An evening and the hours after midnight SHALL belong to the same day; care from the day change on SHALL belong to the new day. When network time is unknown, a grove day SHALL be 24 hours of powered-on time, counted across reboots and through the device's sleep.

#### Scenario: Late tuck-in
- **WHEN** the child tucks the pet in at 00:20
- **THEN** its star counts for the same grove day as that evening's meal

#### Scenario: Breakfast before the wake time
- **WHEN** the wake time is 07:00, the panda earned stars yesterday evening, and the child gives it a meal at 06:45 with Hunger 25
- **THEN** the meal's star is the first of a new day, and yesterday's stars are no longer shown

#### Scenario: No clock
- **WHEN** the device has no network time and has been running for 24 hours since the last day began
- **THEN** a new day begins and yesterday is scored

### Requirement: Each day credited once
A day SHALL be scored when the next grove day begins for that animal: at the day change, at boot, at activation, or just before a star is earned in a later day. A day's stars SHALL be scored before they are cleared. Each day SHALL add at most one good-care day. Days when the device was off or the animal was inactive SHALL add nothing and take nothing.

#### Scenario: Reboots on the same day
- **WHEN** the device reboots three times on the day after a good-care day
- **THEN** the good-care days rose by exactly one

#### Scenario: Care just before the reset
- **WHEN** the panda has five stars today, and the child swaps to it and gives a meal with Hunger 50 at 02:50, before the 03:00 day change
- **THEN** the meal's star counts for the same day, and from 03:00 that day is credited once

#### Scenario: Off for a weekend
- **WHEN** the device was off from Friday night to Monday morning
- **THEN** Friday is scored at Monday's boot if it was good, and Saturday and Sunday add nothing

### Requirement: Each animal grows its own grove
Stars, good-care days and grove level SHALL belong to the animal that received the care. A species swap SHALL keep each animal's progress unchanged. An animal's stars from before a swap SHALL still count for its own day.

#### Scenario: Swap mid-day
- **WHEN** the panda earned five stars, the child swaps to the duck, and swaps back the same day to give the panda a bath with Hygiene 40
- **THEN** the panda has six stars today and the duck has none from the panda's care

### Requirement: Grove levels
Good-care days SHALL unlock, in order:
- flowers at 1 good-care day;
- a pond at 3;
- a swing at 5;
- a treehouse at 8.

From the first good-care day, each good-care day SHALL add one flower, up to 8. Levels and flowers SHALL never decrease, including after sickness, grandma's or power loss.

#### Scenario: Third good day
- **WHEN** the panda reaches 3 good-care days
- **THEN** its grove shows 3 flowers and a pond

#### Scenario: After grandma's
- **WHEN** the panda with a swing went to grandma's and is called home
- **THEN** its grove still has the swing and all its flowers

### Requirement: Morning reveal
When a day is scored as a good-care day, a banner SHALL say the grove grew and name the new unlock, with a sparkle burst. If the Grove is shown, the burst SHALL be at the new or added unlock; otherwise it SHALL play the next time the Grove is shown. A reveal SHALL play at most once per scored day.

#### Scenario: Wake to a new pond
- **WHEN** the third good-care day is scored overnight, the screen lights at 07:00 in the Grove, and the child taps it at 07:10
- **THEN** a "your grove grew!" banner shows at that tap, and the pond sparkles

#### Scenario: The waking tap counts
- **WHEN** a reveal is pending and the child taps the dark screen in the afternoon
- **THEN** the screen lights, the tap presses nothing, and the banner shows

#### Scenario: Nobody there
- **WHEN** the screen lights at 07:00 with a reveal pending and nobody touches it before it goes dark again
- **THEN** no banner shows, and the reveal is still pending for the next touch

### Requirement: The reveal waits for the child
A pending reveal SHALL wait until the child touches the screen while the pet is awake, home and not busy. A tap that wakes a dark screen SHALL count as that touch. A reveal SHALL NOT play to a screen nobody has touched.

#### Scenario: Schedule wake, then a tap
- **WHEN** a reveal is pending, the screen lights by itself at 07:00, and the child taps it at 07:10
- **THEN** the banner shows at that tap

### Requirement: Unlocks drawn in any biome
Unlocks SHALL be drawn as shapes, with no picture files, in every biome, including biomes with no trees: the treehouse SHALL bring its own trunk. The pond SHALL show the current sky colour. Unlocks SHALL stay clear of the pet's area and the arrow tabs, and SHALL NOT cover a poop.

#### Scenario: Treehouse in the lagoon
- **WHEN** the flamingo, whose biome has no trees, reaches 8 good-care days
- **THEN** a treehouse on its own trunk appears beside the pet and covers neither the pet nor a poop

#### Scenario: Pond at night
- **WHEN** a grove with a pond changes from day to night
- **THEN** the pond's water changes with the sky to the night colour

### Requirement: Unlock layering
The pond, swing and treehouse SHALL appear in front of the biome's trees and sky, and behind its grass and the pet. Flowers SHALL appear in front of the grass and behind the pet and foreground effects.

#### Scenario: Grass before the swing
- **WHEN** grass blades sway in front of the swing's legs
- **THEN** the blades are drawn over the swing, and the pet is drawn over both

### Requirement: Biomes may adjust their grove
A biome SHALL be able to supply its own unlock positions, ball spot or drawing for any unlock. A biome that supplies none SHALL use the shared default layout and drawings, with no change to its existing data.

#### Scenario: Default layout
- **WHEN** the duck's marsh biome defines no grove layout
- **THEN** its unlocks appear at the default positions with the default drawings

### Requirement: The ball in the grass
An animal with a kick ball SHALL have it lying in the Grove's grass. A tap on it SHALL make the pet kick it, which counts as a play. An animal without a kick ball SHALL show no ball. Quick play SHALL NOT include the kick.

#### Scenario: Kick in the grove
- **WHEN** the cheetah is home, awake and idle with Fun 45 and no play star in the last hour, and the child taps the ball in the grass
- **THEN** the cheetah kicks the ball, its Fun rises as for a play, and it earns a star

#### Scenario: No ball for the duck
- **WHEN** the duck, which has no kick ball, is in the Grove
- **THEN** no ball lies in the grass

### Requirement: Visiting the unlocks
A tap on the pond, the swing or the treehouse while the pet is awake, well, home and idle SHALL start a short visit of a few seconds. The pet SHALL go over toward the unlock while staying fully on screen, play there (sway with the swing, splash at the pond, wave up at the treehouse) and come back. A visit SHALL count as a quick play.

#### Scenario: Swing visit
- **WHEN** the panda has a swing and is awake and idle, and the child taps the swing
- **THEN** the panda goes to the swing, sways with it, comes back, and its Fun rises as for a quick play

### Requirement: Unlocks react when the pet can't visit
A tap on an unlock while the pet cannot visit SHALL only make the unlock react: the swing sways, the pond ripples, the treehouse's window lights up briefly. A tap on a flower SHALL make it wiggle. These reactions SHALL change no need, star or level.

#### Scenario: Sleepy pet
- **WHEN** the panda is asleep and the child taps the pond
- **THEN** the pond ripples, and the panda keeps sleeping with its needs unchanged

#### Scenario: Flower
- **WHEN** the child taps a flower
- **THEN** it wiggles and nothing else changes

### Requirement: Show-off tricks in the grove
In the Grove, a happy pet that is awake, idle, home and knows at least one trick SHALL now and then perform one of its learned tricks on its own, about once every 45 to 90 seconds. It SHALL NOT do so while a bubble is showing, after the doze has started, or in another room. A show-off trick SHALL change no need, point or star.

#### Scenario: Showing off
- **WHEN** the panda knows wink and bow, is happy and idle in the Grove, and nobody touches the screen for 2 minutes
- **THEN** it performs wink or bow on its own at least once before it dozes

#### Scenario: Not indoors
- **WHEN** the same panda is idle in the Kitchen
- **THEN** it performs no trick unless tapped

### Requirement: Grove progress survives power loss
Each animal's stars, the day they belong to, good-care days, last credited day and pending reveal SHALL be saved when they change and before the device sleeps, and restored at boot. A device with no saved grove record SHALL start every animal at no stars and no good-care days. A record saved under the old four-star rule SHALL load with an open good day (three or more old stars) still counting as good, and fewer old stars kept as that many stars.

#### Scenario: Battery runs flat overnight
- **WHEN** the panda earned six stars, the battery runs flat at 22:00, and the device is charged and booted the next afternoon
- **THEN** yesterday is scored as a good-care day, and the reveal plays at the child's first touch

#### Scenario: Old record after the update
- **WHEN** the panda had tummy, fun and clean stars under the old rule, and the new firmware boots the next day
- **THEN** that day is credited as a good-care day once

### Requirement: Grove fits the device
Unlocks, the ball and the stars SHALL use no picture files other than the animal's existing kick-ball prop, and no memory allocated after boot. With every unlock shown and the grass swaying, the Grove's motion SHALL stay smooth.

#### Scenario: Full grove
- **WHEN** a grove with 8 flowers, a pond, a swing and a treehouse is shown at dusk with fireflies
- **THEN** motion stays smooth and a tap on an arrow tab is acted on at once

### Requirement: Grove text in Dutch and English
Every grove message SHALL come from the shared text table in Dutch and English: the reveal banner and the name of each unlock. Dutch texts: "Je tuin groeit!", "Bloemen", "Een vijver!", "Een schommel!", "Een boomhut!".

#### Scenario: Dutch reveal
- **WHEN** the language is Dutch and a good-care day brings the pond
- **THEN** the banner reads "Je tuin groeit!" and names the pond as "Een vijver!"
