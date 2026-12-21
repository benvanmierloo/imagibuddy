# Proposal

## Why

The pet is a gift that leaves the maintainer's desk for good. When a later version comes out, nobody in the family will know, because the device never hears about it. The check has to be on the device before it is given away: a pet without it can never learn about v1.2.

## What Changes

- The firmware gets a version number of its own (there is none today). This change makes it 1.1.1.
- During the nightly time check, while Wi-Fi is on anyway and the screen is dark, the device also reads one small public text file that holds the newest version number.
- When that number is higher than its own, the device remembers it and shows it to grown-ups only:
  - a small dot on the grown-ups button in the animal picker
  - a line in the grown-ups' settings page with the new version and the address that explains how to update
- The settings page always shows the installed version.
- A small public page and the version file are added to the repo, ready for GitHub Pages.
- If anything fails (no network, no memory, a strange answer), nothing changes and nothing is shown.
- The privacy rule "the time request is the only outside traffic" becomes "the time request and the version request". Neither carries personal data.

Out of scope: updating over the air, the web updater itself (planned for v1.2), keeping saves across versions, and any message aimed at the child.

## Capabilities

### New Capabilities
- `update-notice`: how the device learns that a newer version exists, and how it tells a grown-up without bothering the child

### Modified Capabilities
- `device-setup`: "One-shot Wi-Fi from stored settings" and "Settings stay on the device" allow the version request
- `power-saving`: "Nightly time check" also makes the version request

## Impact

- **Code:** a hardware-free version rule in `src/core/`, a small fetch and store module, `syncTime()` and the picker's gear in `src/main.cpp`, `src/setup/portal.*`.
- **Dependencies:** the Arduino core's HTTPS client. No new library. It adds flash (about 0.85 MB of the app partition is free today) and needs heap for a few seconds at night. The heap need is not measured yet.
- **Hosting:** GitHub Pages must be switched on for the repo. The address is compiled in and cannot be changed on a gifted device.
- **Verification:** the board is not available now. Everything is built on the `update-notice` branch, and the device checks decide whether it is merged.
