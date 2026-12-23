# Design

## Context

See `proposal.md` for the motivation. What shapes the approach:

- Wi-Fi runs only before LVGL is built, in `syncTime()` (`src/main.cpp`), or in setup mode. So there is no live weather: the grove plays a forecast.
- A lit boot shows a black screen while `syncTime()` runs. Only the 03:00 check (`DarkBoot::TimeCheck`) runs with nobody watching.
- One HTTPS request took at most 58.2 KB of the 118.3 KB free at that point (update-notice D7, on the board).
- The grove already has drops, flakes, blown leaves, a puddle, a snow pile, two clouds and doubled grass sway (`ui::setWeather`), fed by `weatherDue()`.
- At most 6 drifting particles live at once, for frame time.
- `today::pickScene` picks a visitor or weather per grove day. Four worlds have only four visitors.
- After `two-step-setup`, step two of the setup page runs on the home network, so the phone has internet. Browsers give a location only to HTTPS pages, so the phone still cannot supply a position.
- Both Open-Meteo services answer requests from any web page (`Access-Control-Allow-Origin: *`, checked on 2026-12-23).

## Goals / Non-Goals

**Goals:** nothing changes for a device without a home town (except the moon); no added boot time; no lasting heap cost worth naming; failure that looks like the device of today.

**Non-Goals:** school holidays (next change), live updates, a forecast at power-on, southern-hemisphere seasons or moon, a chart or number of the weather for the child, heavier rain than 6 drops.

## Decisions

### D1. Open-Meteo, as CSV with unix times
Forecast: `GET https://api.open-meteo.com/v1/forecast?latitude=51.1&longitude=3.7&hourly=weather_code,temperature_2m,wind_gusts_10m&forecast_hours=54&timeformat=unixtime&format=csv`. Tried on 2026-12-23: 1,409 bytes, one line per hour from the current one, no JSON parser needed. Unix times make the hours independent of time zone and summer time. 54 hours from 03:00 reach 09:00 two days later, so one failed night is covered and a second one runs out during the morning.
*Alternatives:* JSON (parallel arrays, a real parser); a file of our own made by a GitHub Action (keeps "same request from every device", but scheduled actions stop on a quiet repo, and this device must outlive our attention).

### D2. One shared HTTPS request
The request in `io/update_check.cpp` moves to `io/https_get.{h,cpp}`: address, limits, the longest body, and a byte sink. `update_check` and the forecast use it. Two things change on the way:
- The DNS answer is stored in statics on the assumption of one request per boot. With several, a late answer to the first could be taken for the second, so each lookup carries a sequence number and other answers are dropped.
- The caller passes the time left. `syncTime()` gives the online part after the join and NTP a shared budget of 35 s, at most 18 s per request and never more than the time left divided by the requests still to come, so join (10) + NTP (8) + requests (35) stays under the 60 s of the spec.

TLS stays without a certificate check (update-notice D4). The worst a forged answer can do is show the wrong weather. The heap guard stays per request.

### D3. The order at night
Time, weather, version. Weather goes first because a child sees it. The next change adds the school holidays in between.

### D4. The forecast rule lives in the core
`src/core/forecast.{h,cpp}`, hardware-free and native-tested:
- a line parser fed byte by byte: strict numbers, consecutive hours, at least 24 of them, else the whole answer is refused;
- `Forecast`: first hour (unix hours), count, the position it is for, and per hour a sky class, a windy bit and the temperature in whole degrees;
- `look(f, nowUtc, ...)`: cover, falling, puddle, pile, windy, rainbow and whether the hour is covered. main draws exactly that;
- `dayMax` over the local day's remaining hours, and `snowTomorrow` between wake time and bedtime.

WMO codes: 0-1 clear; 2 some clouds; 3, 45, 48 overcast; 51-67, 80-82, 95-99 rain; 71-77, 85-86 snow; anything else overcast. Windy = gusts of 45 km/h or more. The thresholds are constants in one place.

`dayMax` is computed at the first look of a grove day and kept in the record, so an evening restart does not turn a hot day into a mild one.

### D5. Two small records
- Namespace `setup`, key `place`: country, name, region, postcode and position. Separate from the settings blob, so its layout and upgrade path stay untouched. `settings::lat()/lon()` return the place when set, else the sky city.
- Namespace `weather`, key `fc`: the forecast. Written once a night. `look` refuses it when its position is not the place's.

Both have a magic and version; unknown content reads as none. A factory reset erases all of NVS, so it needs no extra code.

### D6. The setup page
A "Where do you live?" section after the name and birthday, only on the home network: a country select and a text field (at most 40 characters). The page carries only the ISO country codes (about 0.5 KB) and lets the phone name them in the page's language (`Intl.DisplayNames`; a phone without it shows English names for the listed European countries and codes for the rest). The country starts empty and the town field is disabled until one is chosen. Nothing is guessed from the phone's language, timezone or place: a parent picks a country once, and a guess is code that can be wrong. The privacy line and the credit sit under the field.

The page searches from 2 characters, 400 ms after the last key: `GET https://geocoding-api.open-meteo.com/v1/search?name=<text>&countryCode=<CC>&count=8&language=<nl|en>&format=json`. An answer to an older text is dropped. A match without a postcode is hidden when another one has the same name and region, since the service lists hamlets twice. For NL, "1012 AB" is searched as "1012". All answer text goes into the page as text, never as markup.

