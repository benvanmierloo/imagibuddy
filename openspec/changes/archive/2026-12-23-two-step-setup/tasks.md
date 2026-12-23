# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` and `bun compile` stay green after every group. Device checks are logged in `openspec/runs/<date>-two-step-setup/device-checks.md`. Before flashing the child's own board, back up its NVS and restore it afterwards.

## 1. Does it fit

- [x] 1.1 Board: a throwaway build that goes from the access point to the home Wi-Fi, serves the current page there, and goes back, five times in one boot (design D1). Log free heap, largest block and lowest free heap at each step. Verify: a phone or laptop loads the page each time, at least 40 KB stays free, and the largest block does not shrink from round to round; otherwise use the restart fallback of D1 and update the design.
- [x] 1.2 Board with an iPhone and an Android phone: note whether each goes back to the home Wi-Fi by itself after the access point closes, how long it takes, and whether the browser warns about the address. Verify: logged; the texts of the step-two screen fit what happened.
  - 2026-12-23: open, it needs both phones. Everything a computer on the home network can stand in for is checked (`device-checks.md`).
  - Closed 2026-12-23: an Android phone went back by itself, the second page open 13 s and 9 s after the join, no browser warning (`11`, `12`). No iPhone was at hand; the maintainer accepted that part untested.

## 2. The rules

- [x] 2.1 Add the phase choice to `src/core/setup_rules` (D1): stored network or not, join result, help, offline, change Wi-Fi. Verify: native tests for every row of the table and every button.
- [x] 2.2 Split `parseWifi` from `parseForm` (D4). Verify: the existing form tests pass in their new place; new ones for a Save without a network, an `ssid` sent to the home-network Save (ignored), and an unchanged password.
- [x] 2.3 Add the session code and the path match to `src/core/setup_rules`. Verify: native tests for the right code, a wrong one, a missing slash, a longer path and an empty path.

## 3. The two networks

- [x] 3.1 Give `src/setup/portal.*` its two modes, `/wifi`, `/rewifi`, the code in the path and the new `cfg.json` fields (D3, D4). Verify: with `curl` on the home network: no code gives an empty 404, `cfg.json` has no network list or password, `/wifi` and `/scan` do not exist.
  - Done 2026-12-23 (`02-home-page-curl.log`). One small addition: the right code without its last slash is redirected to the page, for an address typed by hand.
- [x] 3.2 Rework `src/setup/setup_mode.cpp` into the phases (D1, D2, D7), with the network saved after the join. Verify: serial log of first-time setup, settings mode with and without a reachable network, and a power cut in step two.
  - Done 2026-12-23: first-time setup with a power cut in step two (`03`), settings mode with a reachable (`02`) and an unreachable network (`04`).
- [x] 3.3 Describe the phases, the address code and the endpoints in `docs/architecture.md` (§12, and the setup lines in §3). Verify: no doc still says that the Wi-Fi check comes after Save.

## 4. The page

- [x] 4.1 Split `src/setup/portal.html` into the two steps and the full form (D5), in NL and EN, with the no-referrer line. Verify: in a desktop browser against stub `cfg.json` files: step one, step two first-time and settings, the full form, both languages; the typed fields survive the language switch.
  - Done 2026-12-23 in a headless Chrome at 390 px, 24 checks: step one, step two first-time and settings, the full form in both modes, both languages.
- [x] 4.2 Make the update address a link on the home network. Verify: with `UPDATE_FAKE_LATEST`, a link in step two and plain text on the pet's own network.
  - Done 2026-12-23: the board's own page in a headless Chrome (`08`); plain text on the own network against the stub.

## 5. The screens

- [x] 5.1 Add the step-two, help, "Vul de rest in" and "Klaar!" screens and their texts in `src/core/text.*` (D6). Verify: simulator or board pictures of each in NL and EN, with a 32-character network name that fits or is cut cleanly.
  - Done 2026-12-23 from pictures the board sent over serial, all in NL and EN. A 32-character name fits everywhere, except beside the code, where it ends in dots. "Continue without Wi-Fi" broke inside "Wi-Fi" on its button and is now "Go on without Wi-Fi".
- [x] 5.2 "Later" in both steps, and "Terug naar mijn huisdier" in settings mode. Verify: Later in step two gives a pet with a clock; Later in step one one without.
  - Done 2026-12-23: step one on an empty board, gift build (`09`), step two (`05`), back to the pet (`04`).

## 6. The whole flow on the board

- [x] 6.1 First-time setup with a real phone, start to egg, in NL and in EN. Verify: timed and logged, with the number of scans.
  - 2026-12-23: open, it needs a real phone. The same steps passed on the board with a computer as the phone (`03`, `05`).
  - Done 2026-12-23 with an Android phone: 1 min 38 s in Dutch, 1 min 54 s in English with a wrong password on the way (`11`, `12`). The number of scans was not written down.
- [x] 6.2 Wrong password then right, router off, no Wi-Fi at home, "Lukt het niet?" to the full form, and settings with a new router. Verify: each ends as the `device-setup` spec says.
  - 2026-12-23: open, it needs a real phone and the router. A wrong password, a network that can't be joined, "Lukt het niet?" and the full form passed on the board with a computer as the phone (`03`-`05`).
  - Closed 2026-12-23: a wrong password, then the right one, passed with a phone (`12`). Router off, no Wi-Fi at home, "Lukt het niet?" and a new router were not repeated with a phone; the maintainer accepted the checks with a computer (`03`-`05`).
- [x] 6.3 Idle: 5 min on the second code sleeps; 8 min with the page open does not, nor 7 min with the phone in another app; settings mode returns after 10 min. Verify: serial log.
  - Done 2026-12-23, 15 times faster by build flags (`06`, `07`).
- [x] 6.4 Update the setup text in `README.md` and `site/index.html` (NL and EN). Verify: both describe two scans.

## Workflow follow-up

- Archive the change and sync its specs, then apply `real-weather`.
