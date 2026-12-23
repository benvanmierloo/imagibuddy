# Tasks

Apply `two-step-setup` and `real-weather` first. Each numbered group is one story: build it, check it, then commit. `bun native` and `bun compile` stay green after every group. Device checks are logged in `openspec/runs/<date>-school-holidays/device-checks.md`. Before flashing the child's own board, back up its NVS and restore it afterwards.

## 1. The rules

- [x] 1.1 Add `src/core/holidays.{h,cpp}` with the merge (design D1) and `test/test_holidays`: no typed, no found, a shorter typed one, a typed one over two found ones, a typed one beside a found one, overlapping found ones (also when joined they pass 120 days), neighbours that only touch, more than 16. Verify: `bun native` passes.
- [x] 1.2 Add the CSV parser (D3). Verify: native tests with the real answers of the five regions in the design cut into odd pieces, HTML, a header only, a cut-off line, 31 February, a reversed range, a 1,253-character line, over 64 KB.
- [x] 1.3 Grow `care::Schedule::breaks`, give the saved record its own constant of 6 (D1), and let `settings::schedule()` merge; `cfg.json` sends the stored typed ranges. Verify: the size of the saved settings record is unchanged, the existing care and setup tests pass, and a new one has the pet home on a found day and at school the day after.
  - The record itself sits in `io/settings` beside the town's, as both are written by the setup page's Save; `io/holidays` has the request.
- [x] 1.4 Update the school line in `docs/game-logic.md`. Verify: it names found and typed holidays and who wins.

## 2. The nightly request

- [x] 2.1 Add the record and the request in `src/io/holidays.{h,cpp}` (D2, D3), the `Accept` header in `io/https_get`, and the shared-out time budget. Call it from `syncTime()` between weather and version. Verify: by reading, no lit boot reaches it without the test flag.
  - The schedule is read before the requests, so a changed list reads it once more (`loadSchedule()`); the design counted on the restart for that.
- [x] 2.2 Board: three requests in a row, five boots, with the Netherlands (the largest answer). Verify: free heap, largest block, lowest free heap, stack left and time are logged; none is skipped; at least 20 KB stays free.
- [x] 2.3 Board, failures: the address dead, a 404, HTML, a header only, a server that never answers for all three requests. Verify: the known dates stay each time, and Wi-Fi is off within 60 s.
- [x] 2.4 Describe the record, the order and the budget in `docs/architecture.md` (§3 "Power", §5) and the flag in `docs/development-guide.md`. Verify: the record table lists `hols`.

## 3. The setup page

- [x] 3.1 Add the region list to `src/setup/portal.html` (D4, D5), in NL and EN. Verify: in a desktop browser with the real service: België, Nederland, Duitsland, Frankrijk and Zwitserland list their regions with none selected; Luxemburg shows its holidays at once; Kenia says there are none; a stored region stays when the town changes and goes when the country changes.
  - A device with a town but no stored region asks the service nothing when the page opens: it shows a button, "Schoolvakanties zoeken" (the spec allows a request only for a chosen country or a stored region).
- [x] 3.2 Show, correct and add holidays (D6), with the credit line. Verify: found, none, service blocked, the French Community's missing summer end, a changed row and back, six typed rows, both languages.
- [x] 3.3 Let `/save` take the region and the found dates, checked as in D3; the full form keeps them and shows the dates as text. Verify: native tests of the form rules (absent, empty, bad, new region), and `curl` against the board.
- [x] 3.4 Update the setup part of `docs/architecture.md`. Verify: it says what the phone asks and what it hands over.

## 4. The whole thing

- [x] 4.1 Board with a phone: set up with Gent, then move the clock or the ranges so that today is a found holiday, then the day after it. Verify: the pet is home, then at school; logged.
  - 2026-12-23, without a phone: home on a found holiday and at school the day after are checked on the board, with the region saved through the page's own request (`08`). Still open: the same from a setup with a real phone.
  - Closed 2026-12-23: a school region chosen in a first-time setup with an Android phone was stored with 6 holidays (`11-android-nl.log` of two-step-setup). Home and at school was not repeated from that setup; the maintainer accepted the check without a phone (`08`).
- [x] 4.2 A real nightly check with `TIME_CHECK_MIN` moved close: screen dark, all four steps, back to sleep. Verify: serial log, and an unchanged list is not written again.
- [x] 4.3 Update a board with typed dates from the current release. Verify: the typed dates work as before with no region chosen.
- [x] 4.4 Add the credit and the new privacy line to `README.md` and `site/index.html` (NL and EN). Verify: the links work, and the text says what goes to which service.

## Workflow follow-up

- Archive the change and sync its specs.
- Release the three changes together, so the README and site text match the firmware.
