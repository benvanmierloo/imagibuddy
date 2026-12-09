# Proposal

## Why

The gift will be flashed, left in first-time setup and wrapped about two weeks before Christmas. There is no power switch. Today setup mode only dims: the screen stays lit, the Wi-Fi radio and setup network stay up and the processor never sleeps. That flattens the 1200 mAh cell in about a day (estimated, not measured), so the child would open a dead device. Setup mode needs to sleep for real when nobody is using it.

A grown-up also has no quick way to put the device to sleep by hand. That is useful for wrapping, and for putting the pet away at once. The BOOT button's short press is unused today.

## What Changes

- **First-time setup goes into deep sleep after 5 min idle.** Idle means no touch, no BOOT press and no phone joined to the setup network. Before sleeping, setup mode stops the setup network, the web server and the Wi-Fi radio, puts the panel to sleep, and turns the backlight and the LED off. The 2 min dim stays as it is.
- **A tap or BOOT wakes it.** Waking from deep sleep is a fresh boot, so first-time setup starts again from the language screen. Nothing was saved, so nothing is lost.
- **A short BOOT press means "sleep now".** BOOT released before the 3 s hint appears, while the screen is on:
  - In setup mode (first-time or settings) it goes into deep sleep at once. Waking boots into first-time setup if setup is not complete, otherwise into the pet.
  - In the pet it goes dark at once, as if the idle chain had reached Dark. Anything open (a game, the bath, bedtime, the picker, the naming keypad) closes first through its cancel path.
- **The press that wakes the device never puts it back to sleep.** While the screen is dark, a BOOT press wakes it as today, and the release of that same press does nothing. The same holds for a BOOT press still held when the device boots.
- **Unchanged:** the 3 s settings hold, the 10 s erase hold, the pet's own idle chain and timings, settings mode's 10 min return to the pet, and everything else in normal operation.

## Capabilities

### New Capabilities
<!-- none -->

### Modified Capabilities
- `power-saving`: "Setup mode never sleeps" is replaced: first-time setup deep-sleeps after 5 min idle, wakes on a tap or BOOT. "The BOOT button wakes a dark screen" adds that the waking press's release does not sleep again. New requirement: a short BOOT press puts the device to sleep at once, in the pet and in setup mode.
- `device-setup`: "BOOT button opens settings": the short-press scenario ("nothing happens") now puts the device to sleep. "Abandoned setup harms nothing": first-time setup left alone sleeps, and a wake starts it again.

## Impact

- **Core (hardware-free, `bun native`):** `setup_rules::bootHoldStep` reports a short release (`BootAct::Sleep`) and ignores a press that was already down when it was armed (boot, dark wake). The setup-mode idle decision (dim at 2 min, sleep at 5 min, held off while a phone is joined) is a small pure function next to it. Tests go in `test_setup`.
- **`src/setup/grownups.*`:** a "sleep" hook in `Hooks`, and a call to swallow the current press after a dark wake.
- **`src/setup/setup_mode.cpp`:** the 5 min deep sleep, the BOOT sleep hook, and the shutdown before deep sleep (server, DNS, AP, Wi-Fi off; panel sleep; pins held off; ext0/ext1 wake on BOOT and touch).
- **`src/main.cpp`:** the pet's BOOT sleep hook reuses the empty stop's two-step close-then-dark path; the dark wake marks the waking BOOT press as swallowed. A `setupmode::Hooks` entry for panel sleep.
- **Docs:** `docs/architecture.md` §3 "Power" (setup mode's deep sleep, the BOOT short press) and `docs/development-guide.md` (the debug key for the setup sleep, if added).
- **Hardware unknown:** the board's deep-sleep current is not known. A measurement task checks that the cell lasts about 16 days asleep.
