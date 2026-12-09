## MODIFIED Requirements

### Requirement: The BOOT button wakes a dark screen
A press of the board's BOOT button SHALL wake a dark screen in the same way as a tap. While the battery is empty, it SHALL show only the "charge me" screen, as a tap does. The BOOT holds for settings and factory reset SHALL keep working while the device is awake. Releasing the press that woke the screen SHALL NOT put the device back to sleep.

#### Scenario: BOOT press
- **WHEN** the screen is dark and a grown-up presses BOOT briefly
- **THEN** the screen lights up showing the pet

#### Scenario: The waking press is released
- **WHEN** the screen is dark, a grown-up presses BOOT and releases it after 1 s
- **THEN** the screen lights up and stays lit; the release does not put it to sleep

## REMOVED Requirements

### Requirement: Setup mode never sleeps
**Reason**: A gift left in first-time setup and wrapped for two weeks went flat, because setup mode only dimmed.
**Migration**: Replaced by "First-time setup sleeps when left alone" and "Setup mode wakes as a fresh start" below. Settings mode keeps its own 10 min return to the pet (`device-setup`, "Settings mode times out"), after which the pet's idle chain applies.

## ADDED Requirements

### Requirement: First-time setup sleeps when left alone
First-time setup SHALL dim the screen after 2 min idle, as today, and SHALL go into deep sleep after 5 min idle. Idle SHALL mean no touch, no BOOT press and no phone joined to the setup network. A touch SHALL count as activity when it starts; pressure that stays on the screen SHALL NOT keep setup mode awake. Before sleeping it SHALL stop the setup network and turn Wi-Fi off, and the screen, backlight and LED SHALL be off. It SHALL NOT sleep while a saved setup is being checked.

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

### Requirement: Setup mode wakes as a fresh start
A tap on the screen or a BOOT press SHALL wake setup mode from deep sleep. The wake SHALL be a fresh boot under the normal boot rules: first-time setup again from the language screen when setup is not complete, otherwise the pet. Pressure resting on the screen when the device goes to sleep SHALL NOT keep waking it: it SHALL sleep until BOOT is pressed or the pressure goes, and a wake when the pressure goes SHALL sleep again after the usual 5 min, ready for a tap.

#### Scenario: Christmas morning
- **WHEN** the device asleep in first-time setup is unwrapped and the screen is tapped
- **THEN** the language screen appears, ready for setup

#### Scenario: Pressed in the box
- **WHEN** something presses on the screen as setup mode goes to sleep
- **THEN** the device stays asleep while the pressure lasts, instead of waking over and over

#### Scenario: Pressure goes
- **WHEN** the device fell asleep under pressure and the pressure goes
- **THEN** it wakes into setup mode, sleeps again 5 min later, and from then a tap wakes it

### Requirement: A short BOOT press puts the device to sleep
While the screen is on, a BOOT press released before the 3 s hint appears SHALL put the device to sleep at once. In setup mode it SHALL deep-sleep as after 5 min idle. In the pet it SHALL go dark as at the end of the idle chain, after closing anything open through its cancel path. It SHALL be ignored while a grown-ups' screen is open or a saved setup is being checked.

#### Scenario: Before wrapping
- **WHEN** first-time setup is showing and a grown-up presses BOOT briefly
- **THEN** the screen goes off and the device deep-sleeps

#### Scenario: Pet put away
- **WHEN** the pet is on screen and a grown-up presses BOOT briefly
- **THEN** the pet is saved and the screen goes dark, as after the idle chain, and a tap wakes it as usual

#### Scenario: Game open
- **WHEN** a mini-game is running and a grown-up presses BOOT briefly
- **THEN** the game closes without a result and the screen goes dark

#### Scenario: Held for settings
- **WHEN** a grown-up holds BOOT for 4 s and releases it
- **THEN** the settings confirm screen appears and the device does not sleep
