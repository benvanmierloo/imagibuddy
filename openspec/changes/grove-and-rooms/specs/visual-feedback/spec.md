# Spec Delta

## MODIFIED Requirements

### Requirement: Bubble stays on-screen
The bubble SHALL sit beside the head, not on the face, and SHALL always be fully visible. It SHALL stay below the top bar and above the button row, SHALL NOT go past the screen's left or right edge, and SHALL NOT overlap the arrow tabs. When there is no room on its preferred side, the bubble SHALL flip to the other side, with the tail still pointing at the head.

#### Scenario: Head near the right edge
- **WHEN** the pet's head is near the right edge and it says something with text
- **THEN** the bubble opens to the left of the head, fully on-screen, with its tail pointing at the head

#### Scenario: Head near the top
- **WHEN** the head anchor is close to the top bar
- **THEN** the bubble sits just below the top bar, beside the head, and covers neither a heart meter nor the pet's face

#### Scenario: Clear of the tabs
- **WHEN** the pet wishes for soap while a right arrow tab is shown
- **THEN** the whole bubble stays left of the tab, and a tap on the tab still changes room

## ADDED Requirements

### Requirement: Tapping a wish
A tap on the pet's wish bubble SHALL move to the room that grants the wish, as `world-rooms` defines, and SHALL perform no care action. A tap on a daydream bubble SHALL do nothing. While room changes rest, a tap on a wish SHALL do nothing.

#### Scenario: Tap the wish
- **WHEN** the Grove is shown and the child taps a wish bubble showing medicine
- **THEN** the Bathroom is shown and no medicine has been given

#### Scenario: Tap a daydream
- **WHEN** the content pet shows a daydream bubble and the child taps it
- **THEN** the room stays the same
