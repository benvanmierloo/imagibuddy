# device-setup Specification

## Purpose

Gets the device ready for a family with a phone: the child's name and birthday, the home Wi-Fi, timezone, language and school and bedtime schedule. It keeps these settings changeable by a grown-up later, private to the device, and readable by the rest of the firmware.

## Requirements

### Requirement: First boot opens setup mode
When the device has no completed settings, it SHALL boot into setup mode instead of the pet. No pet, egg or care timer SHALL run in setup mode. Setup mode SHALL be a separate boot path: the pet starts only after a restart.

#### Scenario: Brand-new device
- **WHEN** the device is powered on for the first time, or after a factory reset
- **THEN** the setup screen is shown, and no pet or egg is drawn

#### Scenario: Completed settings
- **WHEN** the device boots with completed settings and no request to open settings
- **THEN** it boots straight into the pet, as it does today

### Requirement: Language is chosen first
The first setup screen SHALL ask for the language, with two choices: Nederlands and English. Nederlands SHALL be preselected. Every following setup screen and the setup page SHALL use the chosen language.

#### Scenario: Default language
- **WHEN** the grown-up taps Next on the language screen without changing the choice
- **THEN** the instructions and the setup page are in Dutch

#### Scenario: English chosen
- **WHEN** the grown-up taps English
- **THEN** the instructions on the screen and the setup page are in English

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

### Requirement: Setup page opens on the phone
A phone on the setup network SHALL be led to the setup page. The phone's sign-in notice SHALL open it, and any web address SHALL lead to it. Once a phone has joined, the screen SHALL switch to the page's address and a QR code for it.

#### Scenario: Sign-in notice
- **WHEN** a phone joins the setup network and shows its "sign in to network" notice
- **THEN** tapping the notice opens the setup page

#### Scenario: Notice does not appear
- **WHEN** no notice appears and the grown-up scans the second QR code or types the shown address
- **THEN** the setup page opens

### Requirement: Setup page works without internet
The setup page SHALL be served entirely by the device. It SHALL need no internet connection, outside files or app install.

#### Scenario: Phone has no mobile data
- **WHEN** a phone with mobile data off opens the setup page
- **THEN** the whole page loads and works

### Requirement: Setup page fields
The setup page SHALL ask in two steps. Step one SHALL ask only for the home Wi-Fi network and password, and SHALL offer to go on without Wi-Fi. Step two SHALL ask for the child's name and birthdate, the timezone and the language, and SHALL show the joined network with a way to choose another. An optional section SHALL hold the school schedule, bedtime and wake time, pre-filled with the current values or the compiled defaults. The school holidays SHALL have their own section below it, also optional, with the current dates filled in. The full form on the device's own network SHALL have all the fields of step two.

#### Scenario: Optional section untouched
- **WHEN** the grown-up fills in only the required fields and saves
- **THEN** the school and bedtime schedule stay at the compiled defaults (Mon–Fri 08:30–15:30, bedtime 20:00, wake 07:00)

#### Scenario: Schedule changed
- **WHEN** the grown-up sets school to 08:15–15:45 on every school day and bedtime to 20:30, and saves
- **THEN** after the restart, school mode and bedtime follow the new times

#### Scenario: No Wi-Fi at home
- **WHEN** the grown-up chooses to go on without Wi-Fi in step one, fills in the form and saves
- **THEN** the pet starts without a clock, and it knows the child's name and birthday

### Requirement: School schedule per weekday on the setup page
The setup page's school schedule SHALL show one row per weekday, Monday to Sunday. Each row SHALL have a choice of whether that day is a school day, plus that day's school start and end time. The times of a day that is not a school day SHALL be shown as not in use.

#### Scenario: Different times per day
- **WHEN** the grown-up sets Wednesday to 08:30–12:00 and Friday to 08:30–15:00, leaves the other school days at 08:30–15:30, and saves
- **THEN** after the restart, the pet is at school until 12:00 on Wednesday, until 15:00 on Friday and until 15:30 on the other school days

#### Scenario: Page shows each day's times
- **WHEN** the grown-up opens Settings after saving Wednesday as 08:30–12:00
- **THEN** the Wednesday row shows 08:30 and 12:00, and the other rows show their own times

### Requirement: Bilingual setup page
The setup page SHALL be available in Dutch and English. It SHALL open in the language chosen on the device, and a switch on the page SHALL change its language without losing what is typed. The language saved SHALL be the one selected on the page.

