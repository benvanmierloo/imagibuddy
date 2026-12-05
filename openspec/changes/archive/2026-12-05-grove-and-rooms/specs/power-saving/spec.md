# Spec Delta

## MODIFIED Requirements

### Requirement: The screen dims and slows after the doze
About 30 seconds after the doze starts, the backlight SHALL dim to about 11%, and screen animation SHALL slow to about 5 frames per second. The pet SHALL keep dozing. A tap on a dimmed screen SHALL restore full brightness and the full animation rate, and the tap SHALL still be handled as normal input.

#### Scenario: Dim after the doze
- **WHEN** the pet has dozed for 30 seconds with no touch
- **THEN** the screen dims and the scenery moves in slower steps

#### Scenario: Tap while dimmed
- **WHEN** the screen is dimmed in the Games corner and the child presses quick play
- **THEN** the screen is bright again, the pet wakes and the play starts

### Requirement: A tap wakes a dark screen
A tap anywhere on a dark screen SHALL wake the device at once. The screen SHALL light at full brightness and show the room `world-rooms` picks for a lit screen: the Grove for an egg or a pet that is away or at school, otherwise the Bedroom during the night window and the Grove outside it. The waking tap SHALL only wake: it SHALL NOT press a button, touch the pet or start anything, also when it lands on a control. Input SHALL work normally from the next touch.

#### Scenario: Wake tap on FEED
- **WHEN** the screen is dark with the Kitchen last shown at 16:00, and the child taps where the FEED button is
- **THEN** the screen lights up in the Grove and the pet is not fed

#### Scenario: Second tap acts
- **WHEN** the screen lit up from a tap and the child then presses a button
- **THEN** that button's action happens

### Requirement: The schedule wakes the screen
When network time is known, a sleeping device SHALL light its screen by itself at the configured wake time, at bedtime, and at the end of the school window on a school day. The pet SHALL be shown as it really is at that moment, in the room that fits: awake in the Grove for the morning, sleepy in the Bedroom at bedtime with the bedtime button ready, or home from school in the Grove. If nobody touches it, the idle chain SHALL run again.

#### Scenario: Morning
- **WHEN** the device has been dark since 20:31 and the wake time 07:00 arrives
- **THEN** the screen lights up at 07:00 and shows the pet waking up for the day in the Grove

#### Scenario: Bedtime cue
- **WHEN** the device is dark at 19:58 with the Kitchen last shown, and bedtime 20:00 arrives
- **THEN** the screen lights at 20:00 in the Bedroom with the bedtime button ready, so the child can tuck the pet in

#### Scenario: Home from school, nobody there
- **WHEN** the screen lights at 15:30 on a school day and nobody touches it
- **THEN** the pet dozes, the screen dims and then goes dark again
