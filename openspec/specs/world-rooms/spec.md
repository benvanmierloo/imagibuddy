# world-rooms Specification

## Purpose

Defines the pet's home as five rooms side by side: bedroom, bathroom, grove, kitchen and games corner. Covers how the child moves between them, the shortcuts that lead to the room that helps, when moving rests and where the view goes on its own, what each room looks like, and which care actions and games each room offers.

## Requirements

### Requirement: Five rooms in a row
The world SHALL have five rooms side by side in this order: Bedroom, Bathroom, Grove, Kitchen, Games corner. The Grove SHALL be the home room, shown at boot. The ends SHALL NOT wrap around.

#### Scenario: Boot opens at home
- **WHEN** the device boots
- **THEN** the Grove is shown, with the Bathroom to its left and the Kitchen to its right

#### Scenario: No wrap
- **WHEN** the Games corner is shown
- **THEN** there is no tab or other way to go further right

### Requirement: Tap to change room
Each room except the end ones SHALL show an arrow tab at both the left and right screen edges; the end rooms show only the inward one. Each tab SHALL be at least 32 × 56 px and show the neighbouring room's picture. A tap on a tab SHALL move one room that way. Dots SHALL show which room is current.

#### Scenario: Tap to the kitchen
- **WHEN** the Grove is shown and the child taps the right arrow tab
- **THEN** the Kitchen slides in and the fourth dot is highlighted

#### Scenario: Two rooms away
- **WHEN** the Grove is shown and the child taps the left tab twice
- **THEN** the Bedroom is shown

### Requirement: Drags on the pet are cuddles
A drag that starts on the pet SHALL be handled as a cuddle and SHALL NOT change the room, whatever its direction or length. A drag that starts on the sponge, the blanket, a grove unlock or any control SHALL NOT change the room.

#### Scenario: Long rub
- **WHEN** the child rubs the pet with long sideways strokes that leave the pet's area
- **THEN** hearts appear for the cuddle and the room stays the same

### Requirement: Optional swipe
If the swipe is enabled, a horizontal drag of at least 60 px that starts outside the pet, the grove unlocks and every control SHALL move one room in the drag's direction. A shorter or mostly vertical drag SHALL leave the room unchanged. With the swipe disabled, the tabs and shortcuts SHALL be the only way to change room.

#### Scenario: Swipe left
- **WHEN** the swipe is enabled, the Grove is shown and the child drags from the right side of the sky 100 px to the left
- **THEN** the Kitchen becomes the current room

#### Scenario: Small wobble
- **WHEN** the child's finger slides 20 px sideways during a tap on the sky
- **THEN** the room does not change

### Requirement: The pet comes along
The pet and its foreground effects SHALL stay in place on screen while rooms change. The room behind them SHALL slide or switch. The pet SHALL appear in every room. Its poop SHALL be shown in every room, at the same spots, in that room's own layer.

#### Scenario: Slide past the pet
- **WHEN** the child moves from the Grove to the Kitchen
- **THEN** the pet stays where it stands while the grove leaves and the kitchen arrives behind it

### Requirement: Room change is smooth or instant
A room change SHALL either slide in under 400 ms with no visible tearing or half-drawn frame, or switch instantly. It SHALL NOT leave remnants of the previous room. A tap during or right after a room change SHALL be handled normally.

#### Scenario: Quick taps
- **WHEN** the child taps the right arrow twice quickly from the Grove
- **THEN** the Games corner is shown with nothing of the Grove or Kitchen left on screen

### Requirement: Navigation rests when busy
Room changes SHALL be disabled, and the arrow tabs hidden, while any of these is open:
- a bath;
- the bedtime blanket and lamp;
- a game.

They SHALL also be disabled while the active animal is an egg, at school or at grandma's, and the view SHALL then stay on the Grove. A pet asleep after a tuck-in SHALL NOT disable room changes.

#### Scenario: Bath in progress
- **WHEN** a bath is running and the child taps where the right tab was
- **THEN** the room does not change and the bath goes on

#### Scenario: Night snack
- **WHEN** the pet is tucked in and asleep in the Bedroom at 22:00 with Hunger 60, and the child taps through to the Kitchen and gives a meal
- **THEN** the pet eats, stays awake for 5 minutes and then sleeps again, as the care rules say

#### Scenario: Away
- **WHEN** the pet goes to grandma's while the Kitchen is shown
- **THEN** the view moves to the Grove, the tabs are hidden, and the Grove offers call-home and the animals button

### Requirement: The view goes where it is needed
The view SHALL move on its own, without a slide, only in these cases:
- when the active animal becomes an egg, or the pet leaves for school or grandma's: to the Grove;
- when the screen lights up from dark, by a tap, BOOT or the schedule: to the Grove for an egg or a pet away or at school, otherwise to the Bedroom in the night window and the Grove outside it;
- when a game ends: back to the room it was started from.

