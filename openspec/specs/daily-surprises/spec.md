# daily-surprises Specification

## Purpose

Defines the small surprise each animal has every day. Covers:
- choosing the day's scene (a visitor or weather) and idea, kept through restarts;
- meeting a visitor in the Grove, and rain, wind or a snow day with its puddle or snow pile;
- today's idea in the thought bubble, what makes it come true, and a present every 7 ideas;
- the morning dream of yesterday's highlight;
- how all of this works without a clock and after power loss.

## Requirements

### Requirement: A surprise day
Each hatched, named animal SHALL have its own surprise for each day. Its day SHALL be the grove day (03:00 to 03:00, as `grove-progression` defines it), including the grove's day count when there is no clock. The surprise SHALL be chosen the first time the day is seen, and SHALL then stay the same through restarts and power loss on that day. The surprise SHALL be one scene surprise, either a visitor or weather, together with that day's idea. When a forecast covers the moment of choosing (`real-weather`), the scene surprise SHALL always be a visitor. A scene surprise SHALL never be the same as the one the animal had on the last day it was seen, and the same visitor SHALL NOT come back within the animal's last three seen days, or its last two when a forecast covers the moment of choosing. An egg, or a pet that has not been named yet, SHALL have no surprise.

#### Scenario: Different every day
- **WHEN** the panda's Monday surprise was a ladybug visitor
- **THEN** its Tuesday surprise is not a ladybug, and it is something different from Monday's

#### Scenario: Same day after a restart
- **WHEN** there is no forecast and the device restarts at 14:00 on a rain day
- **THEN** it is still a rain day after the restart

#### Scenario: Each animal its own
- **WHEN** the panda and the duck are both hatched and named
- **THEN** each has its own surprise and idea that day, and they may differ

#### Scenario: Late evening counts as the same day
- **WHEN** today's idea was done at 21:00 and the device is used again at 01:30
- **THEN** it is still the same grove day: the idea stays done and no new surprise is chosen

#### Scenario: A visitor in the rain
- **WHEN** the forecast covers today and it rains this afternoon
- **THEN** today still has a visitor, and it is in the Grove while the rain falls

### Requirement: The visitor
On a visitor day, a small critter SHALL be in the Grove whenever the pet is home and awake, outside the night window, for the whole day, however often it is tapped. It SHALL be one of that animal's world's visitors, moving slowly near the ground or in the air, on screen and clear of the action bar. The first tap of the day SHALL count as meeting it. Meeting it SHALL change no need, star or level on its own. At night, and while the pet is away or at school, no visitor SHALL be shown.

#### Scenario: Meeting the ladybug
- **WHEN** it is a ladybug day and the child taps the ladybug for the first time that day
- **THEN** the ladybug counts as met, and it is still in the Grove after the tap

#### Scenario: Not met yet
- **WHEN** it is a snail day and the child only visits the Grove at 17:00
- **THEN** the snail is there at 17:00

#### Scenario: Met is met
- **WHEN** the child met the visitor in the morning and the device restarts at noon
- **THEN** the visitor is in the Grove again after the restart, and it still counts as met for tomorrow's dream

#### Scenario: Away for the day
- **WHEN** it is a bird day and the pet is at school
- **THEN** no bird is shown

### Requirement: Weather
While a forecast covers the current hour, the Grove's weather SHALL come from `real-weather`, and the random weather of this requirement SHALL NOT show, also not on a day whose surprise is weather. Otherwise, on a weather day, the Grove SHALL show one kind of weather for the whole day, outside the care night window, while the Grove is shown:
- rain: drops fall, and a puddle lies on the grass;
- wind: leaves blow sideways across the scene, and the grass bends further than usual;
- a snow day instead of rain, when the date is in the snow season (`visual-feedback`): snow falls, and a snow pile lies on the grass.

A tap on the puddle or the snow pile while the pet is awake, well, home and idle SHALL start a short visit. The pet SHALL go there, jump in with a splash (drops or snow), and come back. This SHALL count as a quick play, like visiting the unlocks. When the pet cannot visit, the tap SHALL only make the puddle ripple or the pile puff. Weather SHALL NOT change any need on its own.

#### Scenario: Puddle jump
- **WHEN** a puddle lies in the Grove, the panda is awake and idle, and the child taps the puddle
- **THEN** the panda goes to the puddle, jumps in with a splash, comes back, and its Fun rises as for a quick play

#### Scenario: Snow day in December
- **WHEN** there is no forecast, the day's weather would be rain and the date is 19 December
- **THEN** it is a snow day: snow falls, and a snow pile is on the grass instead of a puddle

#### Scenario: Windy
- **WHEN** there is no forecast, it is a wind day and the Grove is shown
- **THEN** leaves blow sideways and the grass sways further than on other days

