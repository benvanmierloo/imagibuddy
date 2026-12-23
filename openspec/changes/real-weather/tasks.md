# Tasks

Apply `two-step-setup` first: group 3 builds on its step two.

Each numbered group is one story: build it, check it, then commit. `bun native` and `bun compile` stay green after every group. Device checks are logged in `openspec/runs/<date>-real-weather/device-checks.md`; the ones marked "board" can be batched. Before flashing the child's own board, back up its NVS and restore it afterwards.

## 1. The moon

- [x] 1.1 Add `src/core/moon.{h,cpp}` (design D10) and `test/test_moon`: new, half, full and half moon on 7, 15, 22 and 29 January 2027, growing before full and shrinking after, no jump over a year end. Verify: `bun native` passes.
- [x] 1.2 Draw the phase in `src/ui.cpp` at the fixed place, and in the windows of `src/ui/interiors.cpp`; drop the moon half of `celestialPos` and its tests. Verify: simulator shots of all seven animals at night with every unlock show the whole moon, and one indoor shot has the same shape.
- [x] 1.3 Add `--at` to the simulator and document it in `docs/development-guide.md`; add the moon to `docs/game-logic.md`. Verify: the documented command writes the expected shot.

## 2. The requests

- [x] 2.1 Move the request out of `src/io/update_check.cpp` into `src/io/https_get.{h,cpp}` with a time budget and numbered DNS lookups (D2). Verify: board, `UPDATE_CHECK_ANY_BOOT` gives the same version answer as before, and the four failure cases of update-notice 5.3 still end in time.
  - Done 2026-12-23: the same answer (`01`), and unreachable, 404, a web page and a server that never answers all end in time (`02`, `03`).
- [x] 2.2 Add `src/core/forecast.{h,cpp}` (D4) and `test/test_forecast`: the parser with a real answer cut into odd pieces, HTML, an empty answer, a gap in the hours, fewer than 24 hours, too long; every WMO code group; the edges of the covered time. Verify: `bun native` passes.
  - Decision: puddle and pile share one place in the grove, so the pile wins while both would lie there.
- [x] 2.3 Add `src/io/weather.{h,cpp}`: the forecast request with rounded position, and the saved record (D1, D5). Call it from `syncTime()` before the version request (D3), with the shared time budget. Add the flags of D12. Verify: by reading, no lit boot reaches it without `WEATHER_FETCH_ANY_BOOT`.
- [x] 2.4 Board: measure free heap, largest block, lowest free heap, stack left and time for weather and version in a row, five boots with a compiled-in position. Verify: logged, no skipped request, at least 20 KB free at the lowest; otherwise stop and revisit D2.
  - Done 2026-12-23: at least 62 KB free at the lowest, 2.3 KB of stack left, 0.4 to 4.4 s a request (`01`).
- [x] 2.5 Describe the request, the records and the order in `docs/architecture.md` (§3 "Power", §5) and the flags in `docs/development-guide.md`. Verify: no doc still says the version request is the only nightly one.

## 3. The home town in setup

- [x] 3.1 Add `src/core/place.{h,cpp}` and `test/test_place`: ranges, lengths, broken UTF-8, the rounding, the font check. Verify: `bun native` passes.
- [x] 3.2 Store the place (`src/io/settings.*`, D5) and let `lat()/lon()` use it; `/save` takes `place` and `fc` (D7); a changed or cleared town drops the old forecast. Verify: native tests of the form rules (absent, empty, bad, new, same), and a board log of each with `curl`.
  - Done 2026-12-23 on the board with `curl`: new, absent, same, bad and cleared (`04-town-saves.log`).
- [x] 3.3 Add the section to `src/setup/portal.html` (D6) in NL and EN, with the privacy line and the credit. Change the page's opening line, which says that everything stays on the device: only the name, date of birth and Wi-Fi password do. Verify: in a desktop browser against a stub `cfg.json` with the real service: Gent, 9000, Halle, Gnet, "1012 AB" in Nederland, 10115 in Duitsland, Leeds, Nairobi, a blocked service, and typed text without a pick; no country is selected at first, and another country clears the town; no request is made while the field is untouched.
  - Done 2026-12-23 in a headless Chrome against the real service. The two outside requests come from an empty sandboxed frame: the service sees no referrer and `Origin: null`, so not even the page's address on the home network, as the spec asks.
- [x] 3.4 Show the town and sun times on the "Klaar!" screen. Verify: pictures in NL and EN with a 40-character town, and one with a name the font can't draw.
  - Done 2026-12-23 from pictures the board sent (`05-closing-screen.log`). The closing screen now also follows a language that was just changed on the page.