It SHALL NOT move on its own otherwise.

#### Scenario: Bedtime cue
- **WHEN** the device is dark with the Kitchen last shown, and the screen lights by itself at bedtime
- **THEN** the Bedroom is shown with the bedtime button ready

#### Scenario: Morning
- **WHEN** the pet was tucked in in the Bedroom and the screen lights at the wake time
- **THEN** the Grove is shown

#### Scenario: Away at night
- **WHEN** the pet is at grandma's and the child taps the dark screen at 21:00
- **THEN** the Grove is shown with call-home and the animals button, not the Bedroom

#### Scenario: Staying put
- **WHEN** the child tucks the pet in and keeps using the screen
- **THEN** the Bedroom stays shown until the child moves

### Requirement: Room action bars
The bottom bar SHALL show only the current room's actions:

| Room | Actions, left to right |
|---|---|
| Kitchen | meal, drink, snack |
| Bathroom | bath, medicine |
| Bedroom | bedtime, BOOK, wardrobe |
| Games corner | catch, memory, quick play |
| Grove | today's star bar (six stars), animals |
| Grove, pet away or at school | call-home, animals |

Each button's touch area SHALL be at least 56 × 44 px.

#### Scenario: Kitchen bar
- **WHEN** the Kitchen is shown
- **THEN** the bar shows meal, drink and snack buttons, with meal leftmost

#### Scenario: Grove bar
- **WHEN** the Grove is shown and the pet is home
- **THEN** no care button is shown; the bar shows the six-star bar and the animals button

#### Scenario: Bedroom bar
- **WHEN** the Bedroom is shown
- **THEN** the bar shows the bedtime, BOOK and wardrobe buttons, with bedtime leftmost

### Requirement: Not-now buttons look different from resting ones
A room button whose action does not apply in the current state SHALL be shown pale, without the rest ring, and SHALL do nothing when pressed except a small wiggle, while the pet shows in a speech bubble why. This applies to bedtime outside the night window and to medicine while the pet is well. The grey look with a filling ring SHALL stay reserved for a button resting after use.

#### Scenario: Bedtime by day
- **WHEN** it is 15:00, the Bedroom is shown and the child presses bedtime
- **THEN** the bedtime button is pale with no ring, it wiggles, the pet shows a sun picture, and nothing else happens

#### Scenario: Two kinds of waiting
- **WHEN** the pet is well and the child gives a drink and then goes to the Bathroom
- **THEN** medicine is pale with no ring, while back in the Kitchen the drink button is grey with its ring filling

### Requirement: Every care action has a room
Every care action SHALL be reachable in the room the table names:
- the meal, drink and snack in the Kitchen;
- the bath and medicine in the Bathroom;
- bedtime and reading in the Bedroom;
- the games and quick play in the Games corner.

While the pet is at school or at grandma's, the call-home control SHALL be offered in the Grove.

#### Scenario: Medicine
- **WHEN** the pet is sick and the child goes to the Bathroom
- **THEN** the medicine button is offered and pressing it gives medicine

### Requirement: Species picker stays reachable
The species picker SHALL open from the Grove's animals button with one tap, also while the pet is away or at school. Holding a button SHALL NOT open it. It SHALL NOT open while a bath, the bedtime blanket and lamp, or a game is open, or while the animal is an egg.

#### Scenario: Pick from home
- **WHEN** the Grove is shown and the child taps the animals button
- **THEN** the species picker opens

#### Scenario: Pick at night
- **WHEN** the pet is tucked in and asleep, and the child goes from the Bedroom to the Grove and taps the animals button
- **THEN** the species picker opens

#### Scenario: Pick while away
- **WHEN** the pet is at school and the child taps the animals button
- **THEN** the species picker opens

### Requirement: Shortcuts lead to the room that helps
The pet's wish bubble, the heart meters and the grove stars SHALL be shortcuts: a tap SHALL move to the room that helps and SHALL perform no care action. While navigation rests, a shortcut SHALL do nothing.

#### Scenario: Shortcut during a bath
- **WHEN** a bath is running and the child taps the fun meter
- **THEN** nothing happens and the bath goes on

### Requirement: Wishes lead to their room
A tap on a wish bubble SHALL move to the room that grants it: food and drink to the Kitchen, the ball to the Games corner, and soap and medicine to the Bathroom.

#### Scenario: Wish for a drink
- **WHEN** the Bedroom is shown, the pet's wish bubble shows a drink glass, and the child taps the bubble
- **THEN** the Kitchen is shown and nothing has been drunk