#### Scenario: Switch while typing
- **WHEN** the grown-up has typed a name and switches the page from Nederlands to English
- **THEN** the labels change to English, and the typed name stays

### Requirement: Child's name accepts Dutch letters
The child's name SHALL accept letters including the accented Latin letters used in Dutch and French (for example ë é è ï ö ü), plus spaces, hyphens and apostrophes. It SHALL be 1 to 12 characters long and stored as UTF-8. Other characters SHALL be refused with a message.

#### Scenario: Name with diaeresis
- **WHEN** the name "Chloë" is saved
- **THEN** it is stored and read back as "Chloë"

#### Scenario: Emoji refused
- **WHEN** a name containing an emoji is entered
- **THEN** the page refuses it and asks for letters only, and nothing is saved

### Requirement: Invalid input never breaks the device
The device SHALL check every value it receives. A missing or invalid required field SHALL be refused on the page with a message. An invalid optional schedule value SHALL fall back to its compiled default. A school day's start and end time SHALL be checked as a pair per day: an invalid pair SHALL fall back to the compiled school times for that day only.

#### Scenario: Impossible birthdate
- **WHEN** the device receives the birthdate 31 February
- **THEN** it refuses the save and the page asks for a valid date

#### Scenario: School ends before it starts
- **WHEN** Tuesday's school end time is earlier than its start time, and Wednesday's times are 08:30–12:00
- **THEN** the compiled school times are used on Tuesday, and Wednesday keeps 08:30–12:00

### Requirement: Home Wi-Fi from a scan list
Step one of the setup page SHALL list the Wi-Fi networks the device found, strongest first. It SHALL also allow typing a network name for a hidden network. For a new or changed network, an empty password SHALL be accepted only for an open network.

#### Scenario: Pick from the list
- **WHEN** the grown-up picks their network from the list and types its password
- **THEN** that network and password are tried, and saved once they work

#### Scenario: Hidden network
- **WHEN** the home network is hidden and the grown-up types its name
- **THEN** the typed name is used to join, and saved once it works

### Requirement: Timezone taken from the phone
The timezone, including its summer-time rule, SHALL be taken automatically from the phone's browser for any zone, with no list to choose from. When detection fails, Europe/Brussels SHALL be used. A small advanced field SHALL let a grown-up see and override the detected rule.

#### Scenario: Belgian phone
- **WHEN** the phone's timezone is Europe/Brussels
- **THEN** after setup the device shows local Belgian time, including summer time

#### Scenario: Zone far away
- **WHEN** the phone's timezone is America/Chicago
- **THEN** after setup the device shows Chicago local time, including its summer time

#### Scenario: Detection fails
- **WHEN** the browser reports no usable timezone
- **THEN** Europe/Brussels is used, and the advanced field shows it

### Requirement: Sky follows the home region
The sky's sunrise and sunset SHALL be computed for the home town when one was found. Without one, they SHALL be computed for a city matching the detected timezone when it is a common European zone, and otherwise for Brussels. No location permission SHALL be asked from the phone.

#### Scenario: Home town
- **WHEN** the home town is Oostende
- **THEN** sunrise and sunset follow Oostende

#### Scenario: Amsterdam phone
- **WHEN** no home town is set and the phone's timezone is Europe/Amsterdam
- **THEN** sunrise and sunset follow Amsterdam

#### Scenario: Zone without a city
- **WHEN** no home town is set and the phone's timezone has no city in the device's list
- **THEN** the local time follows that zone, and sunrise and sunset follow Brussels

### Requirement: The egg appears right after setup
When first-time setup completes, the first normal boot SHALL be the pet's first start. On a device with no pet save, the active animal SHALL be shown as its egg.

#### Scenario: Gift moment
- **WHEN** a parent completes setup on a factory-fresh device
- **THEN** the device restarts and the egg appears, with the clock set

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

### Requirement: One-shot Wi-Fi from stored settings
Outside setup mode, the device SHALL use Wi-Fi only once at each boot: it joins the stored network, syncs the time with the stored timezone, then turns Wi-Fi off. The nightly time-check restart is such a boot (it also makes the weather request, see `real-weather`, the holiday request, see `school-holidays`, and the version request, see `update-notice`, before Wi-Fi goes off), and so is the clock retry: when a boot could not get the time, has no kept clock and a network is stored, a quiet restart tries again after 1 h, 2 h, 4 h and then every 8 h. Wi-Fi SHALL be used only at a power-up, the nightly time check and these retries. A failed sync after a restart SHALL keep the clock the device already had (see "Pet works when Wi-Fi fails later"). The setup access point, web server and DNS server SHALL never run outside setup mode.

