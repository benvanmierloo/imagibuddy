# Design

## Context

See `proposal.md` for the motivation. This change builds on `two-step-setup` (the phone has internet in step two) and `real-weather` (the country and town fields, the shared HTTPS request, the nightly time budget). What shapes the approach:

- `care::Schedule` holds 6 holiday ranges, filled from the settings blob. `care::inBreak` is the only rule that reads them.
- The settings blob (v2) has room for exactly those 6 ranges.
- OpenHolidays, tried on 2026-12-23: answers any web page (`Access-Control-Allow-Origin: *`), works over HTTP/1.0, and gives CSV with `Accept: text/csv`. The first five columns are id, start, end, type and name.

| Region | CSV | Remarks |
|---|---|---|
| Flemish Community | about 1 KB | 6 holidays through 2027 |
| French Community | under 1 KB | summer 2027 is one day, "Begin van de zomervakantie" |
| German-speaking Community | header only | nothing |
| Netherlands, Noord | 7.6 KB | one line of 1,253 characters |
| France, one region | about 1 KB | summer 2027 is one day, "End of lessons" |

- Of the 36 countries, 33 had school holidays for 2025-2026 and 16 have some from today through 2027. A 200 with no dates is therefore normal, not an error of ours.

## Goals / Non-Goals

**Goals:** nothing to type for most families, typed dates that always win, nothing lost on a failed night.

**Non-Goals:** public holidays, holiday names on the pet, a region list in the firmware, guessing dates the service does not have.

## Decisions

### D1. Two lists, one rule
Typed ranges stay where they are, in the settings blob. Found ranges get their own record. `src/core/holidays.{h,cpp}` (native-tested) merges them:
1. sort the found ranges and join those that overlap (Swiss and Portuguese answers repeat a holiday per town or school type);
2. drop every found range that overlaps a typed one;
3. the result is the typed ranges plus what is left.

`care::Schedule::breaks` grows from 6 to 22 (6 typed + 16 found), about 130 bytes more. `setup_rules::MAX_BREAKS`, now an alias of the care constant, becomes its own constant of 6: it sizes the saved settings record, whose layout must not change. `portal.cpp` uses that one. `settings::schedule()` does the merge once at boot; the nightly check restarts anyway, so a new list is used the same morning. The setup page's `cfg.json` keeps sending the typed ranges, now read from the stored values instead of the effective schedule.
*Alternative:* copy found dates into the typed fields. Rejected: nobody could tell them apart, so the first nightly refresh would overwrite a parent's correction or nothing at all.

### D2. The record
Namespace `setup`, key `hols`: magic, version, country (2 letters), kind (country, group or subdivision), code (at most 11 characters), count and 16 ranges. About 150 bytes, written only when it changed. Unknown content reads as no region. A factory reset erases it with the rest. Settings from earlier firmware have no such record and behave as before.

### D3. The device's request
`GET https://openholidaysapi.org/SchoolHolidays?countryIsoCode=BE&groupCode=BE-NL&validFrom=<today>&validTo=<today+400>&languageIsoCode=EN` with `Accept: text/csv`, through `io/https_get`, which gets a parameter for the header. The parser takes bytes as they arrive: the header must start with `Id,StartDate,EndDate`, then it reads columns 2 and 3 of each line and skips the rest, so a long line costs nothing. It follows quotes, so a line break inside a comment does not start a new line. Refused as a whole: a missing header, an impossible or reversed date, a single line of more than 120 days (checked before joining), more than 64 KB, or an answer that was cut off. More than 16 joined ranges: the first 16 are kept. No dates at all counts as "keep what we have".

Dates come from the synced clock. The order at night is time, weather, holidays, version. The time budget of real-weather D2 (35 s) is shared out: a request gets at most the time left divided by the requests still to come, and never more than 18 s. A normal one takes under a second.

Reading every night is more than the data needs, but it is one rule for everything, it needs no extra state, and it gives a failed night another chance the next day.

### D4. The page asks, the device checks
On step two, when the country changes, the page reads `/Countries` (once), `/Groups` and `/Subdivisions`, and builds the list:
- country not in the service → the "no school holidays for this country" text;
- groups exist, and there are no subdivisions or every top-level subdivision belongs to a group → the groups (Belgium, the Netherlands);
- else the top-level subdivisions (Germany, Austria, France, Switzerland);
- neither → the whole country (Luxembourg).

When a region is chosen, the page reads its holidays as JSON for the names in the page's language and shows them. `/save` gets the region and the ranges as plain dates; the device checks them with the same rules as D3. So the pet has the dates from the first day, and setup mode needs no HTTPS request of its own.

### D5. No guessing
The parent chooses the country, then the town, then the region if there is more than one. A first guess of the region from the town was worked out and dropped (the maintainer's decision, 2026-12-23): it needed a table for Belgium and name matching elsewhere, which can break when either service changes a name, to save one tap in a setup that is done once. The town and the region know nothing of each other.

### D6. How it looks
As in the mockup: the region select, "6 vakanties gevonden", one row per holiday with its dates. "Aanpassen" on a row turns it into two date fields with its dates filled in, and from then on it is a typed range. Typed rows are marked "zelf ingevuld" and have a way to clear them. "Nog een vakantie" adds an empty row, up to 6 typed ones.

"End of the summer isn't known yet" is a rule on the page: a found single day between 15 June and 20 July, and no found or typed range that covers 25 July of that year.

All names from the service go into the page as text, never as markup.

### D7. Test hooks
`-DHOLIDAYS_FETCH_ANY_BOOT` and a guarded service address, as for the weather. The existing debug key that sets a holiday around today stays.

## Risks / Trade-offs

- [The service changes its columns or ends] → the header check refuses the answer, and the known dates stay until they run out, about a year. After that the typed dates still work.
- [A family in the French Community does nothing about the summer] → the pet goes to school from 4 July until the service knows the end. The page says so at setup, and the nightly check picks the end up when it is added.
- [A parent skips the region] → the page says that holidays are only known once one is chosen; typed dates still work, and it can be chosen later.
- [A typed range slightly beside a found one does not overlap it] → both count; the pet stays home a few days too many, never too few.
- [Three requests in a row] → the peak heap is that of one; measured with the weather, checked again here.
- [ODbL] → the device keeps dates for the family's own use and publishes nothing; the credit is on the page, the README and the site.

## Migration Plan

1. Devices without a region behave as before; typed dates keep working.
2. Going back to older firmware is harmless: it ignores the new record and uses the typed dates.
