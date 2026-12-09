# battery Specification

## Purpose

Lets the device know how full its battery is and say so without taking screen space. The pet asks to be charged, the animal picker shows a battery icon, a red blink (a build option, off by default) can warn when it is nearly empty, and the device stops safely before the cell runs out.

## Requirements

### Requirement: The battery level is measured
The device SHALL measure the battery voltage while it runs, both awake and dark, averaged over several samples. It SHALL turn the voltage into a rough percentage from 0 to 100 for a single-cell LiPo: about 4.2 V is 100%, and the empty-stop voltage (about 3.45 V) is 0%. Measurements SHALL NOT be taken while Wi-Fi is on.

#### Scenario: Full cell
- **WHEN** a freshly charged cell is fitted and the device runs on it
- **THEN** the battery reads 95% or more

#### Scenario: Reading against a meter
- **WHEN** a grown-up measures the cell with a multimeter during a developer check
- **THEN** the device's reading in the serial log is within 50 mV of the meter after calibration

### Requirement: Levels change only on lasting readings
A battery level (low, very low, empty) SHALL be entered only after several readings in a row are below its threshold. It SHALL be left only after the readings stay clearly above the threshold, with a margin. A short dip, such as a burst of radio or the backlight, SHALL NOT change the level.

#### Scenario: Wi-Fi dip
- **WHEN** the battery is at 25% and one reading during a busy moment would count as 18%
- **THEN** the pet does not ask to be charged

#### Scenario: Back above low
- **WHEN** the battery was low at 19% and rises to 21% while charging
- **THEN** the battery still counts as low until it has risen past the margin

### Requirement: No battery means no warnings
When the reading is implausible for a fitted cell, the device SHALL treat the battery as unknown: it is out of range, or it jumps about within one averaged measurement, as it can with USB power and no cell. While the battery is unknown, there SHALL be no plug thought, no red blink and no empty stop.

#### Scenario: USB only
- **WHEN** the device runs from USB with no battery connected
- **THEN** the pet never asks to be charged, the LED never blinks red and the device never does an empty stop

### Requirement: The pet asks to be charged
While the battery is low (below about 20%), the pet's thought bubble SHALL sometimes show a plug. It SHALL show under the same conditions as a wish, for about the same time. When the pet has no wish, the plug SHALL take the daydream's turn. When the pet has a wish, every third bubble SHALL be the plug. The plug SHALL NOT be tappable.

#### Scenario: Content pet, low battery
- **WHEN** the battery is at 18% and the pet is happy, awake, at home and idle
- **THEN** its thought bubble shows a plug now and then, and no daydream is shown in its place

#### Scenario: Thirsty pet, low battery
- **WHEN** the battery is at 18% and the pet wishes for a drink
- **THEN** its bubbles show the drink glass twice, then the plug, and so on

#### Scenario: Tapping the plug
- **WHEN** the plug thought is shown and the child taps it
- **THEN** the room does not change and the tap reaches the pet as a normal touch

#### Scenario: Asleep or away
- **WHEN** the battery is low and the pet is asleep, at school or at grandma's
- **THEN** no plug thought appears

### Requirement: The animal picker shows the battery
The animal picker SHALL show a small battery icon in its bottom row, next to its buttons, with a fill matching the battery percentage in four steps. It SHALL be green above 40%, orange from 20% to 40%, and red when low. The icon SHALL NOT be a button. When the battery is unknown, no icon SHALL show. The room screens SHALL NOT show a battery.

#### Scenario: Checking the battery
- **WHEN** the battery is at 64% and the child opens the animal picker
- **THEN** a green battery icon, filled about two-thirds, shows next to the picker's buttons

#### Scenario: Low battery in the picker
- **WHEN** the battery is at 18% and the picker is open
- **THEN** the battery icon is red with one step filled

#### Scenario: Tapping the icon
- **WHEN** the child taps the battery icon
- **THEN** nothing happens, and the picker stays open

#### Scenario: USB only
- **WHEN** the device runs from USB with no battery connected and the picker is open
- **THEN** the icon may show a full green battery, because the charger's output reads like a charged cell, and no warning follows

#### Scenario: While charging
- **WHEN** the device is plugged in and charging
- **THEN** the icon follows the charging voltage and may show fuller than the cell's real charge

### Requirement: A red blink when the battery is very low
The red blink is a build option and SHALL be off by default: in the case, the cell covers the LED on the back of the board, so nobody would see it. With the blink off, the LED SHALL stay off in every colour, and the device SHALL NOT wake to blink. With the blink built in, while the battery is very low (below about 15%), the board's red LED SHALL blink about once a minute, for about 2 seconds. It SHALL blink both while the screen is lit and while it is dark. It SHALL NOT blink during the night window, or while the pet sleeps for the night when the clock is unknown. The LED SHALL otherwise stay off, in every colour.

#### Scenario: Default build
- **WHEN** the device runs the default build and the battery is at 12% at 16:00
- **THEN** the LED stays off and the screen stays dark; the plug thought and the picker still warn

#### Scenario: Very low on a shelf, blink built in
- **WHEN** the blink is built in, the battery is at 12% at 16:00 and the screen has been dark for an hour
- **THEN** the red LED has blinked about once a minute, and the screen stayed dark

#### Scenario: Night
- **WHEN** the blink is built in and the battery is at 12% at 23:00
- **THEN** the LED stays off until the night window ends

#### Scenario: Normal battery
- **WHEN** the battery is at 50%
- **THEN** the LED never lights in any colour

### Requirement: The device stops safely when empty
When the battery reaches empty, the device SHALL save everything, close whatever is open as if it were cancelled, and show a "charge me" screen with a plug and the text "Laad me op!" / "Charge me!" for about 4 seconds. It SHALL then go dark. Empty is about 3.45 V, before the cell's own cut-off.

#### Scenario: Empty during the day
- **WHEN** the battery reaches empty while the child looks at the pet in the Grove
- **THEN** the "charge me" screen shows for about 4 seconds, then the screen goes dark, and the pet's state is saved

#### Scenario: Empty during a game
- **WHEN** the battery reaches empty during a catch game with 8 caught and a best of 14
- **THEN** the game closes without a result, the best stays 14, and the "charge me" screen shows

#### Scenario: Empty at night
- **WHEN** the battery reaches empty at 02:00 while the screen is dark
- **THEN** the device saves and stays dark, with no "charge me" screen and no light

### Requirement: An empty device stays quiet until charged
While the battery is empty, the screen SHALL light only for a tap or a BOOT press, and only to show the "charge me" screen for about 4 seconds. Care SHALL keep running in the dark as during any sleep. Once the readings recover past a margin, as they do while charging, the empty state SHALL end. The next wake SHALL then show the pet as usual.

#### Scenario: Tap while empty
- **WHEN** the device is empty and dark, and the child taps the screen
- **THEN** the "charge me" screen shows for about 4 seconds and the screen goes dark again, and the tap does nothing else

#### Scenario: Plugged in
- **WHEN** the device is empty and dark, a grown-up plugs in the charger, and 10 minutes later the child taps the screen
- **THEN** the screen lights and shows the pet as usual

#### Scenario: Morning while empty
- **WHEN** the device is empty and dark and the wake time arrives
- **THEN** the screen stays dark, and the pet's morning still happens in its care