#### Scenario: Normal boot
- **WHEN** the device boots with completed settings
- **THEN** it joins the stored network, sets local time with the stored timezone, and Wi-Fi is off before the pet appears

#### Scenario: Nightly time check
- **WHEN** the device restarts for its nightly time check
- **THEN** it joins the stored network, syncs the time, makes the weather request when a home town is known, the holiday request when a school region is known and the version request, and turns Wi-Fi off, with the screen dark throughout

#### Scenario: Nightly check without network
- **WHEN** the nightly time check cannot join the network
- **THEN** the device keeps its current clock and does not fall back to the clock-unknown rules

#### Scenario: No portal while playing
- **WHEN** the pet is running
- **THEN** no setup network is visible to nearby phones

### Requirement: Pet works when Wi-Fi fails later
If the boot join or time sync fails after setup is complete, the pet SHALL start normally under the clock-unknown rules, unless the device kept a clock across a restart (the nightly time check, a settings restart or a crash) that this device synced before and that is still plausible: that clock SHALL stay in use. A power-up has no kept clock. The failure SHALL NOT reopen setup or show an error to the child.

#### Scenario: Router off
- **WHEN** the home router is off at boot
- **THEN** the pet starts within the usual boot time with no clock, and no setup or error screen appears

#### Scenario: Router off at the nightly check
- **WHEN** the home router is off during the nightly time-check restart
- **THEN** the device keeps the clock it had, and school and night keep working

#### Scenario: Router off after a restart
- **WHEN** the device restarts after a crash or from settings while the home router is off
- **THEN** it keeps the clock it had before the restart, and school and night keep working

### Requirement: Grown-ups' settings button
The species picker SHALL show a small grown-ups button. Only a hold of 3 s on it SHALL open a confirm screen. Confirming SHALL restart the device into setup mode with every field pre-filled, except the Wi-Fi password, which stays unchanged unless retyped. Cancel SHALL return to the picker.

#### Scenario: Child taps it
- **WHEN** the child taps the grown-ups button briefly
- **THEN** nothing happens

#### Scenario: Parent opens settings
- **WHEN** a grown-up holds the button for 3 s and confirms
- **THEN** the device restarts into setup mode with the current name, birthdate, network, timezone, language and schedule shown

### Requirement: BOOT button opens settings
While the firmware runs, holding the board's BOOT button for 3 s SHALL show a hint. Releasing it before 10 s SHALL open the same settings confirm screen as the picker button. This SHALL work on any screen, including while the egg keeps the picker closed. A press released before the hint SHALL NOT open anything; it puts the device to sleep (`power-saving`, "A short BOOT press puts the device to sleep").

#### Scenario: Settings while the egg is shown
- **WHEN** the egg is shown and a grown-up holds BOOT for 4 s and releases it
- **THEN** the settings confirm screen appears

#### Scenario: Short press
- **WHEN** BOOT is pressed for less than 3 s while the screen is on
- **THEN** no settings screen opens, and the device goes to sleep

### Requirement: BOOT button factory reset
While the firmware runs, holding BOOT for 10 s SHALL open an "Alles wissen?" / "Erase everything?" screen. Erasing SHALL need a second deliberate step, holding a big erase button for 3 s. A Cancel button and 30 s without a touch SHALL cancel. It SHALL NOT need a phone.

#### Scenario: Phone-less reset
- **WHEN** a grown-up holds BOOT for 10 s, then holds the erase button for 3 s
- **THEN** the device erases everything and restarts into the language screen

#### Scenario: Walked away
- **WHEN** the erase screen is shown and nobody touches it for 30 s
- **THEN** it closes and nothing is erased

#### Scenario: Erase button tapped
- **WHEN** the erase button is only tapped
- **THEN** nothing is erased

### Requirement: Changing the home Wi-Fi
The settings page SHALL offer to choose another Wi-Fi, before any other field. Choosing it SHALL take the device back to step one on its own network. The new network SHALL replace the old one once it was joined, or when the grown-up continues without Wi-Fi and saves. When settings mode cannot join the stored network, the screen SHALL offer the same two choices as a failed check.

#### Scenario: New router
- **WHEN** the family's network changes and a grown-up opens settings
- **THEN** the screen says the old network can't be reached, "Fix Wi-Fi" leads to step one, and after the new one is joined every later boot syncs the time on it

