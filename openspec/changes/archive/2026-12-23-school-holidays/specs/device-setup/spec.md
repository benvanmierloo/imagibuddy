# Spec Delta

## MODIFIED Requirements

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
