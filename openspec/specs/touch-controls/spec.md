# touch-controls Specification

## Purpose

Defines the pet's on-screen controls and their touch behavior: the care meters, the five action buttons, the species picker, tap handling while dead, screen wake, and touch mapping.

## Requirements

### Requirement: Care bar meters
The top bar SHALL show four meters: tummy (Hunger), drink (Thirst), Fun and clean (Hygiene), each the need's icon and a rounded bar on a faint track. The fill length SHALL be proportional to the 0–100 value; above 0 it shows at least a small stub, at 0 only the track. The fill SHALL be green from 60, yellow from 30 to 59 and red below 30. Below the low threshold the icon SHALL also wiggle gently. The meters SHALL update whenever a value changes.

#### Scenario: Meter goes low
- **WHEN** the Hunger value drops below the low threshold
- **THEN** the tummy bar turns red, its length matches the value, and the tummy icon starts to wiggle gently

#### Scenario: Meter refills
- **WHEN** FEED is pressed and Hunger rises to 100
- **THEN** the tummy bar is full and green, and its icon stops wiggling

#### Scenario: Colours at the boundaries
- **WHEN** the four needs are 29, 30, 59 and 60
- **THEN** their bars are red, yellow, yellow and green

#### Scenario: Empty and almost empty
- **WHEN** Hygiene is 0 and Fun is 1
- **THEN** the clean meter shows only the empty track, and the Fun meter shows a small red stub

#### Scenario: Progress is visible
- **WHEN** Hunger falls from 100 to 90
- **THEN** the tummy bar is visibly shorter than it was

### Requirement: Action buttons
The bottom of the screen SHALL show round picture buttons for the current room's actions, in the order `world-rooms` gives. Changing room SHALL swap the buttons without creating new ones. A press SHALL trigger the action and its animation on the press edge, not on release. While the pet is away or at school, only call-home and the animals button SHALL work.

#### Scenario: Feed press
- **WHEN** the Kitchen is shown and the user presses FEED while the pet is home, Hunger is below 80 and FEED is not resting
- **THEN** the pet is fed and the eat animation starts on that press

#### Scenario: Play press rotates play kinds
- **WHEN** the Games corner is shown and the user presses quick play again and again
- **THEN** each press runs the next supported play animation in rotation for the active animal, never the kick

#### Scenario: Play press opens the play menu
- **WHEN** the Games corner is shown and the user presses catch
- **THEN** the catch game starts on that press; there is no menu panel, because the corner's bar offers catch, memory and quick play directly

#### Scenario: Clean press starts a bath
- **WHEN** the Bathroom is shown and the user presses the bath button
- **THEN** a sponge appears and the bath starts on that press, and Hygiene changes only when the bath completes

#### Scenario: Buttons show pictures
- **WHEN** any room is shown
- **THEN** its buttons are round, spaced evenly across the bottom, and show the pictures:

  | Button | Picture |
  |---|---|
  | FEED | food bowl |
  | DRINK | water drop |
  | snack | treat |
  | CLEAN | soap bubbles |
  | medicine | medicine |
  | bedtime | moon |
  | BOOK | open book |
  | quick play | ball |
  | call-home | house |

#### Scenario: Context button picture follows the state
- **WHEN** the pet is at grandma's, then home and sick, then home at bedtime before tuck-in, then home otherwise
- **THEN** there is no context button; its four actions are in their rooms: call-home in the Grove, medicine offered in the Bathroom, bedtime offered in the Bedroom, and the snack in the Kitchen

#### Scenario: Care buttons rest while away
- **WHEN** the pet is at school
- **THEN** the Grove's bar shows only call-home and animals, and pressing call-home calls the pet home

#### Scenario: Room change swaps the bar
- **WHEN** the user moves from the Kitchen to the Bathroom
- **THEN** the meal, drink and snack buttons are replaced by the bath and medicine buttons, with no button of the Kitchen left

### Requirement: Care buttons rest after use
After a meal, FEED SHALL rest for 5 minutes. After a drink, DRINK SHALL rest for 3 minutes. The snack button SHALL never rest. A refused meal or drink SHALL NOT start a rest. A resting button SHALL be greyed out (grey circle, grey icon) so it reads as not available, with a ring around it in the button's colour that fills as the rest passes; when the ring is full the button looks normal again. A press on a resting button SHALL do nothing except a small wiggle of that button. Rests SHALL use real time and SHALL NOT be saved.

