## MODIFIED Requirements

### Requirement: Shared candy palette
Every on-screen control SHALL take its colours from one shared theme: bubblegum pink, mint, sunshine yellow, cream/white surfaces and dark ink text. The theme SHALL also hold the three care-meter fills (a candy green, the sunshine yellow and a clear red) and the meter track, plus the greys of a resting care button and the colours of its rest ring. No control SHALL use its own hard-coded colours outside the theme. This covers the top bar, meters, buttons, speech bubble, banner, state message and species picker.

#### Scenario: Controls share the palette
- **WHEN** the main screen and the species picker are each shown in daytime
- **THEN** both use only the theme's pink, mint, yellow, cream and ink colours for their panels, tiles, buttons and text

#### Scenario: Meter fills come from the theme
- **WHEN** the four meters show a green, a yellow and a red bar
- **THEN** each fill colour is one of the theme's three meter colours

### Requirement: Top bar
The top of the screen SHALL show a bar with the pet's name at the left and the four care meters at the right. The bar SHALL have two optional text slots after the name: an age line and a small status badge. Each slot SHALL take no space while empty. The meters SHALL NOT move when the name or slots change.

#### Scenario: Plain bar
- **WHEN** no age and no badge have been set
- **THEN** the bar shows only the name and the four meters

#### Scenario: Badge shown
- **WHEN** another feature sets the badge text to "school"
- **THEN** a small yellow badge reading "school" appears after the name, and the meters do not move

#### Scenario: Long name does not push the meters off-screen
- **WHEN** the name is 12 characters long
- **THEN** the name is shortened to fit and every icon and bar of all four meters stays fully on-screen

#### Scenario: Meters readable at night
- **WHEN** the top bar is navy at night
- **THEN** every meter's track and fill stay clearly visible against it

### Requirement: Picture icons for every control
Every action in the action list, and every need meter, SHALL show a picture icon rather than a text label. The theme SHALL also provide the heart, star, sparkle and seasonal particle pictures. All icons SHALL be built into the firmware, so no file on the filesystem is needed to show them.

#### Scenario: Every button has a picture
- **WHEN** the action bar is shown
- **THEN** every button shows a picture icon and no text label

#### Scenario: Icons without the filesystem
- **WHEN** the device boots with an empty sprite filesystem
- **THEN** every button, meter and effect icon still appears
