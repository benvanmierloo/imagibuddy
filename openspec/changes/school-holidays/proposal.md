# Proposal

## Why

The pet stays home on school holidays only if a parent has typed the dates, and types them again every year. On a gifted device that will be forgotten, and then the pet goes to school in the middle of the Christmas holidays.

## What Changes

- When a parent chooses the country in step two of the setup page, the page looks up its school holidays. If the country has more than one set, such as the three communities in Belgium, the parent chooses which one. The page guesses nothing. It shows the holidays it found right away.
- The pet keeps those dates and reads them again every night, in the same 03:00 Wi-Fi moment as the time, weather and version. The next school year comes in by itself.
- Typed dates keep working and always win: a typed holiday replaces a found one that it overlaps. The rest keeps updating.
- When a country or region has no holidays in the service, the page says so and shows the date fields. The pet looks again every night.
- When the service knows only the start of the summer, as for the French Community in 2027, the page says the end is missing.
- A failed night keeps the known dates.
- The setup page, README and site credit OpenHolidays.

Out of scope: public holidays and a school's own days off (type them), a message to the child or parent about holidays, different schools for different animals, and a region list without internet.

## Capabilities

### New Capabilities
- `school-holidays`: choosing a school region, finding and keeping its holidays, how found and typed dates work together, and what happens when nothing is found

### Modified Capabilities
- `device-setup`: school holidays come from typed and found dates, and the holiday request may leave the device
- `power-saving`: the nightly check also reads the holidays

## Impact

- **Code:** hardware-free rules in `src/core/` (the date list, the merge), a small module in `src/io/`, `syncTime()`, the setup page. `care::Schedule` holds more date ranges.
- **Outside service:** OpenHolidays (`openholidaysapi.org`): no key, 36 countries, data under the ODbL licence with a credit.
- **Resources:** one more HTTPS request a night, after the others have closed. The largest answer seen for one region is 7.6 KB, read as it arrives. A saved record of about 150 bytes.
- **Order:** after `two-step-setup` (the phone has internet) and `real-weather` (the country and town, the shared request, the nightly time budget).
- **Mockup:** the holiday block in the clickable setup flow, agreed on 2026-12-23.
