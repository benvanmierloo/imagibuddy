# Spec Delta

## MODIFIED Requirements

### Requirement: First-time setup sleeps when left alone
First-time setup SHALL dim the screen after 2 min idle, as today, and SHALL go into deep sleep after 5 min idle. Idle SHALL mean no touch, no BOOT press, no phone joined to the setup network and no setup page open on the home network. That page SHALL count as open until 5 min after the device last heard from it. A touch SHALL count as activity when it starts; pressure that stays on the screen SHALL NOT keep setup mode awake. Before sleeping it SHALL stop the setup page and the setup network and turn Wi-Fi off, and the screen, backlight and LED SHALL be off. It SHALL NOT sleep while a Wi-Fi network is being tried or a setup is being saved.

#### Scenario: Wrapped in setup mode
- **WHEN** first-time setup shows the language screen and nobody touches it for 5 min
- **THEN** the screen goes off, the setup network disappears and the device stays asleep

#### Scenario: Phone joined
- **WHEN** a grown-up's phone is joined to the setup network and the grown-up takes 8 min to fill in the page
- **THEN** setup mode stays awake and the Save works

#### Scenario: Pressed in the box while awake
- **WHEN** something starts pressing on the screen of first-time setup and stays there
- **THEN** setup mode sleeps 5 min after the pressure started, and wakes when it goes

#### Scenario: Dim first
- **WHEN** first-time setup is left alone for 3 min
- **THEN** the screen is dimmed but still visible, and the setup network is still up

#### Scenario: Page open on the home network
- **WHEN** the setup page is open on a phone on the home network and the grown-up takes 8 min to fill it in
- **THEN** setup mode stays awake and the Save works

#### Scenario: Parent looks something up
- **WHEN** the grown-up leaves the page for another app for 7 min and comes back
- **THEN** the device is still awake, and the typed fields can be saved

#### Scenario: Second code never scanned
- **WHEN** the device shows the code for step two and nobody scans it or touches the screen for 5 min
- **THEN** the device sleeps, and a tap brings it back to the language screen with the Wi-Fi remembered
