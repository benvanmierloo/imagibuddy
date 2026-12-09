## MODIFIED Requirements

### Requirement: BOOT button opens settings
While the firmware runs, holding the board's BOOT button for 3 s SHALL show a hint. Releasing it before 10 s SHALL open the same settings confirm screen as the picker button. This SHALL work on any screen, including while the egg keeps the picker closed. A press released before the hint SHALL NOT open anything; it puts the device to sleep (`power-saving`, "A short BOOT press puts the device to sleep").

#### Scenario: Settings while the egg is shown
- **WHEN** the egg is shown and a grown-up holds BOOT for 4 s and releases it
- **THEN** the settings confirm screen appears

#### Scenario: Short press
- **WHEN** BOOT is pressed for less than 3 s while the screen is on
- **THEN** no settings screen opens, and the device goes to sleep

### Requirement: Abandoned setup harms nothing
Settings SHALL be saved only by a complete Save on the setup page. Leaving the page, losing the phone connection, deep sleep or a power cut before Save SHALL leave the stored settings as they were. A power cut after Save but before the Wi-Fi check SHALL reopen setup with the saved values pre-filled.

#### Scenario: Phone walks away
- **WHEN** the grown-up fills half the page and closes the browser
- **THEN** nothing is saved, and setup mode keeps waiting; once no phone is joined, it sleeps after 5 min idle

#### Scenario: Woken after sleeping
- **WHEN** first-time setup slept and is woken by a tap
- **THEN** it starts again from the language screen and nothing was saved

#### Scenario: Power cut during the Wi-Fi check
- **WHEN** the battery runs flat after Save, during the Wi-Fi check, on a first-time setup
- **THEN** the next boot opens setup mode with the saved name, birthdate and network pre-filled
