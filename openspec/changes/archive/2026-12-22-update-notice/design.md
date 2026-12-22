# Design

## Context

See `proposal.md` for the motivation. What shapes the approach:

- `syncTime()` (`src/main.cpp`) is the only place outside setup mode where Wi-Fi is on. It runs before LVGL is built, because the Wi-Fi driver needs about 55 KB of heap. The parts arena and the ball buffer are already allocated at that point.
- A lit boot shows a black screen while `syncTime()` runs. The nightly check (`DarkBoot::TimeCheck`) runs with nobody watching.
- `s_powerRec.lastCheckUtc` is written before the nightly restart, so a crash during the check cannot repeat it the same night.
- A phone on the setup network has no internet: every address lands on the device.
- App partition 0x3E0000 (4,063,232 bytes), firmware 3,212,448 bytes on 2026-12-20.

## Goals / Non-Goals

**Goals:** no added boot time, no lasting heap cost in the pet, and failure that looks exactly like "no news".

**Non-Goals:** over-the-air updates (two app slots do not fit in 4 MB with this firmware), signed releases, an update channel, telling the server anything.

## Decisions

### D1. Only at the nightly check
The request runs only when `s_darkBoot == DarkBoot::TimeCheck` and NTP has just synced, before `WiFi.disconnect`. Once a day is enough, and a lit boot gets no longer.
*Alternative:* every boot. Rejected: seconds of extra black screen for the child.

### D2. A static file, not the releases API
`version.txt` holds one line such as `1.2.0`. The maintainer edits it when the update page is ready, so publishing a release and announcing it stay separate. The body is tiny and needs no JSON.
*Alternative:* GitHub's releases API. Rejected: a large JSON answer, rate limits, and it announces at once.

### D3. Hosted on GitHub Pages from `site/`
`site/index.html` (what to do) and `site/version.txt` are published by a workflow on pushes to `main` that touch `site/`. Addresses: `https://benvanmierloo.github.io/imagibuddy/` and `.../version.txt`, both as constants in one header, `#ifndef`-guarded so a test build can point elsewhere. The account name is already public in the README's release link. The web updater later replaces `index.html` at the same address.
*Alternatives:* `raw.githubusercontent.com` (no page for the parent); serving `docs/` (would publish internal docs); an own domain (must be paid for as long as the device lives).

### D4. HTTPS without certificate checking
`setInsecure()`. The answer can only make a "newer version" line appear: it is parsed to three numbers, and the address shown is compiled in. A pinned root certificate would silently end the feature when it expires, on a device nobody updates.
*Alternative:* the core's certificate bundle. Rejected: more flash and the same ageing problem, to protect a number.

### D5. The rule lives in the core
`src/core/version.{h,cpp}`: `struct Version { uint16_t major, minor, patch; }`, a strict `parse` and `newer(a, b)`. `parse` accepts digits and two dots, at most 3 digits per part, then only trailing whitespace. Native tests cover it. `FW_VERSION` sits in the same header and is the one place to bump. A native test checks that it parses.

### D6. A small module, `src/io/update_check.{h,cpp}`
- `fetch()`: checks the heap first (below the threshold it logs and returns), then one GET with a generic `User-Agent`, no redirects, status 200 only, at most 32 bytes read. Limits: DNS 4 s, connect 5 s, TLS handshake 8 s, read 5 s and never past 18 s in total, so under 20 s. The name is looked up apart, with its own limit, because the TLS client's own lookup blocks for as long as lwIP retries (found during the apply). All objects are local, so everything is freed before LVGL starts.
- `available(Version&)`: the remembered version when it is newer than `FW_VERSION`.
- Storage: NVS namespace `update`, key `latest`, three `uint16_t` packed in one `uint64_t`. Written only when the value changes. Read once, on first use, so the pet and setup mode share it. `factoryReset()` erases the whole NVS partition, so it needs no extra code.

Serial lines use `[update]` and include free heap, largest block and the loop task's stack low-water mark. Those are the numbers the device check needs.

### D7. The heap threshold starts as a guess
The core's TLS client is expected to need roughly 40-50 KB, with one block of about 16 KB. `fetch()` starts with a guard of 50 KB free and a 20 KB largest block. The device check measures the real need, and the guard is then set from it. If the need does not fit, the branch is dropped, or the file moves to plain HTTP (which would need another host).

Measured on 2026-12-22 (the gift board, five requests to a GitHub host with the same certificate chain as GitHub Pages): 118.3 KB free and a 38.9 KB largest block before, at most 58.2 KB used (60.1 KB free at the lowest), 3.5 KB of the loop task's stack left, 0.46-0.71 s. The guard is now 80 KB free (the need plus about 20 KB for Wi-Fi) and a 20 KB largest block (one TLS record buffer is about 16.7 KB). The stack is enough: no own task.

### D8. The dot
A 10 px round child of the picker's gear, top right, not clickable, in an existing theme colour, created only when `available()` is true. The picker is rebuilt each time it opens, so no refresh is needed. The gear keeps its size: the bottom row is already 290 px wide.

### D9. The setup page
`/cfg.json` gets `"fw"`, and in settings mode with news also `"update"` and `"updateUrl"`. The page shows the version in a small footer and the news in a box above the form, NL and EN. The address is plain text with a note to open it on a computer later, because the phone is on the pet's network. The JSON `reserve` grows with it.

### D10. Test hooks
`-DUPDATE_CHECK_ANY_BOOT` runs the request on lit boots too, so a measurement takes a minute instead of a night. `-DUPDATE_FAKE_LATEST=\"9.9.9\"` makes `available()` report that version without network, for the dot and the page. Neither is in the gift build.

## Risks / Trade-offs

- [Not enough heap for TLS next to Wi-Fi] → guard in D7, measured first on the board, before a merge.
- [Loop task stack (8 KB) too small for the handshake] → the low-water mark is logged; if it is tight, run `fetch()` in its own short-lived task.
- [A crash inside the TLS code] → at night only and once per night (see Context); the pet boots dark again.
- [GitHub Pages address dies or moves] → the feature goes quiet, nothing breaks. The repo must keep its name.
- [A false "newer version" from someone on the network] → the parent visits our address and finds nothing new.
- [The parent never opens the picker or settings] → accepted. A message to the child would be worse.

## Migration Plan

1. Build everything on the `update-notice` branch.
2. Run the device checks when the board is available. Fail → delete the branch.
3. Pass → the maintainer switches on GitHub Pages (source: GitHub Actions), merges, checks both addresses, then releases 1.1.1 and flashes the gift.

`site/version.txt` starts at 1.1.1, so devices with this change stay quiet until it is raised.