### D7. The phone hands over the place and the first forecast
Tapping a match also fetches the forecast of D1, with the same address and rounding as the device uses. `/save` gets `place` (country, name, region, postcode, latitude, longitude) and `fc`, the CSV as received. The device trusts neither: `src/core/place` checks ranges, lengths and UTF-8, and the CSV goes through the parser of D4, capped at 3 KB. A bad place is refused with an error on the field; a bad or missing forecast is dropped without a word, and the night reads one.

So the device needs no HTTPS request in setup mode, no JSON parser and no result screens. Its last screen shows "Klaar!" with the town and sun times when the font can draw the name (`core/font_range.h`), else only the sun times.

`/save` without `place` keeps what is stored (the full form on the own network); an empty one clears place and forecast.
*Alternative:* the device searches after Save and shows the result on its screen, as this change first had it. Rejected once the phone had internet: more code, a memory risk, and a typing mistake found only after saving.

### D8. Weather as its own layer
`weatherDue()` asks `forecast::look` first and falls back to today's record. The mapping to `ui::setWeather` stays; `ui::setSky(cover, rainbow)` is new, and the puddle and pile get their own call, because they now outlast the drops. All are change-only.

`today::look` gets a mask without wet and wind while a forecast covers now, and a visitor gap of two days instead of three. With four visitors, a gap of three would leave exactly one candidate: the same fixed round for ever. The saved record keeps its layout.

`decor` gets `holdSnow(bool)`: the season's flakes rest, the drifts along the horizon stay.

### D9. The grey sky is computed
`setSkyPhase` mixes the biome's sky and ground with one grey per light or dark phase, instead of new palettes for seven animals. The cloud bank is drawn in the sky layer, because it does not move and so adds no moving areas. The rainbow is drawn there too, six arcs behind everything. 

Starting values, from the approved mockup (`mix(a, b, n)` = n % of b, RGB565):

| What | Value |
|---|---|
| Sky by day | `mix(sky, 0x94D4, 62)` |
| Sky at dawn, dusk, night | `mix(sky, 0x2966, 40)` |
| Ground by day / otherwise | `mix(ground, 0x4A8A, 26)` / `mix(ground, 0x1082, 20)` |
| Cloud bank | 6 clouds at x = -18 + 62i, y = 30 + (7i mod 11), alternating light and dark |
| One bank cloud (centre offset, radii) | (14,9) 16x8; (34,6) 19x11; (54,9) 16x8; (34,14) 34x5 |
| Bank light / dark | `mix(sky, white, 45)`, at night 12 / `mix(sky, 0x632D, 18)` |
| Drifting clouds when overcast | `mix(sky, white, 55)`; hidden when clear |
| Rainbow | centre (178, 172), radii 136 - 5i, width 6, 180 to 360 degrees |
| Rainbow colours, outside in | 0xF2CB, 0xFCE8, 0xFEE8, 0x5E8C, 0x4D9D, 0x9BBA, each `mix(c, sky, 22)` |

### D10. The moon
`src/core/moon.{h,cpp}`: the phase from UTC and the mean lunar month. It is at most about half a day off, which cannot be seen on a disc of 33 pixels. The disc is drawn row by row: the whole disc in `mix(sky, 0xE73C, 14)`, then the lit part in 0xE73C. In a row of half width w, with k = cos(2 pi phase), the lit part runs from k*w to w while the moon grows and from -w to -k*w while it shrinks. The Grove's moon stands at (262, 56). Tried with all seven animals and every unlock: only a thought bubble covers it. `celestialPos` keeps the sun's arc; its moon half goes. The indoor windows draw the same shape at their 5 px radius.
*Alternative:* a short path at the top right. Rejected: nobody would notice it move, and every point on it has to be checked against every animal.

### D11. Weather thoughts
In `bubbleTick`, after wishes, plug and morning dream. Hat thoughts take every second turn of the idea or daydream. They are drawn with `gift::drawPiece` in the bubble, so they need no art. The snow cloud is one new 40 px picture (`tools/draw_ui_icons.py`) with the existing dream mark. "Once an evening" is kept in RAM: after a restart it may show once more. A tap does nothing, as with a daydream.

### D12. Test hooks
Developer flags, none in the gift build: `-DWEATHER_FAKE=\"CFORSW...\"` (one letter per hour from now: clear, few, overcast, rain, snow, windy), `-DWEATHER_FETCH_ANY_BOOT`, and the service addresses `#ifndef`-guarded like `UPDATE_URL`. The simulator gets `--cover`, `--rainbow`, `--puddle`, `--at HH:MM,YYYY-MM-DD`, and `--thought`, using the core rules.

## Risks / Trade-offs

- [Heap after two TLS connections in a row is more fragmented] → measured on the board in group 2, before anything else is built on it; the guard skips a request rather than risk a crash.
- [The free service changes or ends] → the random weather comes back by itself. A gifted device cannot be repaired from afar, so this is the accepted end state.
- [The forecast is wrong now and then] → accepted. Nothing in care depends on it.
- [Belgian weather: many grey days] → visitors now come every day, and the sun returns by the hour.
- [Coordinates leave the device] → only when a parent picks a town; rounded to 0.1 degree; no identifier; said on the page. The service keeps logs with coordinates for up to 90 days.
- [Postcodes are patchy: 10115 in Berlin and full British postcodes find nothing] → the page suggests the town's name, which worked in every country tried.
- [Two towns with the same name] → the parent picks from the matches, with province and postcode.
- [Rainbow or cloud bank costs frame time when clouds cross them] → measured on the board; the fallback is a rainbow of fewer arcs.

## Migration Plan

1. Existing devices keep their settings and have no place, so only the moon changes until a parent adds a town in settings.
2. Going back to older firmware is harmless: it ignores the two new records.
3. The README, site and setup page text change in the same release.