#### Scenario: Feed, then mash
- **WHEN** the child gives a meal and presses FEED again 10 seconds later
- **THEN** the second press does nothing except a small wiggle of FEED, which is greyed out with a nearly empty coloured ring

#### Scenario: Ready again
- **WHEN** 5 minutes have passed since the last meal
- **THEN** FEED looks normal and a press gives a meal (or a refusal, if the pet is still full)

#### Scenario: The snack never rests
- **WHEN** the child gives a meal at Hunger 50 and then presses the snack button
- **THEN** FEED is resting, the snack button looks normal, and the pet says it is full (Hunger is 100)

#### Scenario: Snacks until full
- **WHEN** Hunger is 70 and the child presses the snack button three times
- **THEN** each snack is taken (Hunger 80, 90, 100), with no rest between them

#### Scenario: Drink rests on its own
- **WHEN** the child gives a drink and then presses FEED
- **THEN** DRINK is resting for 3 minutes and FEED still works

#### Scenario: A refusal leaves the button ready
- **WHEN** Hunger is 90 and the child presses FEED
- **THEN** the pet says it is full and FEED does not start resting

#### Scenario: Restart clears rests
- **WHEN** the device restarts while DRINK is resting
- **THEN** DRINK is ready after the restart

### Requirement: Species picker
The picker SHALL take over the screen and show one tile per shipped animal, each with its icon and display name, plus a back control. Tapping a tile SHALL show a brief swapping indication and then swap to that animal. Tapping back SHALL return to the unchanged scene. Taps SHALL NOT reach the care buttons while the picker is open.

#### Scenario: Pick an animal
- **WHEN** the picker is open and the user taps the duck tile
- **THEN** a swapping indication appears and the duck becomes the active animal with its own saved stats

#### Scenario: Back out
- **WHEN** the picker is open and the user taps back
- **THEN** the picker closes and the same animal and scene are shown

#### Scenario: Picker layout adapts to species count
- **WHEN** the number of shipped animals changes
- **THEN** every animal still has a tile and the back control stays visible and tappable, with no tile overlapping another or going off-screen

### Requirement: Screen wake
The backlight SHALL dim after the idle timeout with no touch. Any tap on a dimmed screen SHALL restore full brightness, and the same tap SHALL still be handled as normal input. A tap on a dark (sleeping) screen SHALL only wake it: the screen lights at full brightness and the tap SHALL NOT be handled as input.

#### Scenario: Tap while dimmed
- **WHEN** the screen is dimmed and the user presses FEED
- **THEN** the backlight returns to full and the pet is fed

#### Scenario: Tap while dark
- **WHEN** the screen is dark and the user presses where FEED is
- **THEN** the screen lights at full brightness and the pet is not fed

### Requirement: Accurate touch mapping
The firmware SHALL use a single upright display orientation, and touch coordinates SHALL map to the control under the finger anywhere on the screen.

#### Scenario: Corner taps
- **WHEN** the user taps the leftmost button at bottom-left, the rightmost button at bottom-right, the top bar's name at top-left and the clean meter at top-right
- **THEN** each button tap is handled by the button drawn under the finger, the name tap triggers no action, and the clean meter tap moves to the Bathroom

### Requirement: Each animal has its own rests
The FEED and DRINK rests SHALL belong to the animal that was fed or given a drink. A rest started for one animal SHALL NOT rest the button for another. Swapping animals SHALL show the new animal's own rests, and a rest SHALL keep running while its animal is off screen.

#### Scenario: Feeding round
- **WHEN** the child feeds the panda, swaps to the duck within a minute, and presses FEED while the duck's Hunger is 30
- **THEN** the duck eats, and FEED rests for the duck

#### Scenario: Back to the panda
- **WHEN** the panda was fed 2 minutes ago, and the child swaps from the duck back to the panda
- **THEN** the panda's FEED is resting, with its ring about two-fifths full

### Requirement: The home screen and games act on touch
On the home screen, the action buttons, room tabs, meters, thought bubble, the pet and the things in the Grove SHALL react as soon as the finger touches them. So SHALL a tap on the egg, the bath, the bedtime blanket and lamp, and the play inside a game. Controls that need a hold SHALL keep their hold time.

#### Scenario: Care stays instant
- **WHEN** the Kitchen is shown and the child touches FEED and keeps the finger down
- **THEN** the pet starts eating while the finger is still down