### Requirement: Meters lead to their room
A tap on a heart meter SHALL move to the room that fixes its need: tummy and drink to the Kitchen, fun to the Games corner, and clean to the Bathroom. Each meter's touch area SHALL be at least its slot's width and 34 px tall. A tap on the pet's name, age or badge SHALL do nothing.

#### Scenario: Hungry pet by the meter
- **WHEN** the Grove is shown and the child taps the tummy meter
- **THEN** the view moves to the Kitchen and nothing is eaten

### Requirement: Stars lead to their room
A tap anywhere on the Grove's star bar SHALL move to the room for what the pet needs most now:
- the Bedroom during the night window while the pet is not tucked in;
- otherwise, the room that fixes the lowest meter below 60: tummy and drink to the Kitchen, fun to the Games corner, clean to the Bathroom.

When no meter is below 60 and it is not bedtime, the tap SHALL do nothing. The whole bar SHALL be one touch area.

#### Scenario: Where does the moon star come from
- **WHEN** it is 20:15, the panda is not tucked in, the Grove is shown, and the child taps the star bar
- **THEN** the Bedroom is shown

#### Scenario: Thirsty pet
- **WHEN** it is 16:00, the panda's Thirst is 20 and its other meters are green, and the child taps the star bar
- **THEN** the Kitchen is shown and nothing has been drunk

#### Scenario: Nothing needed
- **WHEN** every meter is green outside the night window and the child taps the star bar
- **THEN** the view stays in the Grove

### Requirement: Indoor room look
Each indoor room SHALL show:
- a wall and a floor in the candy palette;
- a window showing the current sky colour, and the sun or moon by phase, or only the grey sky when it is overcast;
- a few furniture shapes that fit the room.

Furniture SHALL stay clear of the pet's area and the arrow tabs, except low pieces drawn behind the pet. Indoor rooms SHALL use no picture files.

#### Scenario: Night in the kitchen
- **WHEN** it is night, not overcast, and the Kitchen is shown
- **THEN** the window shows the night sky colour with the moon, and the room uses the theme's night chrome

#### Scenario: Grey day in the kitchen
- **WHEN** it is an overcast day and the Kitchen is shown
- **THEN** the window shows the grey sky without the sun, and no rain or snow is drawn

### Requirement: Grove is the animal's own world
The Grove room SHALL be the active animal's biome scene exactly as the scene-rendering requirements define it, including its day/night palette, scenery, motion and the season's decor. Swapping species SHALL change the Grove to the new animal's biome and leave the indoor rooms the same.

#### Scenario: Swap shows a new grove
- **WHEN** the child swaps from the panda to the flamingo and goes to the Grove
- **THEN** the lagoon biome is shown, and the Kitchen looks as it did before the swap

### Requirement: Scenery moves only when seen
Moving scenery (clouds, birds, critters, grass sway, fireflies) and the season's drifting particles SHALL be animated only while the Grove is at least partly on screen. Season decorations SHALL show only in the Grove.

#### Scenario: Indoors
- **WHEN** the Bedroom is shown for a minute
- **THEN** no scenery redraws happen, and the grove's scenery is moving again when the child returns to it

#### Scenario: No snow in the kitchen
- **WHEN** it is winter, snow drifts across the Grove, and the child moves to the Kitchen
- **THEN** no snowflakes or snow drifts are shown in the Kitchen

### Requirement: Care happens in its room
The sponge bath SHALL run in the Bathroom. Bedtime's blanket and lamp SHALL appear in the Bedroom, with the pet in its bed. Meals, drinks and snacks SHALL be given in the Kitchen. Games SHALL start from the Games corner, and SHALL return to it when they end.

#### Scenario: Game returns to the corner
- **WHEN** the child finishes a catch round started in the Games corner
- **THEN** the Games corner is shown again with the pet in it

### Requirement: Rooms fit the device
Rooms SHALL be built once at boot and SHALL NOT allocate memory when changing room. With the device in any room, motion SHALL stay smooth and taps SHALL be acted on at once.

#### Scenario: Many room changes
- **WHEN** the child moves through all five rooms back and forth 50 times
- **THEN** the device never reboots or freezes, and free heap is unchanged afterwards

### Requirement: Room names in Dutch and English
On arriving in a room by the child's choice, its name SHALL show briefly in the top bar's badge, from the shared text table in the current language. The Dutch names SHALL be Slaapkamer, Badkamer, Tuin, Keuken and Spelhoek. The English names SHALL be Bedroom, Bathroom, Grove, Kitchen and Games corner.

#### Scenario: Into the kitchen in Dutch
- **WHEN** the language is Dutch and the child taps through to the Kitchen
- **THEN** "Keuken" shows for a moment and then fades
