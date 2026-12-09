# Design

## Context

See proposal.md for why.

- **Setup mode** (`src/setup/setup_mode.cpp`) is a separate boot path that never returns. It brings Wi-Fi up in STA mode for an async scan before LVGL, shows the language screen (first time only), then `openPortal()` starts the AP, DNS and web server. Its loop pumps the servers, `housekeeping()` and LVGL every 5 ms, with no sleep of any kind. `housekeeping()` dims the backlight to 28 after 2 min (`DIM_AFTER_MS`), and returns settings mode (not first-time) to the pet after 10 min (`s_idleLimit`). Activity today is only a touch (`touchRead`) or a BOOT press. Page requests do not count, despite the settings-mode spec's wording. That gap is left as it is (Non-Goals).
- **The BOOT button** (`src/setup/grownups.cpp`) is shared by the pet and setup mode. It debounces GPIO0 for 50 ms and feeds the pure rule `setup_rules::bootHoldStep` (core, tested in `test_setup`). That rule reports `Hint` at 3 s, `Erase` at 10 s, and `Settings` or `Cancel` on release. A release before 3 s returns `None`, which is the free slot this change uses.
- **The pet's dark state** (`src/main.cpp`, power-saving D5/D6) is ESP32 *light* sleep at the loop top (`powerDarkPoint`). GPIO36 (touch PENIRQ) and GPIO0 (BOOT) wake it on a low level. A BOOT wake is classified `DarkWake::Boot`, and `grownups::poll` then sees the press as a fresh hold. The battery empty stop (battery-awareness D6) already forces Dark from a lit screen in two loop tops. `BattStop::Close` cancels whatever is open (`setMode(Normal)` with no game result, `powerCancelModals`, swallow the finger). Then `s_idle.startDark()` goes dark, and the normal dark entry saves and sleeps.
- **Pins at boot** (`setup()` in main): backlight GPIO21 low, RGB LED 22/16/17 high (off, common anode), GPIO4 `AUDIO_EN` high (amp off). The board has no power switch; the cell is a protected 1200 mAh LiPo with the onboard TP4054 charger.

## Goals / Non-Goals

**Goals:**
- A wrapped device in first-time setup draws as little as the board allows for about 16 days.
- One BOOT gesture, "short press = sleep now", that means the same thing in the pet and in setup mode.
- The new rules (the short release, the waking press, the setup idle decision) live in the hardware-free core and are covered by `bun native`.

**Non-Goals:**
- Deep sleep for the pet. The pet keeps its light sleep, timers, schedule wakes and RAM state (power-saving D5).
- Changing settings mode's 10 min return to the pet, or making page requests count as activity there.
- A battery reading or "charge me" screen in setup mode.
- Hardware changes (a switch, a cut-off).

## Decisions