#### Scenario: Egg taps stay instant
- **WHEN** the egg is shown and the child touches it
- **THEN** the egg wobbles on that touch

### Requirement: Screens on top act on release
On every screen that opens on top of the home screen (the species picker, a question, the naming keyboard and the wardrobe), a button SHALL act when the finger lifts from it, not when it touches it. The egg screen's back arrow and a game's close button SHALL do the same. The button SHALL look pressed while the finger is on it.

#### Scenario: Picker tile
- **WHEN** the picker is open and the child touches the duck's tile and keeps the finger down
- **THEN** the tile looks pressed and nothing else happens until the finger lifts, and then the duck is chosen

#### Scenario: Keyboard letter
- **WHEN** the naming keyboard is open and the child taps M
- **THEN** one M is typed when the finger lifts, however long it was held

#### Scenario: Holds keep working
- **WHEN** the child holds delete on the naming keyboard, or a grown-up holds the picker's grown-ups button for 3 s
- **THEN** letters keep being removed while the finger is down, and the settings question opens after 3 s, as before

### Requirement: Sliding off cancels
Where a button acts on release, moving the finger off it before lifting SHALL do nothing, and the button SHALL stop looking pressed. A finger that touched down somewhere else and lifts on a button SHALL NOT press it. One wild position that the touch panel reports as the finger lifts SHALL NOT cancel a press or move it to another button.

#### Scenario: Changing one's mind
- **WHEN** the child touches "Ja!" on a question, slides the finger off the button and lifts it
- **THEN** nothing happens and the question stays open

#### Scenario: Sliding between letters
- **WHEN** the child touches L on the naming keyboard, slides to another key and lifts the finger there
- **THEN** no letter is typed

#### Scenario: Touch glitch on release
- **WHEN** the child taps OK without moving and the panel reports a single 150 px jump as the finger lifts
- **THEN** OK is pressed

### Requirement: A touch never carries over to the next screen
When a touch opens or closes a screen on top of the pet's home screen, that same touch SHALL NOT press anything on the screen that appears, also when the panel loses contact for a moment while the finger rests. The next touch SHALL count once the finger has really lifted.

#### Scenario: Back out over a care button
- **WHEN** the child taps "terug" in the picker and a care button lies under that spot on the home screen
- **THEN** the picker closes and no care action happens

#### Scenario: Finger flicker
- **WHEN** a tap closes the picker, and the panel loses and regains contact while the finger is still resting
- **THEN** nothing on the home screen is pressed

### Requirement: Questions put no left and yes right
Every question on the device with two answers SHALL put the answer that changes nothing (no, cancel, back) on the left and the answer that goes ahead (yes, open, go on) on the right. The right one SHALL be green. For the first 0.6 s after a question in the pet appears, its yes button SHALL do nothing.

#### Scenario: Egg question
- **WHEN** the question before an egg is shown in Dutch
- **THEN** "terug" is on the left and a green "Ja!" is on the right

#### Scenario: Grown-ups' settings question
- **WHEN** the grown-ups' settings question is shown in Dutch
- **THEN** "Annuleren" is on the left and a green "Openen" is on the right

#### Scenario: Set up later question
- **WHEN** "Later" is tapped in first-time setup
- **THEN** the question shows "Annuleren" on the left and a green "Ja" on the right

#### Scenario: Quick double tap
- **WHEN** the child double-taps so fast that the second tap lands on "Ja!" within 0.6 s of the question appearing
- **THEN** that tap does nothing and the question stays open

### Requirement: Picking an egg asks first
Tapping an animal in the picker that has not hatched yet SHALL first show its egg with a question. Yes SHALL open that animal's egg screen. Back SHALL return to the picker with nothing changed.

#### Scenario: Yes
- **WHEN** the child taps an egg's tile and then "Ja!"
- **THEN** that animal's egg screen opens

#### Scenario: Back
- **WHEN** the child taps an egg's tile and then "terug"
- **THEN** the picker's tiles are shown again and the same animal is still active

### Requirement: BOOK starts reading
A BOOK tap SHALL start reading immediately. Holding BOOK SHALL do nothing more than a tap.

#### Scenario: Holding BOOK
- **WHEN** the child touches BOOK and keeps the finger on it for 5 seconds
- **THEN** the pet starts reading on the touch, and no other screen opens
