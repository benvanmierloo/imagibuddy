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