#### Scenario: Changed their mind
- **WHEN** a grown-up chooses another Wi-Fi and then taps "Back to my pet" in step one
- **THEN** the old network is kept

### Requirement: Settings mode times out
Settings mode opened from the pet SHALL return to the pet without changes after 10 min with no activity: no setup page open and no touch. It SHALL also return at once when "Back to my pet" is tapped on the device. First-time setup SHALL NOT time out. This SHALL be the same on the home network and on the device's own network.

#### Scenario: Forgotten settings mode
- **WHEN** settings mode is opened and nobody opens the page or touches the screen for 10 min
- **THEN** the device restarts into the pet with the settings unchanged

#### Scenario: Slow typing is not cut off
- **WHEN** a grown-up keeps the setup page open and takes 15 min to fill it in
- **THEN** settings mode stays open and the Save works

### Requirement: Settings restart cleanly into the pet
Leaving settings mode SHALL always be a restart into the pet. The pet's care state SHALL be restored as saved before settings opened. Time spent in settings mode SHALL count like time switched off, under the normal boot catch-up.

#### Scenario: Pet after a settings change
- **WHEN** a grown-up changes bedtime in settings and the device restarts
- **THEN** the same animal is shown with the needs it had before settings opened

### Requirement: School holidays
The grown-up SHALL be able to enter school-holiday date ranges, and the device SHALL also use the holidays found for the school region (`school-holidays`). On a date inside a typed range, or inside a found holiday that no typed range replaces, school mode SHALL be off all day. On all other dates, the school days and times apply.

#### Scenario: Christmas break
- **WHEN** a holiday range is 20 December to 4 January, and it is Monday 22 December at 10:00
- **THEN** the pet is at home, not at school

#### Scenario: Back to school
- **WHEN** it is Monday 5 January at 10:00 in the same setup
- **THEN** school mode applies

#### Scenario: Found holiday
- **WHEN** nothing was typed, the Flemish Community is chosen, and it is Wednesday 10 February 2027 at 10:00
- **THEN** the pet is at home, not at school

### Requirement: Holiday mode sends the pet to grandma's
In settings mode, a one-shot "holiday mode" option SHALL be offered. When saved with it ticked, every hatched animal SHALL be at grandma's on the next boot, exactly as if each had gone there by itself, and the option SHALL clear. The child SHALL bring each animal home with the house action, after swapping to it.

#### Scenario: Family trip
- **WHEN** the parent saves settings with holiday mode ticked before a trip
- **THEN** the device restarts with every hatched animal at grandma's and their needs frozen

#### Scenario: Coming home
- **WHEN** the child taps the house after the trip
- **THEN** the pet comes home under the normal call-home rules, with nothing lost, and the other animals stay at grandma's until each is called home

#### Scenario: Egg not yet hatched
- **WHEN** holiday mode is saved while the active pet is still an egg and the panda is hatched
- **THEN** the panda goes to grandma's, the egg is unchanged, and the option clears

#### Scenario: Nothing hatched
- **WHEN** holiday mode is saved while no animal has hatched yet
- **THEN** the option has no effect and clears

### Requirement: Settings override the compiled defaults
The care schedule SHALL use the stored school days, each weekday's school times, bedtime and wake time when present. Each value that is missing or invalid SHALL fall back to its compiled default, and each weekday's school times SHALL fall back on their own. With no settings at all, behaviour SHALL be identical to the compiled defaults.

#### Scenario: Stored bedtime
- **WHEN** the stored bedtime is 20:30
- **THEN** the pet's night and the tuck-in grace start at 20:30, not 20:00

#### Scenario: No settings
- **WHEN** setup was postponed with Later
- **THEN** the compiled school and bedtime defaults apply

### Requirement: Saved settings survive the per-day schedule update
Settings saved by firmware that had one school window for all days SHALL still be read after the update. Nothing SHALL be lost and setup SHALL NOT open again. The single saved start and end time SHALL apply to every weekday. The school days, bedtime, wake time, holidays, Wi-Fi, name, birthday, timezone and language SHALL stay as they were.

#### Scenario: Update on a set-up device
- **WHEN** a device saved with school Mon–Fri 08:15–15:45 gets the new firmware
- **THEN** it boots straight to the pet with its Wi-Fi and name, school is 08:15–15:45 on every school day, and Settings shows 08:15–15:45 on every row

