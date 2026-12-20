# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