**D1: First-time setup uses ESP32 deep sleep, and the wake is a fresh boot.**
- Setup mode keeps no state worth keeping: nothing is stored before Save. So a deep-sleep wake simply reboots, and the boot gate sends it to first-time setup again (settings not complete) or to the pet.
- Deep sleep is the lowest draw the chip has (RTC only, about 10 µA for the chip; the board's own draw is the unknown, see Risks).
- *Alternative:* light sleep, as the pet does. Rejected: the chip keeps RAM and much more powered (around 1 mA). The loop would also need to resume the portal, which buys nothing in a box.
- *Alternative:* turn everything off but stay awake with a long `delay`. Rejected: the CPU still draws tens of mA.

**D2: Shutdown order before `esp_deep_sleep_start()`** (one function, `deepSleep(why)` in setup_mode, never returns):
1. Stop the web server and DNS server, take the AP down (`softAPdisconnect(true)`), then `WiFi.mode(WIFI_OFF)`.
2. Backlight 0 through the hook. Panel `DISPOFF` + `SLPIN` through a new `setupmode::Hooks` entry for `display::sleep`. invariant 4 keeps panel commands in `render/display`.
3. Hold the outputs at their off level through deep sleep: GPIO21 low; 22/16/17 high; GPIO4 high. Use `gpio_hold_en` on each, plus `gpio_deep_sleep_hold_en()`. The next boot's `setup()` releases the holds (`gpio_deep_sleep_hold_dis()` and `gpio_hold_dis` on each) before driving the pins.
4. Arm the wake sources (D3), log one line `[setup] deep sleep (<why>): touch <armed|on release>`, `Serial.flush()`, then sleep.

**D3: Wake on BOOT through ext0, and on touch through ext1, which follows the touch level at entry.**
- On the classic ESP32, ext1 can only wake on "all low" or "any high". So BOOT (GPIO0, an RTC GPIO) uses **ext0, level low**, with `rtc_gpio_pullup_en(GPIO0)`, because the digital pull-up is off in deep sleep. Touch (GPIO36, PENIRQ, pulled up inside the XPT2046) uses **ext1 on its own pin**.
- If GPIO36 reads high at entry (no pressure): ext1 `ALL_LOW` on GPIO36, so a tap wakes it.
- If GPIO36 reads low at entry (something presses the screen): ext1 `ANY_HIGH` on GPIO36. It sleeps through the pressure and wakes once it goes. That boot sleeps again after 5 min with the screen free, so from then on a tap wakes it. This avoids a wake-reboot-sleep loop in a squashed box.
- *Alternative:* skip the touch wake while pressed, so only BOOT wakes. Rejected: on Christmas morning a tap on the screen must work without a grown-up finding BOOT.

**D4: The setup idle decision is a pure core function.**
- `setup_rules::setupIdle(now, lastActivity, lastPhone, busy, firstTime)` returns `Awake`, `Dim` or `Sleep`. It lives next to `bootHoldStep` and is tested in `test_setup`.
- `Dim` comes 2 min after `lastActivity`, as today.
- `Sleep` comes 5 min after the later of `lastActivity` and `lastPhone`, and only for first-time setup and only when not `busy`.
- `lastPhone` is refreshed by `pollStations()` every 500 ms while `softAPgetStationNum() > 0`. A joined phone keeps the device awake without undimming the screen or touching settings mode's timeout.
- `busy` = the Wi-Fi check is running (`Phase::Checking`) or a save is pending (`s_saveAt`). The Failed screen is not busy: the values are already stored, and a wake reopens setup pre-filled (`device-setup`, "Abandoned setup harms nothing").
- The timings are `SETUP_DIM_MS` (2 min) and `SETUP_SLEEP_MS` (5 min) in `setup_rules.h`. `SETUP_SLEEP_MS` can be overridden with `-D`, like `SETTINGS_IDLE_MS`. The DEBUG_KEYS `i` key also sets the setup sleep to 60 s for serial checks.
- The language screen loop and the portal loop both run `housekeeping()`, so both can sleep.
- A touch counts as activity when it starts, not on every read while it is held (found during apply). Otherwise pressure resting on the screen in a box would keep first-time setup awake until the cell was flat. Now it sleeps 5 min after the press starts, armed for the release (D3).

**D5: `bootHoldStep` reports a short release as `BootAct::Sleep`, except for a waking press.**
- A release before `BOOT_HINT_MS` with no hint now returns `Sleep` instead of `None`. The 3 s and 10 s holds are unchanged.
- `BootHold` gets a `wake` flag, set by `setup_rules::bootHoldMarkWake(h, now)`. It applies to the press that is down now, or to one that starts within `BOOT_WAKE_GRACE_MS` (150 ms, covering the 50 ms debounce). A press flagged `wake` returns `None` on a short release, but still gives `Hint`, `Settings` and `Erase` as usual (power-saving: "the holds keep working"). The flag is cleared at that press's release. If no press starts within the grace, the flag is dropped, so a stray mark cannot eat a later short press.
- **Where it is marked:**
  - `grownups::markWakePress()` is called in main on `DarkWake::Boot`, right after `darkSleep()` classifies the wake and before the empty-battery early return. So the press that showed "charge me" cannot re-sleep either.
  - `grownups::begin()` marks it when GPIO0 is already low at start. That covers a BOOT deep-sleep wake in setup mode and any boot with BOOT held.
- **No action while a grown-ups' screen is open.** `grownups::poll` turns `Sleep` into nothing while the settings confirm or the erase screen is open. Otherwise it calls `Hooks::sleep`.
  - `Hooks::sleep` is a new entry; `nullptr` means log only.
  - Setup mode passes a function that calls `deepSleep("boot")` unless busy (D4).
  - The pet passes `sleepFromBoot()` (D6).

**D6: The pet's "sleep now" reuses the empty stop's two-step path.**
- `sleepFromBoot()` latches a request. It is applied at the next lit loop top, as the empty stop is, because `grownups::poll` runs mid-loop and LVGL may be mid-pass.
- The latch is a new value in that state machine: `BattStop` is renamed `DarkStop` and gets a `why` (empty / boot). Step 1, Close, is shared: cancel the game with no result, bath, bedtime, the picker and the naming keypad, and swallow the finger. Step 2 forces Dark with `s_idle.startDark()`. The boot stop never sets `s_chargeMeDue`.
- From there the normal dark entry runs unchanged: charge care, refresh flags, save, backlight 0, panel sleep, light sleep. A wake is a normal tap or BOOT wake.
- An open naming keypad reopens later through its usual `s_nameHeld` path. A pending lighting edge found during the dark entry lights the screen as usual (`lightForEdge`). That is acceptable: it is the schedule doing its job.
- *Alternative:* `s_idle.skip()` until Dark. Rejected: it walks through Dozing and Dimmed edges and does not close open modes.

**D7: Logging.** Setup mode logs `[setup] idle N s: deep sleep` and `[setup] BOOT: deep sleep`, then the D2 line. The pet logs `[boot] short press: sleep` and `[power] dark (boot)`. Every boot already logs its reset reason; a deep-sleep wake shows reason 8 (`ESP_RST_DEEPSLEEP`) and is logged as `[setup] woke from deep sleep (touch|boot|touch released)` using `esp_sleep_get_wakeup_cause()` / `esp_sleep_get_ext1_wakeup_status()`.

## Risks / Trade-offs

- **[The board may draw too much in deep sleep]** The ESP32 itself draws µA, but the CYD's regulator, the panel, the touch chip, the charger and the battery divider (21 µA) all stay powered. If the regulator alone draws a few mA, 16 days is out of reach (budget: 1200 mAh ÷ 384 h ≈ 3.1 mA average). → Measure it first (tasks, group 1) before building the rest. Pass ≤ 2 mA. Between 2 and 3 mA, charge full right before wrapping. Above 3 mA, the firmware can't save it: unplug the cell before wrapping, and the change still helps everyday use.
- **[BOOT held during a deep-sleep wake could select download mode]** GPIO0 is a strapping pin. The ESP32 latches strapping pins at power-on and EN reset, and a deep-sleep wake should not re-sample them, but this board has not been tested. → A spike task presses BOOT to wake from deep sleep and checks the log shows a normal boot (reason 8). If it lands in download mode, BOOT is dropped as a deep-sleep wake source: only a tap wakes setup mode (BOOT still means "sleep now"), and the spec's wake requirement is updated to match before going on.
- **[Pins float in deep sleep and light the backlight or LED faintly]** → D2 holds them. The device check looks at the board in the dark.
- **[A short BOOT press by accident puts the pet away]** BOOT sits on the board, inside the case, for grown-ups only. A tap wakes it as usual, and nothing is lost: the dark entry saves.
- **[Changing `bootHoldStep` breaks the existing hold tests]** The release before 3 s now returns `Sleep`. → Update that assertion in `test_setup` and add the wake-press cases.
- **[The pressure-released wake costs 5 min of setup-mode draw]** Only once per pressure event, about 5 min × ~100 mA ≈ 8 mAh. Acceptable.

## Migration Plan

Firmware only; no stored data changes. Flash the gift build as before (`bun erase`, then `bun upload:gift`). Rollback is flashing the previous firmware.

## Open Questions

- The measured deep-sleep current (group 1) decides whether "charge full right before wrapping" is needed or the cell must be unplugged. It does not change the design.