#### Scenario: Change one day after the update
- **WHEN** after the update the grown-up sets only Wednesday to 08:15–12:00 in Settings and saves
- **THEN** Wednesday is 08:15–12:00 and the other school days stay 08:15–15:45

### Requirement: Settings are readable by other features
The firmware SHALL offer read-only access to the child's name, the birthday, the language and the schedule. The name SHALL read as empty when not set. The birthday SHALL read as "no birthday" (month 0) when not set, falling back to the compiled birthday setting.

#### Scenario: Name not set
- **WHEN** setup was postponed
- **THEN** the child's name reads as empty, and the birthday reads as the compiled birthday, or none

#### Scenario: Name set
- **WHEN** setup saved the name "Chloë" and the birthdate 21 June 2015
- **THEN** the name reads "Chloë" and the birthday reads as month 6, day 21

### Requirement: Greetings and birthday use the child's name
Once this change lands, the birthday decoration SHALL use the stored birthday. Greetings and the birthday banner SHALL include the child's name when it is set ("Fijne verjaardag, Chloë!"), and leave it out when it is empty ("Fijne verjaardag!").

#### Scenario: The birthday
- **WHEN** the stored birthday is today, and the child's name is Chloë
- **THEN** the birthday decoration shows, and its banner includes "Chloë"

#### Scenario: No name
- **WHEN** the child's name is empty and a greeting is shown
- **THEN** the greeting is shown without a name and without a stray comma

### Requirement: Language setting
The stored language SHALL override the compiled default language for all pet text from the next boot. With no stored language, the compiled default language (Dutch) SHALL be used. The language SHALL be changeable in settings mode.

#### Scenario: Switch to English later
- **WHEN** a grown-up changes the language to English in settings
- **THEN** after the restart, the pet's text is in English

### Requirement: Factory reset
A factory reset SHALL be offered on the setup page in settings mode, behind a typed confirm, and through the BOOT button hold. It SHALL erase all saved data: settings, Wi-Fi credentials, and every pet-related namespace and key (care, life stages, play and grove). Then the device SHALL restart into first-time setup, and every animal SHALL start again as its own egg.

#### Scenario: Before gifting
- **WHEN** the parent confirms a factory reset on the settings page
- **THEN** the device restarts into the language screen, and after setup every animal is an egg again, with no play or grove progress kept

#### Scenario: Reset cancelled
- **WHEN** the reset confirm is cancelled
- **THEN** nothing is erased

### Requirement: Settings stay on the device
The child's name, birthdate and the Wi-Fi password SHALL be stored only on the device. They SHALL NOT be sent to any outside service. The device's only outside traffic SHALL be the time request at boot and in setup, the nightly version request (`update-notice`), the nightly weather request when a home town is set (`real-weather`), and the nightly holiday request when a school region is set (`school-holidays`). The setup page SHALL make outside requests only for the town field (the search, with the typed text, the country and the language, and the first forecast, with the rounded position) and for the school holidays (the regions of the chosen country, and the holidays of the chosen region). None of these SHALL carry a person's name, a birthdate, a password or a device identifier, or the address of the setup page.

#### Scenario: Normal day
- **WHEN** no home town and no school region are set and the device boots, syncs the time and runs
- **THEN** no request other than the time sync and the nightly version request leaves the device, and neither contains a name, birthdate or password

#### Scenario: Normal day with a home town
- **WHEN** a home town and a school region are set
- **THEN** the only extra requests are the weather request, with a rounded position, and the holiday request, with the region, and neither says anything about the child

#### Scenario: Town field untouched
- **WHEN** a grown-up opens the setup page and chooses no country
- **THEN** the phone sends nothing to an outside service because of the page, unless a school region was already stored: then the page asks the holiday service for that country's regions and the holidays of the stored region

### Requirement: Stored Wi-Fi password is never shown
The stored Wi-Fi password SHALL never be sent to the setup page or shown on the screen. A page on the home network SHALL have no password field. In step one, when the network name is unchanged, an empty password field SHALL keep the stored password.

#### Scenario: Reopening settings
- **WHEN** settings mode opens for a device with a stored password
- **THEN** step two shows only the network's name; if step one opens, the password field is empty with an "unchanged" hint; and no page source contains the password

#### Scenario: Save without retyping
- **WHEN** the grown-up changes only the bedtime and saves
- **THEN** the stored network and password are kept

### Requirement: Settings are separate from the pet save
Settings SHALL be stored apart from the pet save, with their own version. A pet save upgrade or reset SHALL NOT change the settings, and a settings upgrade SHALL NOT change any pet's save.

