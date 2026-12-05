# grove-progression Specification

## Purpose

Defines how each animal's grove grows with good care, and what the child can do there. Covers:
- the daily care stars and their pictures;
- what makes a good-care day;
- the levels and the flowers, pond, swing and treehouse they unlock, and how unlocks are drawn in any biome;
- the ball, visits and show-off tricks;
- the morning reveal, and how progress is kept.

Progress only ever grows.

## Requirements

### Requirement: Daily care stars
Each day, the active animal SHALL collect up to four care stars:
- tummy, for a meal;
- fun, for a counted game, a quick play, a kick of the grove's ball, a grove visit or a cuddle session;
- clean, for a completed bath;
- bedtime, for a tuck-in.

Each star SHALL be earned at most once per day. A star SHALL never be taken away.

#### Scenario: Morning meal
- **WHEN** the panda has no stars today and the child gives it a meal
- **THEN** the panda has the tummy star for today

#### Scenario: Second meal
- **WHEN** the panda already has the tummy star and gets another meal
- **THEN** it still has exactly one tummy star

### Requirement: Stars show their pictures
The Grove's bar SHALL show today's four care stars, each with the picture of the care that earns it: a bowl for tummy, a ball for fun, soap for clean and a moon for bedtime. An earned star SHALL be gold with its picture in full colour. A star not yet earned SHALL be pale with an outline and a faded picture. The third star SHALL carry a small flower mark, showing that three stars grow a flower. No text SHALL be needed to read them.

#### Scenario: Checking progress
- **WHEN** the child has given a meal and a bath today and opens the Grove
- **THEN** the bowl and soap stars are gold, the ball and moon stars are pale, and the third star shows its flower mark

### Requirement: A star pops where the care happens
When a star is earned for the first time that day, a star SHALL pop from the pet in the room where the care happened. If the Grove is shown, the star's place in the bar SHALL also sparkle.

#### Scenario: Bath star in the bathroom
- **WHEN** the child finishes the first bath of the day in the Bathroom
- **THEN** a star pops from the pet there, and the soap star is gold the next time the Grove is shown

#### Scenario: No second pop
- **WHEN** the child gives a second meal on a day the tummy star is already earned
- **THEN** no star pops

### Requirement: Good-care day
A day SHALL be a good-care day when the animal earned at least three of the four stars on it. A day with fewer stars SHALL simply not count. It SHALL NOT be shown as a failure and SHALL NOT reduce anything.

#### Scenario: Three stars
- **WHEN** the panda earned tummy, fun and bedtime stars yesterday
- **THEN** yesterday counts as a good-care day for the panda

#### Scenario: A quiet day
- **WHEN** the panda earned only one star yesterday
- **THEN** its good-care days and level are unchanged and nothing sad is shown

### Requirement: What a day is
A grove day SHALL run from one wake time to the next, using the care rules' wake time, so an evening and the night after it belong to the same day. When network time is unknown, a grove day SHALL be 24 hours of powered-on time, counted across reboots and through the device's sleep.

#### Scenario: Late tuck-in
- **WHEN** the child tucks the pet in at 00:20
- **THEN** the bedtime star counts for the same grove day as that evening's meal

#### Scenario: No clock
- **WHEN** the device has no network time and has been running for 24 hours since the last day began
- **THEN** a new day begins and yesterday is scored

### Requirement: Each day credited once
A day SHALL be scored when the next grove day begins for that animal: at wake time, at boot, at activation, or just before a star is earned in a later day. A day's stars SHALL be scored before they are cleared. Each day SHALL add at most one good-care day. Days when the device was off or the animal was inactive SHALL add nothing and take nothing.

#### Scenario: Reboots on the same day
- **WHEN** the device reboots three times on the day after a good-care day
- **THEN** the good-care days rose by exactly one

#### Scenario: Care just before the reset
- **WHEN** the panda has three stars today and the child swaps to it and gives a meal at 06:50, before the 07:00 wake time
- **THEN** the meal counts for the same day, and at 07:00 that day is credited once

#### Scenario: Off for a weekend
- **WHEN** the device was off from Friday night to Monday morning
- **THEN** Friday is scored at Monday's boot if it was good, and Saturday and Sunday add nothing

### Requirement: Each animal grows its own grove
Stars, good-care days and grove level SHALL belong to the animal that received the care. A species swap SHALL keep each animal's progress unchanged. An animal's stars from before a swap SHALL still count for its own day.

#### Scenario: Swap mid-day
- **WHEN** the panda earned two stars, the child swaps to the duck, and swaps back the same day to give the panda a bath
- **THEN** the panda has three stars today and the duck has none from the panda's care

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
- **WHEN** the cheetah is home, awake and idle, and the child taps the ball in the grass
- **THEN** the cheetah kicks the ball, its Fun rises as for a play, and it earns the fun star if it didn't have it today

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
Each animal's stars, the day they belong to, good-care days, last credited day and pending reveal SHALL be saved when they change and before the device sleeps, and restored at boot. A device with no saved grove record SHALL start every animal at no stars and no good-care days.

#### Scenario: Battery runs flat overnight
- **WHEN** the panda earned three stars, the battery runs flat at 22:00, and the device is charged and booted the next afternoon
- **THEN** yesterday is scored as a good-care day, and the reveal plays at the child's first touch

### Requirement: Grove fits the device
Unlocks, the ball and the stars SHALL use no picture files other than the animal's existing kick-ball prop and the existing need pictures, and no memory allocated after boot. With every unlock shown and the grass swaying, the Grove's motion SHALL stay smooth.

#### Scenario: Full grove
- **WHEN** a grove with 8 flowers, a pond, a swing and a treehouse is shown at dusk with fireflies
- **THEN** motion stays smooth and a tap on an arrow tab is acted on at once

### Requirement: Grove text in Dutch and English
Every grove message SHALL come from the shared text table in Dutch and English: the reveal banner and the name of each unlock. Dutch texts: "Je tuin groeit!", "Bloemen", "Een vijver!", "Een schommel!", "Een boomhut!".

#### Scenario: Dutch reveal
- **WHEN** the language is Dutch and a good-care day brings the pond
- **THEN** the banner reads "Je tuin groeit!" and names the pond as "Een vijver!"
