# update-notice Specification

## Purpose

Lets a gifted device learn that a newer firmware version exists and tell a grown-up about it, without bothering the child and without changing anything by itself.

## Requirements

### Requirement: The device knows its own version
The firmware SHALL carry a version number of three parts (major.minor.patch). The setup page SHALL show the installed version, in first-time setup and in settings mode.

#### Scenario: Reading the installed version
- **WHEN** a grown-up opens the setup page on a device with version 1.1.1
- **THEN** the page shows version 1.1.1

### Requirement: Nightly version check
After a nightly time check that got the network time, the device SHALL request the newest published version number before it turns Wi-Fi off. It SHALL NOT make this request at a power-up, at a clock retry or in setup mode. The request SHALL end within 20 s, whatever the server does.

#### Scenario: A normal night
- **WHEN** the nightly time check has synced the time
- **THEN** the device makes one version request, turns Wi-Fi off and goes back to sleep, with the screen dark throughout

#### Scenario: Switching the device on
- **WHEN** the device is powered up
- **THEN** it makes no version request, and the pet appears as fast as before

#### Scenario: Server does not answer
- **WHEN** the version server accepts the connection but sends nothing
- **THEN** the device gives up within 20 s and goes back to sleep

### Requirement: Versions are compared by number
The device SHALL treat a published version as newer only when it is higher than the installed one, comparing major, then minor, then patch as numbers. An answer that is not exactly a three-part version number SHALL be ignored.

#### Scenario: Two-digit part
- **WHEN** the installed version is 1.9.0 and the published version is 1.10.0
- **THEN** the published version is newer

#### Scenario: Same or older version
- **WHEN** the published version is equal to or lower than the installed one
- **THEN** no notice is shown

#### Scenario: Strange answer
- **WHEN** the answer is a web page, an error page, empty or too long
- **THEN** it is ignored, and what the device knew before stays

### Requirement: A known newer version is remembered
The device SHALL keep the last valid published version across restarts and power cuts. A failed check SHALL NOT change it. The notice SHALL disappear once the installed version is no longer lower than the remembered one. A factory reset SHALL erase it.

#### Scenario: Battery ran flat
- **WHEN** the device knows about version 1.2.0 and the battery runs flat and is charged again
- **THEN** the notice is still shown without a new check

#### Scenario: After the update
- **WHEN** a device that announced version 1.2.0 is updated to 1.2.0 with its saves kept
- **THEN** the notice is gone at the first boot

### Requirement: The grown-ups button shows a dot
While a newer version is known, the grown-ups button in the species picker SHALL show a small dot. The dot SHALL NOT change what the button does or how long it must be held. Without a newer version there SHALL be no dot.

#### Scenario: Newer version known
- **WHEN** the picker opens while version 1.2.0 is known and 1.1.1 is installed
- **THEN** the grown-ups button shows the dot, and a 3 s hold on it opens the settings confirm as before

### Requirement: The settings page names the new version
While a newer version is known, the setup page in settings mode SHALL show the new version number and the address of the update page, in the page's language. The address SHALL be readable as text and SHALL come from the firmware, never from the server's answer. On the home network it SHALL also be a link; on the device's own network it SHALL NOT, because the phone has no internet there.

#### Scenario: Newer version known
- **WHEN** a grown-up opens settings while version 1.2.0 is known
- **THEN** the page says that version 1.2.0 is available and shows where to read how to update

#### Scenario: First-time setup
- **WHEN** the setup page is opened in first-time setup
- **THEN** no update line is shown

#### Scenario: Phone on the home network
- **WHEN** the settings page is open on the home network while version 1.2.0 is known
- **THEN** a tap on the address opens the update page

### Requirement: The child is not bothered
The notice SHALL appear only on the grown-ups button and on the setup page. It SHALL NOT open a screen, light the display, or change the pet, its needs or its mood. A failed check SHALL NOT be shown anywhere.

#### Scenario: Playing with a known update
- **WHEN** a newer version is known and the child plays with the pet
- **THEN** the pet's rooms, games and messages are the same as without it

### Requirement: The version request carries no personal data
The version request SHALL NOT contain the child's name, birthdate, network details, installed version or any device identifier. The answer SHALL only ever be used as a version number: the device SHALL NOT download or install firmware by itself.

#### Scenario: What the server sees
- **WHEN** the device makes the version request
- **THEN** the request is the same for every device, and only the home's internet address is visible to the server, as with any request
