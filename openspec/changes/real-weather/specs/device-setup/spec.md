# Spec Delta

## ADDED Requirements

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

## MODIFIED Requirements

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

### Requirement: One-shot Wi-Fi from stored settings
Outside setup mode, the device SHALL use Wi-Fi only once at each boot: it joins the stored network, syncs the time with the stored timezone, then turns Wi-Fi off. The nightly time-check restart is such a boot (it also makes the weather request, see `real-weather`, and the version request, see `update-notice`, before Wi-Fi goes off), and so is the clock retry: when a boot could not get the time, has no kept clock and a network is stored, a quiet restart tries again after 1 h, 2 h, 4 h and then every 8 h. Wi-Fi SHALL be used only at a power-up, the nightly time check and these retries. A failed sync after a restart SHALL keep the clock the device already had (see "Pet works when Wi-Fi fails later"). The setup access point, web server and DNS server SHALL never run outside setup mode.

#### Scenario: Normal boot
- **WHEN** the device boots with completed settings
- **THEN** it joins the stored network, sets local time with the stored timezone, and Wi-Fi is off before the pet appears

#### Scenario: Nightly time check
- **WHEN** the device restarts for its nightly time check
- **THEN** it joins the stored network, syncs the time, makes the weather request when a home town is known and the version request, and turns Wi-Fi off, with the screen dark throughout

#### Scenario: Nightly check without network
- **WHEN** the nightly time check cannot join the network
- **THEN** the device keeps its current clock and does not fall back to the clock-unknown rules

#### Scenario: No portal while playing
- **WHEN** the pet is running
- **THEN** no setup network is visible to nearby phones

### Requirement: Settings stay on the device
The child's name, birthdate and the Wi-Fi password SHALL be stored only on the device. They SHALL NOT be sent to any outside service. The device's only outside traffic SHALL be the time request at boot and in setup, the nightly version request (`update-notice`) and, only when a home town is set, the nightly weather request (`real-weather`). The setup page SHALL make outside requests only for the town field: the search, with the typed text, the country and the language, and the first forecast, with the rounded position. None of these SHALL carry a person's name, a birthdate, a password or a device identifier, or the address of the setup page.

#### Scenario: Normal day
- **WHEN** no home town is set and the device boots, syncs the time and runs
- **THEN** no request other than the time sync and the nightly version request leaves the device, and neither contains a name, birthdate or password

#### Scenario: Normal day with a home town
- **WHEN** a home town is set
- **THEN** the only extra request is the weather request, with a rounded position and nothing about the child

#### Scenario: Town field untouched
- **WHEN** a grown-up opens the setup page and leaves the town field alone
- **THEN** the phone sends nothing to an outside service because of the page