- [x] 3.5 Board with a phone: set Gent and see the real weather that same boot; change only the town; clear it; save through the full form on the pet's own network. Verify: each ends as the specs say; logged, with the free heap at Save.
  - 2026-12-23, without a phone: a new town, only another town, clearing it, the free heap at Save (≥ 168 KB) and a Save without the field (what the own network's form sends) are checked on the board through the same requests (`04`). Still open: the same with a real phone, and seeing Gent's weather that same boot by eye.
  - Closed 2026-12-23: a town chosen in a first-time setup with an Android phone was stored with 54 hours of weather (`11-android-nl.log` of two-step-setup). Seeing it in the grove, changing and clearing the town, and the own network's form were not done with a phone; the maintainer accepted the checks without one.
- [x] 3.6 Update the setup part of `docs/architecture.md`. Verify: it names the `place` record and what the phone hands over.

## 4. The sky and the weather

- [x] 4.1 Add the grey sky, cloud bank and rainbow to `src/ui.cpp` (D9) with `--cover`, `--rainbow` and `--puddle` in the simulator. Verify: shots of all seven animals, overcast by day, at dusk and at night, and with a rainbow, with the values of D9.
- [x] 4.2 Let `weatherDue()` and the sky follow `forecast::look` (D8), with the puddle and pile outlasting the drops and `decor::holdSnow`. Verify: native tests of `look` for the puddle hour, the pile's day, rainbow by day and not by night, wind with and without rain; a board run with `WEATHER_FAKE` through every class.
  - Done 2026-12-23 with `WEATHER_FAKE="CFORRFSSOWCWR"`: a picture from the board for each of the 13 hours, looked at (`06-weather-walk.log`). The pet was at school, so its bubble is in the pictures; the pet in front of the sky was looked at in the simulator.
- [x] 4.3 Give `today::look` the visitors-only mask and the two-day gap while a forecast covers now. Verify: `test/test_today` with four visitors over 60 days: no visitor within two days, and more than one order occurs; the tests without a forecast are unchanged.
- [x] 4.4 Board: frame time with rain, with a rainbow while clouds cross, and overcast, against the build before this change. Verify: logged; none slower than the random rain day by more than 10 %.
  - Done 2026-12-23 (`07-frame-times.log`, `08-frame-times-before.log`), both with the pet at school: random rain before 18.7 ms, rain now 19.3 ms (+3 %), rainbow with clouds 13.5 ms, overcast 10 ms.
- [x] 4.5 Update "Every day" in `docs/game-logic.md`. Verify: it covers the hour table, the rainbow and the fallback.

## 5. Weather thoughts

- [x] 5.1 Draw the snow cloud picture (`tools/draw_ui_icons.py`, then `bun run icons:draw` and `bun run icons`). Verify: look at the icon sheet; it cannot be taken for a wish.
- [x] 5.2 Add the hat and snow thoughts to `bubbleTick` (D11), with the choice as a native-tested rule. Verify: tests for not owned, already worn, 5 and 25 degrees, the two hours before bedtime, once an evening, and a wish that comes first.
  - The choice is `forecast::thought` with two tests; that a wish comes first is the order in `bubbleTick`, seen on the board on 2026-12-23 (`09-weather-thoughts.log`): snow cloud once, then beanie and idea in turns, then a food wish ahead of both.
- [x] 5.3 Add `--thought` to the simulator and the thoughts to `docs/game-logic.md`. Verify: three shots: a beanie, a sun hat and the snow cloud, each whole inside the bubble.

## 6. What the family reads

- [x] 6.1 Change the privacy text and add the credit in `README.md` and `site/index.html` (NL and EN). Check whether the place search needs its own credit (GeoNames) and add it if so. Verify: no text still says that no request tells anything about the family; the links work.
  - Open-Meteo asks for a link beside the data and for a GeoNames credit on the place search (its licence and geocoding pages, read on 2026-12-23). Both are in the README, on the site and on the setup page.
- [x] 6.2 Add a rain and a rainbow shot to `tools/sim/readme-shots.sh`. Verify: look at every regenerated PNG.
  - Also a snow and a beanie shot. All 38 looked at on 2026-12-23.

## 7. The whole thing on the board

- [x] 7.1 A real nightly check with `TIME_CHECK_MIN` moved close: screen dark, time, weather and version in one go, back to sleep. Verify: the serial log, with Wi-Fi off within 60 s.
- [x] 7.2 The weather service unreachable at night: the kept forecast stays, the version is still read. Then a forecast that has run out: the random weather is back. Verify: logged.
- [x] 7.3 Free heap in the running pet against the build before this change. Verify: logged, under 2 KB difference.
- [x] 7.4 Update a board that was set up with the current release: settings and pets kept, the random weather until a town is added. Verify: logged.

## Workflow follow-up

- Archive the change and sync its specs.
- Then apply `school-holidays`.
