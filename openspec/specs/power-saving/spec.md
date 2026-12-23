# power-saving Specification

## Purpose

Makes the pet last on a battery: with nobody touching it, the pet dozes, the screen dims and slows down, and then the device goes dark and sleeps, waking instantly for a tap, the BOOT button or the day's schedule.

## Requirements

### Requirement: The pet dozes when left alone
After about 2.5 minutes without a touch, a pet that is home and on screen SHALL doze; the doze is the first idle step. A tap SHALL end the doze, and the tap SHALL still be handled as normal input.

#### Scenario: Left alone in the afternoon
- **WHEN** the pet is home and content at 16:00 and nobody touches the screen for 2.5 minutes
- **THEN** it dozes but still looks content (no nightcap, no Z's), and the screen stays bright

#### Scenario: Dozing does not stop the clock
- **WHEN** the pet dozes for 30 seconds during the day
- **THEN** its needs keep dropping at the normal rate

#### Scenario: Tap on a dozing pet
- **WHEN** the pet dozes and the child presses FEED
- **THEN** the doze ends and the pet is fed

### Requirement: The doze keeps the pet's real look
A dozing pet SHALL keep showing its real mood. It SHALL NOT show the sleeping look (closed eyes, nightcap, sleep mask, Z's), which belongs to real sleep only (night, a baby's or kid's nap, the clock-unknown nap).

#### Scenario: A grumpy pet dozes
- **WHEN** a grumpy pet is left alone in the morning until it dozes
- **THEN** it still looks grumpy, with no nightcap, sleep mask or Z's

#### Scenario: A real nap still looks asleep
- **WHEN** a baby pet's daytime nap starts
- **THEN** it shows the sleeping look, as it did before dozing existed

### Requirement: Dozing changes nothing else
While the pet dozes, the screen SHALL stay at full brightness and the full animation rate. Dozing SHALL NOT pause the world clock or change any need, mood or timer.

#### Scenario: Bright while dozing
- **WHEN** the pet has dozed for 20 seconds
- **THEN** the screen is at full brightness and the scenery moves at the normal rate

#### Scenario: Waking from a doze
- **WHEN** a happy pet dozes for 30 seconds and the child then taps the screen
- **THEN** the pet is still happy, and its poop and sick timers ran on as if it had never dozed

### Requirement: The screen dims and slows after the doze
About 30 seconds after the doze starts, the backlight SHALL dim to about 11%, and screen animation SHALL slow to about 5 frames per second. The pet SHALL keep dozing. A tap on a dimmed screen SHALL restore full brightness and the full animation rate, and the tap SHALL still be handled as normal input.

#### Scenario: Dim after the doze
- **WHEN** the pet has dozed for 30 seconds with no touch
- **THEN** the screen dims and the scenery moves in slower steps

#### Scenario: Tap while dimmed
- **WHEN** the screen is dimmed in the Games corner and the child presses quick play
- **THEN** the screen is bright again, the pet wakes and the play starts

### Requirement: The device sleeps after the dim
About 1 minute after the screen dims with no touch, the device SHALL go dark. The backlight SHALL be off, the screen SHALL stop drawing and the device SHALL enter its low-power sleep. Before it sleeps, the pet's state SHALL be saved. Sleeping SHALL NOT restart the device or lose anything shown on the screen.

#### Scenario: Shelf for an hour
- **WHEN** nobody touches the device for an hour during the day
- **THEN** after about 4 minutes it is dark and stays dark, drawing only its sleep current

#### Scenario: Power lost while asleep
- **WHEN** the device sleeps and the battery runs flat
- **THEN** on the next power-up the pet comes back as it was saved when it went to sleep, under the normal boot rules

### Requirement: The away pet only dims and sleeps
While the pet is at school or at grandma's, it is hidden and SHALL NOT doze. The screen SHALL dim after the same idle time as the doze would start plus its 30 seconds, then go dark 1 minute later.

#### Scenario: At school
- **WHEN** the pet is at school and nobody touches the screen
- **THEN** no doze is shown, the screen dims after about 3 minutes and goes dark about 1 minute later

### Requirement: Lights out goes dark sooner
After a tuck-in turns the lights out, the device SHALL go dark about 1 minute later if nobody touches the screen, without the doze and dim stages. A tap SHALL wake it as from any dark screen.

#### Scenario: Tucked in and left
- **WHEN** the child tucks the pet in at 20:10 and does not touch the screen again
- **THEN** the screen goes dark at about 20:11 and stays dark until a tap or the morning wake time

### Requirement: Activity keeps the device awake
The idle chain SHALL NOT advance while the child is doing something or the pet is busy. This covers a game, the bath, bedtime with the blanket and lamp open, the play menu, eating, the growing-up party, a hatching egg, a finger on the screen and the kick ball. The idle time SHALL start counting when that activity ends.

#### Scenario: Long memory game
- **WHEN** the child thinks for 5 minutes without touching during a memory game
- **THEN** the screen does not dim or go dark while the game is open

#### Scenario: Party ends
- **WHEN** the growing-up party ends and nobody touches the screen
- **THEN** the pet dozes about 2.5 minutes after the party ended

### Requirement: Idle overlays close themselves
The species picker and the naming keyboard SHALL close after about 2.5 minutes without a touch, the same as cancelling them. The idle chain SHALL then continue from the normal scene.

#### Scenario: Forgotten picker
- **WHEN** the species picker is left open and nobody touches it
- **THEN** it closes without swapping the animal, and the pet then dozes, the screen dims and goes dark as usual

### Requirement: A tap wakes a dark screen
A tap anywhere on a dark screen SHALL wake the device at once. The screen SHALL light at full brightness and show the room `world-rooms` picks for a lit screen: the Grove for an egg or a pet that is away or at school, otherwise the Bedroom during the night window and the Grove outside it. The waking tap SHALL only wake: it SHALL NOT press a button, touch the pet or start anything, also when it lands on a control. Input SHALL work normally from the next touch. While the battery is empty (`battery`), the tap SHALL show only the "charge me" screen instead of a room.

#### Scenario: Wake tap on FEED
- **WHEN** the screen is dark with the Kitchen last shown at 16:00, and the child taps where the FEED button is
- **THEN** the screen lights up in the Grove and the pet is not fed

#### Scenario: Second tap acts
- **WHEN** the screen lit up from a tap and the child then presses a button
- **THEN** that button's action happens

#### Scenario: Tap while the battery is empty
- **WHEN** the screen is dark and the battery is empty, and the child taps the screen
- **THEN** the "charge me" screen shows for about 4 seconds instead of a room, and the screen goes dark again

### Requirement: The BOOT button wakes a dark screen
A press of the board's BOOT button SHALL wake a dark screen in the same way as a tap. While the battery is empty, it SHALL show only the "charge me" screen, as a tap does. The BOOT holds for settings and factory reset SHALL keep working while the device is awake. Releasing the press that woke the screen SHALL NOT put the device back to sleep.

#### Scenario: BOOT press
- **WHEN** the screen is dark and a grown-up presses BOOT briefly
- **THEN** the screen lights up showing the pet

#### Scenario: The waking press is released
- **WHEN** the screen is dark, a grown-up presses BOOT and releases it after 1 s
- **THEN** the screen lights up and stays lit; the release does not put it to sleep

### Requirement: The schedule wakes the screen
When network time is known, a sleeping device SHALL light its screen by itself at the configured wake time, at bedtime, and at the end of the school window on a school day. The pet SHALL be shown as it really is at that moment, in the room that fits: awake in the Grove for the morning, sleepy in the Bedroom at bedtime with the bedtime button ready, or home from school in the Grove. If nobody touches it, the idle chain SHALL run again. While the battery is empty (`battery`), the schedule SHALL NOT light the screen: the change happens in the dark, as in "Other schedule changes happen in the dark".

#### Scenario: Morning
- **WHEN** the device has been dark since 20:31 and the wake time 07:00 arrives
- **THEN** the screen lights up at 07:00 and shows the pet waking up for the day in the Grove

#### Scenario: Bedtime cue
- **WHEN** the device is dark at 19:58 with the Kitchen last shown, and bedtime 20:00 arrives
- **THEN** the screen lights at 20:00 in the Bedroom with the bedtime button ready, so the child can tuck the pet in

#### Scenario: Home from school, nobody there
- **WHEN** the screen lights at 15:30 on a school day and nobody touches it
- **THEN** the pet dozes, the screen dims and then goes dark again

#### Scenario: Wake time with an empty battery
- **WHEN** the device is dark with an empty battery and the wake time 07:00 arrives
- **THEN** the screen stays dark, and the pet's day starts in its care

### Requirement: Other schedule changes happen in the dark
When network time is known, a sleeping device SHALL apply the start of the school window, and its own timed naps, at their times without lighting the screen. It SHALL then sleep again. The pet's care SHALL follow those changes exactly as if the screen had been on.

#### Scenario: School starts while dark
- **WHEN** the device is dark at 08:30 on a school day
- **THEN** the screen stays dark, and from 08:30 the pet's needs drop at school speed

### Requirement: Nightly time check
When network time was set at boot, the device SHALL check the time once a night while the pet sleeps, by restarting with the screen dark. It SHALL join the stored network, sync the time, make the weather request when a home town is known (`real-weather`), the holiday request when a school region is known (`school-holidays`) and the version request (`update-notice`), one after another, turn Wi-Fi off and go back to sleep. A failed request SHALL NOT stop the next one while time is left. Wi-Fi SHALL be off within 60 s of the restart, whatever the servers do. The backlight SHALL stay off from the restart until the device sleeps again, not even a brief flash. The restart SHALL NOT count as a new bedtime, show "I napped" or change any need. If the check fails, the device SHALL keep its current clock.

#### Scenario: Clock corrected overnight
- **WHEN** the device has slept through two days and its clock has drifted by a minute
- **THEN** after the next night's check the clock is correct again, and the screen stayed dark throughout

#### Scenario: Router off at night
- **WHEN** the home network is off during the nightly check
- **THEN** the device keeps its clock, stays dark, and school and night keep working the next day

#### Scenario: Version request fails
- **WHEN** the time is synced at night but the version request fails
- **THEN** the corrected clock, the new forecast and the new holidays are kept, the screen stays dark and the device goes back to sleep

#### Scenario: Weather request fails
- **WHEN** the time is synced at night but the weather service does not answer
- **THEN** the holiday and version requests are still made, and the corrected clock and the kept forecast stay

#### Scenario: Everything hangs
- **WHEN** all three services accept the connection but never answer
- **THEN** Wi-Fi is off within 60 s, everything known before is kept, and the device goes back to sleep

### Requirement: The screen never lights by itself at night
During the night window, the screen SHALL light only for a tap or a BOOT press. An unexpected restart during the night window, such as a crash, a watchdog reset or a low-battery reset, SHALL start with the screen dark and go back to sleep, as the nightly check does. A power-up by switching the device on, and a restart a grown-up asked for (settings), SHALL light the screen as usual.

#### Scenario: Nightly check in a dark bedroom
- **WHEN** the nightly time check restarts the device at 03:00
- **THEN** the screen shows no light at any moment, from the restart until the device sleeps again

#### Scenario: Low battery at night
- **WHEN** the battery is nearly flat and the device resets itself at 02:00
- **THEN** it starts with the screen dark, and keeps the screen dark if it resets again

#### Scenario: Switched on at night
- **WHEN** a grown-up switches the device on at 22:00
- **THEN** the screen lights and shows the sleeping pet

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

### Requirement: Developer builds can stay awake
A developer build SHALL be able to switch the sleep stage off, so the device dims but never goes dark and serial debug keys keep working. A debug key SHALL move the device to the next idle stage at once. Each stage change SHALL be logged on the serial port.

#### Scenario: No-sleep build
- **WHEN** a no-sleep developer build is left alone for 10 minutes
- **THEN** the pet dozes and the screen dims, but it never goes dark
