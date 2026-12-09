# setup-deep-sleep — device checks

Board: the dev CYD (ESP32-32E), USB on `/dev/cu.usbserial-1140`. Raw logs sit next to this file.

## Group 1 — deep sleep in setup mode (2026-12-09)

Build: branch `setup-deep-sleep`, `PLATFORMIO_BUILD_FLAGS=-DDEBUG_KEYS`, no `.env` (no seed). At the start the board already had no stored settings (`[setup] settings: none`), so it booted into first-time setup on the language screen.

### 1.3 Spike (automated part)

`cap1-spike.log` (`--keys "12:U,28:X,48:S,85:S" --boot "65:0.3" --allow-reset`):
- `S` on the language screen → `[setup] deep sleep (debug): touch armed`, then silence (asleep).
- A 0.3 s BOOT (`--boot`, IO0 low through DTR) → `rst:0x5 (DEEPSLEEP_RESET)`, `[power] boot: reset reason 8`, `[setup] woke from deep sleep (boot)`, first-time setup again. **A normal boot, not download mode**: the design's strapping-pin risk did not happen, and BOOT stays a deep-sleep wake source.
- No phantom `[boot]` hint in the ~20 s awake after the wake (GPIO0 is back to a normal input).
- A second `S` sleeps again.

`cap2-portal-sleep.log` (`--boot "2:0.3,55:1.0" --keys "14:N,16:n,40:S"`):
- BOOT wake → language screen; `N`, `n` → scan, `AP ImagiBuddy-XXXX ... up`, web server, join screen.
- `S` with the portal up (server + DNS + AP) → `deep sleep (debug): touch armed`. No crash on the server/AP teardown.
- A 1.0 s BOOT wake → reason 8, `woke from deep sleep (boot)`, `[boot] BOOT button (GPIO0) level at start: LOW (held?)`. No hint followed, and the screen stayed on for 25 s.

No crash signature in either capture.

### Still open, for Ben (hands on the board)

- [ ] **Tap wake**: after `S` (or a BOOT short press once group 3 is in), a tap on the screen → reason 8, `woke from deep sleep (touch)`, language screen.
- [ ] **Physical BOOT** wake (only the DTR-driven press was tested) → normal boot, `(boot)`.
- [ ] **Pressure**: a finger on the screen, send `S` → `touch on release`. Keep holding 30 s: no wake. Lift → `woke from deep sleep (touch released)`.
- [ ] **Dark room**: asleep, no backlight or LED glow.
- [ ] **Setup network gone**: `S` with the portal up → `ImagiBuddy-xxxx` disappears from a phone's Wi-Fi list.

### 1.4 Current measurement — open, for Ben

Needs a meter: Method A (multimeter in series with the cell lead, USB unplugged, cell full) or Method B (USB-C power meter, cell unplugged). Note three numbers: setup mode lit, setup mode dimmed, deep sleep. Days on 1200 mAh = 1200 / mA / 24. Decision: ≤ 2 mA fine; 2–3 mA charge full right before wrapping; > 3 mA unplug the cell before wrapping and look for the draw (CS lines 15/33 float in deep sleep; they are not held).

| State | Current | Method | Days on 1200 mAh |
|---|---|---|---|
| Setup mode, lit | | | |
| Setup mode, dimmed | | | |
| Deep sleep | | | |

Decision:

## Group 3 — setup sleeps by itself and on BOOT (2026-12-09)

Build: DEBUG_KEYS, no `.env`, first-time setup (no settings). `cap3-idle-boot.log` (`--reset --keys "8:i" --boot "70:1.0,85:0.3,95:4.5,110:4.0" --allow-reset`):
- `i` → `settings timeout 60 s, setup sleep 60 s`; then `[setup] idle 60 s: deep sleep`, `deep sleep (idle): touch armed`. That is 60 s after the boot (the last activity), before the 2 min dim.
- A 1.0 s BOOT wake → `woke from deep sleep (boot)`, `level at start: LOW (held?)`. Nothing on its release: it **stays awake** (the waking press is marked).
- A 0.3 s BOOT on the lit screen → `[setup] BOOT: deep sleep`, `deep sleep (boot): touch armed`.
- A 4.5 s BOOT wake → `hint shown`, `released after 4137 ms`, `settings: already in setup mode`. A marked press keeps its holds and does not sleep.
- A 4.0 s hold on the lit screen → `hint shown`, `released after 4019 ms`, `settings: already in setup mode`. Nothing else.

No crash signature.

Changed during apply: in setup mode a touch is activity only when it starts, not on every read while held. Without this, pressure resting on the screen in a box kept setup awake (every touch read called `activity()`). Recorded in design D4.

### Still open, for Ben
- [ ] A tap wakes it after a BOOT or idle sleep (language screen).
- [ ] A phone joined to the setup network, then `i`: no sleep for 3 min. After the phone leaves (Wi-Fi off), `idle 60 s: deep sleep` about 60 s later.
- [ ] Pressure, with the touch-edge change: hold a finger on the language screen after `i`. About 60 s after the press starts → `deep sleep (idle): touch on release`. Lift → `woke from deep sleep (touch released)`.
