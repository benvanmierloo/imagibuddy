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

### Still open, for the maintainer (hands on the board) — all passed 2026-12-09

- [x] **Tap wake**: after `S` (or a BOOT short press once group 3 is in), a tap on the screen → reason 8, `woke from deep sleep (touch)`, language screen.
- [x] **Physical BOOT** wake (only the DTR-driven press was tested) → normal boot, `(boot)`.
  2026-12-09, by eye (no serial): in first-time setup a physical short BOOT press went dark, and a second press woke it straight into setup mode. A normal boot, not download mode.
- [x] **Pressure**: a finger on the screen, send `S` → `touch on release`. Keep holding 30 s: no wake. Lift → `woke from deep sleep (touch released)`.
- [x] **Dark room**: asleep, no backlight or LED glow.
- [x] **Setup network gone**: `S` with the portal up → `ImagiBuddy-xxxx` disappears from a phone's Wi-Fi list.

### 1.4 Current measurement — open, for the maintainer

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

### Still open, for the maintainer — all passed 2026-12-09
- [x] A tap wakes it after a BOOT or idle sleep (language screen).
- [x] A phone joined to the setup network, then `i`: no sleep for 3 min. After the phone leaves (Wi-Fi off), `idle 60 s: deep sleep` about 60 s later.
- [x] Pressure, with the touch-edge change: hold a finger on the language screen after `i`. About 60 s after the press starts → `deep sleep (idle): touch on release`. Lift → `woke from deep sleep (touch released)`.

## Group 4 — the pet goes dark on a short BOOT press (2026-12-09)

Build: DEBUG_KEYS (no `POWER_NO_SLEEP`), with the main checkout's `.env` (`SETUP_SKIP`). With no stored settings the seed wrote complete settings (`complete=1 seeded=1`) and booted the pet. The board already had no pet save at the start of this session (`no valid save (len 0) -> fresh`), so the panda starts as an egg.

`cap4-pet-boot.log` (`--reset --keys "45:v,80:C" --boot "25:0.3,35:1.0,48:0.3,58:0.3,66:4.0,76:0.3"`):
- A 0.3 s BOOT while lit → `[boot] short press: sleep`, `[power] dark (boot)`, `[save] write panda ...`, `backlight 0`; the light sleep follows (the next wake is `sleep#1`). The dark line comes before the save (the dark entry logs first); the task text had them the other way round.
- A 1.0 s BOOT from dark → `[power] wake boot ... sleep#1`, `lit in 101ms`. Nothing on the release: it **stays lit**.
- The `v` at 45 s did nothing (an egg can't play), so the 48 s BOOT was a plain short press → dark (boot) again. The 58 s BOOT woke it (`sleep#2`) and it stayed lit.
- A 4.0 s hold → `hint shown`, `released after 4031 ms`, `settings confirm`. No sleep.
- A 0.3 s BOOT with the settings confirm open → **no line** (`poll` drops Sleep while a grown-ups' screen is open). `C` → `settings confirm closed`.

`cap5-hatch.log` (`--reset --keys "12:W,30:8,36:H,42:v" --boot "48:0.3"`):
- `W` → the panda hatched and was named (`8`: Oreo). `H` → at home. `v` → catch round (`[play] mode 3`).
- A 0.3 s BOOT during the game → `[boot] short press: sleep`, `[play] catch closed by the boot stop: 0 not counted -> pts=0 best=0 (unchanged)`, `[play] mode 0`, `[power] dark (boot)`.

No crash signature.

### Still open, for the maintainer — all passed 2026-12-09
- [x] A tap wakes the pet after a BOOT dark, as usual.
- [x] The physical BOOT button (the captures drive IO0 through DTR).
  2026-12-09, by eye (no serial): in the pet a physical short BOOT press turned the screen off, and a second press lit it again.

## The shipped timings, and wakes into the pet (2026-12-09)

Build: DEBUG_KEYS + `.env` (seeded, complete). NVS untouched: only the RTC intents `U` / `G`. `cap6-real-timings.log` (`--reset --allow-reset --keys "15:U,350:G" --boot "335:1.0,368:0.3,380:1.0"`, 400 s):
- `U` → first-time setup (intent). No keys after that: `[setup] idle 2 min: backlight dimmed` (backlight 28), then `[setup] idle 300 s: deep sleep` from the dimmed screen, `deep sleep (idle): touch armed`. This is the real 2 then 5 min order, without the 60 s shortcut.
- A 1.0 s BOOT wake → reason 8, settings complete → **the pet** boots lit. No `[boot] short press` line anywhere in the log, and no dark.
- `G` → settings mode. A 0.3 s BOOT → `[setup] BOOT: deep sleep`, `deep sleep (boot): touch armed`. A 1.0 s BOOT wake → reason 8 → the pet, lit.

No crash signature. The `gift` env also compiles (`pio run -e gift`: Flash 75.8 %, RAM 18.7 %; `load_env.py: env:gift - no .env values used`).

### Also for the maintainer — all passed 2026-12-09
- [x] After any deep-sleep wake, the touchscreen still responds (pick a language on the language screen), and a tap still wakes the dark pet afterwards. GPIO36 was handed to the RTC for ext1. If touch is dead: `rtc_gpio_deinit(GPIO_NUM_36)` (and `GPIO_NUM_0`) next to the hold releases in `setup()`.
- [x] No backlight or LED flicker at a deep-sleep wake. The holds are released before the pins are driven; if there is a flicker, drive first, then release.