#### Scenario: Indoors
- **WHEN** it is a rain day and the Kitchen is shown
- **THEN** no rain is drawn in the Kitchen

#### Scenario: The forecast wins
- **WHEN** the day's surprise is rain and a forecast that says "clear" arrives at 14:00 because a parent set the home town
- **THEN** the Grove is sunny from then on

### Requirement: The morning dream
On the first touch of a day, once the pet is awake, home and not busy, the pet SHALL tell its dream. Its thought bubble SHALL show one dream picture for about 5 seconds, marked as a dream, ahead of any need wish. The dream SHALL be the previous day's highlight: the idea it got to do if it did one, else the visitor it met, else one of its own daydream pictures. A pending growing-up party, milestone party, grove reveal and birthday greeting SHALL play first, and the dream SHALL follow them. The dream SHALL show in any mood, but not while the pet is asleep or busy. A dream SHALL be told at most once per day, and on the hatch day there is none.

#### Scenario: Dreaming of the swing
- **WHEN** yesterday's idea was to visit the swing and the child did it, and the child taps the screen at 07:10
- **THEN** the thought bubble shows the swing as a dream for about 5 s, then the usual bubbles return

#### Scenario: Hungry morning
- **WHEN** Hunger dropped to 25 at wake time and the child taps the screen in the morning
- **THEN** the dream shows first, and the food wish follows

#### Scenario: Reveal first
- **WHEN** a grove reveal is pending and the child taps the screen in the morning
- **THEN** the grove banner plays first, and the dream follows once it has finished

#### Scenario: Only once
- **WHEN** the dream was told at 07:10 and the device restarts at 08:00
- **THEN** no dream is told again that day

### Requirement: Today's idea
Each day, the pet SHALL have one idea of something it would like to do, chosen from the things it can do and never the same as its previous idea: visit the pond, the swing or the treehouse (only once that unlock exists), read a book, play Catch, play Memory, have a bath, or get a cuddle. When no need is below 40, the pet is content, and no dream is due, the thought bubble SHALL show the idea's picture instead of a daydream, until the idea is done. The idea's picture SHALL carry an idea mark and SHALL never look like a wish (no food, drink, ball, soap or medicine). Need wishes SHALL always come before the idea. A tap on the idea's bubble SHALL go to the room where it can happen: a visit to the Grove, a book to the Bedroom, Catch and Memory to the Games corner, a bath to the Bathroom; a cuddle idea stays in the room shown. The idea SHALL never count as a need, never make the pet sad, and simply end with the day if it does not happen.

#### Scenario: No pond yet
- **WHEN** the panda has no pond yet
- **THEN** its idea is never to visit the pond

#### Scenario: Idea after the needs
- **WHEN** the idea is a bath, Thirst is 35, and every other need is above 40
- **THEN** the bubble shows the drink wish, and once Thirst is at least 40 again it shows the bath idea

#### Scenario: Tap the idea
- **WHEN** the idea is Memory and the child taps its bubble in the Kitchen
- **THEN** the Games corner is shown and no game has started

#### Scenario: Not done
- **WHEN** the idea was Catch and nobody played Catch that day
- **THEN** nothing is lost, and the next day has a new idea

### Requirement: An idea comes true
When the child does the day's idea (a visit to that unlock, a counted book, a Catch or Memory game with at least one catch or pair, a finished bath, or a cuddle of at least 3 beats), the pet SHALL do a happy dance with a burst of hearts, and a banner SHALL say it is happy, using its name (for example "Mochi is zo blij!"). This SHALL happen at most once per day. After that, the bubble SHALL show daydreams again. The care itself SHALL work exactly as usual; the idea SHALL add no star, point or need.

#### Scenario: Swing visit was the idea
- **WHEN** today's idea is the swing and the child taps the swing so the panda visits it
- **THEN** the visit plays as usual, then the panda dances with hearts and the banner "Mochi is zo blij!" shows

#### Scenario: Second time
- **WHEN** the idea came true in the morning and the child visits the swing again in the afternoon
- **THEN** the visit plays as usual, with no dance or banner

### Requirement: A present every 7 ideas
Each animal SHALL count its ideas that came true. The count SHALL be kept with the pieces (`wardrobe`) and SHALL never go down. Every 7th one SHALL bring the next idea piece, in this order: a sun hat, a beanie, bunny ears, headphones, a feather and a cherry clip. Right after the happy banner, a second banner SHALL say there is a present, using the pet's name (for example "Een cadeautje voor Mochi!"), and the piece SHALL pop on (`wardrobe`). Once all six idea pieces are earned, ideas SHALL still come true with their happy reaction, but bring no more presents.

