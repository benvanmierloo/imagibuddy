# Spec Delta

## ADDED Requirements

### Requirement: The home Wi-Fi is checked before the rest
In setup mode, a network and password sent from the page SHALL be tried at once, before anything else is asked. The page SHALL tell the grown-up to look at the device. The device SHALL then close its access point, join the home Wi-Fi within 15 s and sync the time.
- On success the network SHALL be stored, and setup SHALL go on with step two.
- On failure the screen SHALL name the network and offer "Fix Wi-Fi" and "Continue without Wi-Fi". "Fix Wi-Fi" SHALL reopen step one with the network filled in. "Continue without Wi-Fi" SHALL open the full form on the device's own network, and a Save there SHALL keep the typed network for later boots.

#### Scenario: Right password
- **WHEN** the grown-up picks the home network and types the right password
- **THEN** the screen says "Verbonden!" and shows the code for step two

#### Scenario: Wrong password
- **WHEN** the password is wrong
- **THEN** the screen says so before the name, birthdate or anything else was asked, and "Fix Wi-Fi" reopens step one with the network filled in

#### Scenario: Router off
- **WHEN** the home router is off during setup and the grown-up taps "Continue without Wi-Fi" and fills in the form
- **THEN** the pet starts with no clock, and a later boot joins the typed network once the router is back

### Requirement: Step two on the home network
Once the device has joined the home Wi-Fi, it SHALL serve the rest of the setup page there. The screen SHALL name the home network, ask the grown-up to put the phone on it, and show the page's address as text and as a QR code. When the page is opened, the screen SHALL change to a short message that the rest is filled in on the phone. The setup access point SHALL be off during this step.

#### Scenario: Phone goes back by itself
- **WHEN** the device has joined "Thuis", the phone has gone back to "Thuis" and the grown-up scans the second code
- **THEN** the page opens with the other fields, and the phone has internet

#### Scenario: Typed address
- **WHEN** the camera does not read codes and the grown-up types the shown address
- **THEN** the same page opens

### Requirement: Saving ends setup
After a complete Save, on either network, the screen SHALL confirm it, with the local time when the clock is known, and the device SHALL restart into the pet. No Wi-Fi check SHALL follow a Save.

#### Scenario: Saved with a clock
- **WHEN** the grown-up saves step two at 17:42
- **THEN** the screen shows that it is done and that it is 17:42, and the device restarts into the pet

#### Scenario: Saved without a clock
- **WHEN** the full form is saved after "Continue without Wi-Fi"
- **THEN** the screen shows that it is done, without a time, and the device restarts into the pet

### Requirement: The page on the home network is private
The page on the home network SHALL open only at an address with a random code of at least 6 characters, made new for each setup session and shown only on the device's screen. Every other address SHALL get an empty refusal that does not mention the device. On the home network the device SHALL NOT accept or send a Wi-Fi password, and SHALL NOT send the list of nearby networks. The page and its code SHALL stop working when setup mode ends.

#### Scenario: Someone else at home
- **WHEN** another device on the home network opens the pet's address without the code
- **THEN** it gets a refusal, and sees no name, birthdate or setting

#### Scenario: Old address
- **WHEN** a grown-up opens yesterday's setup address from the phone's history
- **THEN** nothing opens, also when settings mode is open again

### Requirement: A way on when the phone can't reach the pet
The step-two screen SHALL offer "Lukt het niet?" ("Not working?"). It SHALL explain that phone and pet must be on the same Wi-Fi and that a guest network or a VPN can keep them apart, and SHALL offer to try again or to go on without internet. Going on SHALL open the full form on the device's own network. The Wi-Fi that was joined SHALL be kept.

#### Scenario: Guest network
- **WHEN** the home network keeps its devices apart, so the page does not open, and the grown-up taps "Lukt het niet?" and goes on without internet
- **THEN** the device opens its own network again, the full form is filled in there, and the pet starts with a clock

#### Scenario: Phone was still on mobile data
- **WHEN** the grown-up reads the hint, puts the phone on the home Wi-Fi and taps "Nog eens proberen"
- **THEN** the same code is shown again and the page opens

## REMOVED Requirements

### Requirement: Wi-Fi is checked on the device after saving
**Reason**: The Wi-Fi is now checked first, before the other fields are asked.
**Migration**: See "The home Wi-Fi is checked before the rest" for the check and its two choices, and "Saving ends setup" for what follows a Save.

## MODIFIED Requirements

### Requirement: Protected setup access point
When setup mode needs its own network (step one, or the full form without the home network), the device SHALL open its own Wi-Fi access point named "ImagiBuddy-" plus a 4-character device code, protected by a random password made for this setup session. The screen, titled ImagiBuddy, SHALL show the network name, the password, and a QR code that joins it, with short numbered instructions.

#### Scenario: Join by camera
- **WHEN** the grown-up scans the screen's QR code with a phone camera and accepts
- **THEN** the phone joins the device's network without typing the password

#### Scenario: Network name
- **WHEN** a phone lists nearby Wi-Fi networks while the device's own network is open
- **THEN** it shows a network such as "ImagiBuddy-1A2B", matching the name on the screen

#### Scenario: New password each session
- **WHEN** setup mode is opened twice
- **THEN** the two sessions show different access point passwords

### Requirement: Setup page fields
The setup page SHALL ask in two steps. Step one SHALL ask only for the home Wi-Fi network and password, and SHALL offer to go on without Wi-Fi. Step two SHALL ask for the child's name and birthdate, the timezone and the language, and SHALL show the joined network with a way to choose another. An optional section SHALL hold the school schedule, bedtime, wake time and school-holiday dates, pre-filled with the current values or the compiled defaults. The full form on the device's own network SHALL have all the fields of step two.

