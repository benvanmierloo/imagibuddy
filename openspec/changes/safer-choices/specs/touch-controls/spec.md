# Spec Delta

## ADDED Requirements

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

## REMOVED Requirements

### Requirement: BOOK tap and hold
**Reason**: The Grove's animals button opens the species picker whenever the hold did, and a book held too long opened the picker by accident.
**Migration**: Open the picker with the animals button in the Grove. The tap that starts reading is kept in "BOOK starts reading".
