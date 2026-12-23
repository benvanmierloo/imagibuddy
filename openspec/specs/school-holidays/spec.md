# school-holidays Specification

## Purpose

Keeps the pet home during the family's school holidays without anyone typing dates. Covers choosing the school region, finding, showing and refreshing its holidays, how typed dates win, and what happens when the service has none.

## Requirements

### Requirement: Choosing the school region
Once a country is chosen in step two of the setup page on the home network, the page SHALL look up which school regions the holiday service has for it. With more than one, it SHALL list them and the grown-up SHALL choose. With one or none, the page SHALL show the country's holidays without a question. The page SHALL NOT guess or preselect a region, from the town or anything else. The choice SHALL be optional and changeable, and the page SHALL show the current one when settings are opened again. Choosing another country SHALL clear it; choosing another town SHALL NOT.

#### Scenario: Belgium
- **WHEN** the grown-up chooses België
- **THEN** the page lists the Flemish, French and German-speaking Community with none selected, and shows the holidays once one is chosen

#### Scenario: One set of holidays
- **WHEN** the grown-up chooses Luxemburg
- **THEN** its holidays are shown at once, with no region to choose

#### Scenario: Region not chosen
- **WHEN** the grown-up chooses België, picks Gent as town, chooses no region and saves
- **THEN** the save works, the weather follows Gent, and only typed holidays count

#### Scenario: No town
- **WHEN** the grown-up leaves the town empty but chooses a country and a region
- **THEN** the holidays are found and kept, and the weather stays random

### Requirement: Showing what was found
Once a region is chosen, or the country has only one set, the page SHALL show the holidays from today to about 13 months ahead, with their names and dates, before anything is saved. It SHALL tell the difference between:
- found: the number of holidays and the list;
- none for this region or country: a message, the date fields, and that the device will look again every night;
- the service not reachable: a message, a way to try again, and the date fields.

When the service has only a single day at the start of the summer and no holiday in the middle of it, the page SHALL say that the end of the summer isn't known yet, and SHALL offer to fill it in.

#### Scenario: Flemish Community
- **WHEN** the region is the Flemish Community on 23 December 2026
- **THEN** the page lists Kerstvakantie 21 dec tot 3 jan, Krokusvakantie 8 feb tot 14 feb, and the ones after it

#### Scenario: End of summer missing
- **WHEN** the region is the French Community and the service only has 3 July as the start of the summer
- **THEN** the page says that the end isn't known yet, and the grown-up can type it

#### Scenario: Nothing for this region
- **WHEN** the region is the German-speaking Community and the service has no holidays for it
- **THEN** the page says none were found and shows the date fields, and a Save still works

#### Scenario: Country the service doesn't know
- **WHEN** the chosen country is not in the holiday service
- **THEN** the page says there are no school holidays for this country, and the weather and sun times still work

### Requirement: Found holidays are kept and refreshed
A Save SHALL store the region and the holidays the page found. At every nightly check that got the network time, a device with a region SHALL read the holidays again and keep the new list. A failed, damaged or empty answer SHALL leave the known list as it was. The list SHALL survive restarts and power loss. Choosing another region, or none, SHALL drop the old list. The device SHALL NOT read holidays at a power-up or a clock retry.

#### Scenario: Next school year
- **WHEN** the service adds the holidays of the next school year in March
- **THEN** after the next nightly check the pet stays home on those dates too, with nobody opening settings

#### Scenario: Service down for a week
- **WHEN** the holiday service does not answer for seven nights
- **THEN** the pet still stays home on the dates it knows

#### Scenario: First found later
- **WHEN** a region had no holidays at setup and the service adds them later
- **THEN** the pet uses them from the next nightly check on

#### Scenario: Moved to another region
- **WHEN** a grown-up changes the region and the page can't reach the service
- **THEN** the old region's dates are gone, and the next nightly check reads the new ones

### Requirement: Typed dates win
The grown-up SHALL be able to type up to 6 date ranges and to change a found holiday, which makes it a typed one. A typed range SHALL replace every found holiday it overlaps. Found holidays that no typed range overlaps SHALL keep counting and keep being refreshed. Clearing a typed range SHALL bring the found one back. Typed ranges SHALL never be changed or removed by the device.

#### Scenario: Shorter holiday
- **WHEN** the found holiday is 8 to 14 February and the grown-up changes it to 8 to 12 February
- **THEN** the pet goes to school again from 13 February, on school days, also after the next nightly check

#### Scenario: Extra day off
- **WHEN** the grown-up types 15 March, and no found holiday is near it
- **THEN** the pet stays home on 15 March and during all found holidays

#### Scenario: Filled-in summer
- **WHEN** only 3 July was found and the grown-up types 3 July to 27 August
- **THEN** the pet stays home from 3 July to 27 August

#### Scenario: Update with typed dates
- **WHEN** a device with typed holidays gets this firmware and no region is chosen
- **THEN** the typed holidays work exactly as before

### Requirement: Holidays without internet
The full form on the device's own network SHALL show the typed date fields, and SHALL show the dates found earlier as plain text. It SHALL NOT offer the region list. A Save there SHALL keep the region and the found dates.

#### Scenario: Full form on the own network
- **WHEN** a device with a region is changed through the full form on its own network
- **THEN** its region and found dates are still there after the Save

### Requirement: The holiday request reveals little
The holiday request, from the device or from the setup page, SHALL contain only the country, the region, the dates asked for and the language. It SHALL NOT contain the town, a name, a birthdate, a device identifier or the address of the setup page. The device SHALL use nothing but the dates from the answer. Names of holidays SHALL be shown only on the setup page.

#### Scenario: What the service sees
- **WHEN** two families with the same school region each have a device
- **THEN** both devices send the same request that night

#### Scenario: Strange answer
- **WHEN** the answer is a web page, an error or a list with impossible dates
- **THEN** it counts as a failed request, and nothing from it is used

### Requirement: Credit for the holiday data
The setup page, the README and the public site SHALL name OpenHolidays as the source of the school holidays and mention its licence. The README and the site SHALL link to it.

#### Scenario: Reading the credit
- **WHEN** a grown-up sees found holidays on the setup page
- **THEN** a small line names OpenHolidays as the source