#### Scenario: Optional section untouched
- **WHEN** the grown-up fills in only the required fields and saves
- **THEN** the school and bedtime schedule stay at the compiled defaults (Mon–Fri 08:30–15:30, bedtime 20:00, wake 07:00)

#### Scenario: Schedule changed
- **WHEN** the grown-up sets school to 08:15–15:45 on every school day and bedtime to 20:30, and saves
- **THEN** after the restart, school mode and bedtime follow the new times

#### Scenario: No Wi-Fi at home
- **WHEN** the grown-up chooses to go on without Wi-Fi in step one, fills in the form and saves
- **THEN** the pet starts without a clock, and it knows the child's name and birthday

### Requirement: Home Wi-Fi from a scan list
Step one of the setup page SHALL list the Wi-Fi networks the device found, strongest first. It SHALL also allow typing a network name for a hidden network. For a new or changed network, an empty password SHALL be accepted only for an open network.

#### Scenario: Pick from the list
- **WHEN** the grown-up picks their network from the list and types its password
- **THEN** that network and password are tried, and saved once they work

#### Scenario: Hidden network
- **WHEN** the home network is hidden and the grown-up types its name
- **THEN** the typed name is used to join, and saved once it works

### Requirement: Setup can be postponed
The setup screen SHALL offer a "Later" choice in first-time setup, in both steps. After a confirm, setup SHALL be marked complete with compiled defaults, the chosen language, and the Wi-Fi if it was joined in this setup. The grown-ups' settings SHALL remain available to finish later.

#### Scenario: No phone at hand
- **WHEN** the grown-up taps Later before a Wi-Fi was joined, and confirms
- **THEN** the pet starts without a clock, and on the next boot setup mode does not open by itself

#### Scenario: Later in step two
- **WHEN** the Wi-Fi was joined and the grown-up taps Later on the step-two screen
- **THEN** the pet starts with a clock and the default schedule

### Requirement: Abandoned setup harms nothing
The settings on the page SHALL be saved only by a complete Save. The home Wi-Fi SHALL be saved on its own as soon as the device has joined it. Leaving the page, losing the phone connection, deep sleep or a power cut SHALL leave everything else as it was. First-time setup that is opened again with a joined Wi-Fi SHALL go straight from the language screen to step two.

#### Scenario: Phone walks away
- **WHEN** the grown-up fills half of step two and closes the browser
- **THEN** nothing but the Wi-Fi is saved, and setup mode keeps waiting; it sleeps once nothing was heard from the page for 10 min

#### Scenario: Woken after sleeping
- **WHEN** first-time setup slept and is woken by a tap
- **THEN** it starts again from the language screen, and only a Wi-Fi that was joined is remembered

#### Scenario: Power cut during the Wi-Fi check
- **WHEN** the battery runs flat during the Wi-Fi check of a first-time setup
- **THEN** the next boot opens setup mode from the language screen, with no broken settings

### Requirement: Changing the home Wi-Fi
The settings page SHALL offer to choose another Wi-Fi, before any other field. Choosing it SHALL take the device back to step one on its own network. The new network SHALL replace the old one once it was joined, or when the grown-up continues without Wi-Fi and saves. When settings mode cannot join the stored network, the screen SHALL offer the same two choices as a failed check.

#### Scenario: New router
- **WHEN** the family's network changes and a grown-up opens settings
- **THEN** the screen says the old network can't be reached, "Fix Wi-Fi" leads to step one, and after the new one is joined every later boot syncs the time on it

#### Scenario: Changed their mind
- **WHEN** a grown-up chooses another Wi-Fi and then taps "Back to my pet" in step one
- **THEN** the old network is kept

### Requirement: Stored Wi-Fi password is never shown
The stored Wi-Fi password SHALL never be sent to the setup page or shown on the screen. A page on the home network SHALL have no password field. In step one, when the network name is unchanged, an empty password field SHALL keep the stored password.

#### Scenario: Reopening settings
- **WHEN** settings mode opens for a device with a stored password
- **THEN** step two shows only the network's name; if step one opens, the password field is empty with an "unchanged" hint; and no page source contains the password

#### Scenario: Save without retyping
- **WHEN** the grown-up changes only the bedtime and saves
- **THEN** the stored network and password are kept

### Requirement: Settings mode times out
Settings mode opened from the pet SHALL return to the pet without changes after 10 min with no activity: no setup page open and no touch. It SHALL also return at once when "Back to my pet" is tapped on the device. First-time setup SHALL NOT time out. This SHALL be the same on the home network and on the device's own network.

#### Scenario: Forgotten settings mode
- **WHEN** settings mode is opened and nobody opens the page or touches the screen for 10 min
- **THEN** the device restarts into the pet with the settings unchanged

#### Scenario: Slow typing is not cut off
- **WHEN** a grown-up keeps the setup page open and takes 15 min to fill it in
- **THEN** settings mode stays open and the Save works

### Requirement: Setup mode fits device memory
In setup mode the device SHALL keep at least 40 KB of free heap at every point: with the access point, the setup page and the setup screen all active, with the page served on the home network, and after switching between the two. No setup step SHALL fail for lack of memory.

#### Scenario: Busy phone
- **WHEN** a phone joins, opens the setup page, rescans networks and saves
- **THEN** the serial heap log stays at or above 40 KB free throughout

#### Scenario: Back and forth
- **WHEN** a grown-up goes from step one to step two, to "Lukt het niet?", back to the device's own network and saves there
- **THEN** every page opens, and the heap log stays at or above 40 KB free
