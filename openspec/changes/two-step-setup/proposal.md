# Proposal

## Why

The setup page asks everything while the phone is on the pet's own network, where the phone has no internet. A wrong Wi-Fi password only shows up after the whole form is filled in, and nothing on the page can be looked up. The next two changes (`real-weather`, `school-holidays`) need a town search and a holiday list on that page.

## What Changes

- Setup gets two steps. On the pet's own network the page asks only for the home Wi-Fi. The pet joins it at once and shows a second QR code. The phone goes back to the home Wi-Fi, scans the code and gets the rest of the page there, with internet.
- A wrong Wi-Fi password shows up before anything else is typed.
- Changing settings later takes one scan: the pet joins the known Wi-Fi by itself, and the phone stays on its own network.
- When the phone cannot reach the pet at home, a "Lukt het niet?" button leads to the full form on the pet's own network, as today.
- A home without Wi-Fi can fill in the full form too, instead of only "Later".
- The page on the home network opens only with a one-time code that is part of the QR code and the shown address. The Wi-Fi password is only ever sent over the pet's own network.
- "Later" after the Wi-Fi was joined keeps that Wi-Fi, so the pet has a clock.

Out of scope: the town, the weather and the holiday lookups themselves, a phone app, Bluetooth, a name such as `imagibuddy.local`, encryption on the home network, and new fields on the page.

## Capabilities

### New Capabilities

None.

### Modified Capabilities
- `device-setup`: the setup page in two steps, the Wi-Fi check before the rest, the private page on the home network, the way out without it, and what "Later" and an abandoned setup keep
- `power-saving`: an open setup page on the home network keeps first-time setup awake
- `update-notice`: the update address becomes a link when the phone has internet

## Impact

- **Code:** `src/setup/setup_mode.cpp`, `src/setup/portal.{h,cpp}`, `src/setup/portal.html`, the form rules in `src/core/setup_rules.*`, texts in `src/core/text.*`. The pet itself does not change.
- **Saved data:** the settings record keeps its layout.
- **Order:** this change comes before `real-weather` and `school-holidays`, which build on it.
- **Risk:** the web server has never run on the home network with the screen library loaded. That is measured first.
- **Mockup:** the clickable setup flow, agreed on 2026-12-23.