#### Scenario: Pet save reset
- **WHEN** any pet-related save (care, life stages, play or grove) is reset to a fresh state, for example when a developer resets to the egg
- **THEN** the name, birthday, Wi-Fi, timezone, language and schedule are unchanged

### Requirement: No developer data in the gift build
A developer build MAY pre-fill or skip setup from developer-only values. The gift build SHALL contain no developer Wi-Fi credentials, and a factory reset on it SHALL always lead to first-time setup.

#### Scenario: Gift build after reset
- **WHEN** the gift build is flashed and a factory reset is done
- **THEN** the device opens first-time setup with empty fields and the default language

### Requirement: Setup mode fits device memory
In setup mode the device SHALL keep at least 40 KB of free heap at every point: with the access point, the setup page and the setup screen all active, with the page served on the home network, and after switching between the two. No setup step SHALL fail for lack of memory.

#### Scenario: Busy phone
- **WHEN** a phone joins, opens the setup page, rescans networks and saves
- **THEN** the serial heap log stays at or above 40 KB free throughout

#### Scenario: Back and forth
- **WHEN** a grown-up goes from step one to step two, to "Lukt het niet?", back to the device's own network and saves there
- **THEN** every page opens, and the heap log stays at or above 40 KB free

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

### Requirement: Optional home town
Step two of the setup page on the home network SHALL offer an optional home town: a country and a town name or postcode. The country SHALL be chosen first, from a list of every country, named in the page's language. It SHALL start empty: the page SHALL NOT guess it. The town field SHALL be usable once a country is chosen, and choosing another country SHALL clear the town. The page SHALL say what the town is for (weather and sun times). An empty town SHALL be accepted, and SHALL leave weather and sun times as they are without this feature. No location permission SHALL be asked from the phone. The town in use SHALL be shown when settings are opened again.

#### Scenario: Left empty
- **WHEN** the grown-up leaves the town empty and saves
- **THEN** setup finishes, no weather request is ever made, and the random weather shows

#### Scenario: Country first
- **WHEN** the page opens on a device without a home town
- **THEN** no country is selected, and the town field can't be used until one is

#### Scenario: Far away
- **WHEN** a family in Kenya picks Kenia and Nairobi
- **THEN** the grove follows the weather in Nairobi

#### Scenario: Town removed later
- **WHEN** a grown-up clears the town in settings and saves
- **THEN** the stored position and forecast are erased, and the random weather is back

### Requirement: The page searches the town
The page SHALL search while the grown-up types, and SHALL show up to 5 matches with their postcode, when known, and their province or region. Only a match that was tapped SHALL count as the home town. It SHALL then show the town with today's sunrise and sunset. The search SHALL run from the phone: the device SHALL make no town search itself, in or outside setup mode.
- Nothing found: the page SHALL say so with the text as typed. For a postcode it SHALL suggest the town's name instead.
- Search not reachable: the page SHALL say so and offer to try again.
- Save with typed text but no match picked: the page SHALL ask to pick one or to clear the field, and SHALL NOT save.

A Dutch postcode with its letters SHALL be searched by its digits.

#### Scenario: Postcode
- **WHEN** the country is België and the grown-up types 9000 and taps "Gent 9000, Oost-Vlaanderen"
- **THEN** the page shows Gent with today's sun times, and a Save stores Gent

#### Scenario: Two towns with one name
- **WHEN** the country is België and the grown-up types Halle
- **THEN** Halle in Vlaams-Brabant and Halle in Antwerpen are both offered

#### Scenario: Typing mistake
- **WHEN** the grown-up types Gnet
- **THEN** the page says that no place was found for "Gnet", before anything is saved

#### Scenario: Postcode the service doesn't know
- **WHEN** the country is Duitsland and the grown-up types 10115
- **THEN** the page says nothing was found and suggests typing the town's name

#### Scenario: Search is down
- **WHEN** the search does not answer
- **THEN** the grown-up can try again or clear the field, and the rest of the page still saves

### Requirement: No town choice without internet
On the device's own network the full form SHALL NOT offer the town search. It SHALL say that the town can be added later in the settings, and a Save there SHALL keep a town that was already set.

#### Scenario: Setup without internet
- **WHEN** a grown-up fills in the full form on the device's own network
- **THEN** there is no town field, and a short text says where to add it later

#### Scenario: Town already known
- **WHEN** a device with Gent as home town is changed through the full form on its own network
- **THEN** Gent and its forecast are kept