#### Scenario: The seventh idea
- **WHEN** six of Mochi's ideas have come true on earlier days and today's idea comes true
- **THEN** after "Mochi is zo blij!", the banner "Een cadeautje voor Mochi!" shows and the sun hat pops on

#### Scenario: Every idea piece earned
- **WHEN** 42 ideas have come true and the 43rd comes true
- **THEN** the happy dance and banner play, and there is no present banner

#### Scenario: Count survives power loss
- **WHEN** 13 ideas have come true and the battery runs flat
- **THEN** after power returns the count is still 13, and the next idea that comes true brings the beanie

### Requirement: Surprises without a clock
Without a valid clock, the day SHALL still follow the grove's day count, so surprises and ideas still change from one day to the next. Weather SHALL then never be a snow day, because the season is unknown.

#### Scenario: Never had network time
- **WHEN** the device has never had a valid clock and runs for three days
- **THEN** each of those grove days has its own surprise and idea

### Requirement: Surprises survive power loss
Whether today's visitor was met, today's idea came true, and today's dream was told SHALL be saved per animal, together with what is needed for the next morning's dream. This data SHALL be its own versioned save that no other feature reads or writes. Missing or unknown data SHALL start fresh with nothing done today, and SHALL never stop the device from starting.

#### Scenario: Battery runs flat after the idea
- **WHEN** the idea came true at 10:00 and the battery runs flat at 11:00, and the device is charged and on again at 15:00
- **THEN** there is no second dance that day, and the next morning's dream shows that idea

### Requirement: Surprise texts and pictures
Every text this capability shows SHALL come from the shared Dutch/English text table, with the pet's name never translated. Every picture (visitors, rain drops, the idea pictures and the idea mark) SHALL be built into the firmware. The visitor, the puddle and the snow pile SHALL be drawn in the Grove's critter layer, behind the pet; only during its moment with the pet SHALL the visitor be drawn in front of the pet. They SHALL be created once and only shown, hidden and moved after that, and SHALL animate only while the Grove is shown, within the scene's frame and memory budget.

#### Scenario: English idea banner
- **WHEN** the language is English and "Bao"'s idea comes true
- **THEN** the banner reads "Bao is so happy!"

#### Scenario: English present banner
- **WHEN** the language is English and "Bao"'s 14th idea comes true
- **THEN** the present banner reads "A present for Bao!"

#### Scenario: The butterfly by the ear
- **WHEN** the butterfly settles by the panda's ear during their moment
- **THEN** it is drawn in front of the panda's head, and after the moment it is drawn behind the panda again

### Requirement: Playing with the visitor
A tap on the visitor while the pet is awake, well, home and idle (the rule for visiting the pond, swing and treehouse) SHALL start a moment together of a few seconds. The pet SHALL hop over, the visitor SHALL come to meet it, they SHALL play one moment that fits the visitor while the pet shows hearts, and then the pet SHALL hop back while the visitor goes back to wandering. The moment SHALL count as a quick play, like an unlock visit.

#### Scenario: Playing with the ladybug
- **WHEN** it is a ladybug day, the panda is awake, well and idle in the Grove, and the child taps the ladybug
- **THEN** the panda hops over, the ladybug climbs onto its side, the panda giggles with hearts, the panda hops back, its Fun rises as for a quick play, and the ladybug goes on wandering

#### Scenario: Each visitor its own moment
- **WHEN** the child plays with each kind of visitor
- **THEN** the butterfly flutters around the pet's head and settles by its ear, the snail wins a slow race, the bird and the pet hop together, the hedgehog rolls up and pops out again, and the frog leaps over the pet and back

#### Scenario: Again and again
- **WHEN** the child has played with the frog three times this afternoon and taps it again
- **THEN** the panda and the frog play leapfrog again, and the frog is still in the Grove afterwards

### Requirement: A visitor the pet can't play with
When the pet cannot come (asleep, sick, eating, busy or already on a visit), a tap on the visitor SHALL only make it do its own move (a flutter, a hop, a peek), and the pet SHALL turn toward it with a few hearts. The visitor SHALL stay, and no meter SHALL change.

#### Scenario: The pet can't come
- **WHEN** it is a snail day, the panda is sick, and the child taps the snail
- **THEN** the snail peeks out, the panda turns toward it with a few hearts, no meter changes, and the snail stays

### Requirement: The visitor's goodbye
When the night window (from bedtime to wake time) starts while the visitor is shown in the Grove, the visitor SHALL do its own move as a goodbye and leave by the nearest edge. It SHALL NOT be shown again until the next visitor day's morning.

#### Scenario: Goodbye at bedtime
- **WHEN** the hedgehog is shown in the Grove and the night window starts
- **THEN** the hedgehog does its move and leaves by the nearest edge, and it is not shown again that night
