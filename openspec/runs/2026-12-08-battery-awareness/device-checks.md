# battery-awareness: device checks

This run is on the dev board (CYD, `/dev/cu.usbserial-1130`), on 2026-12-08. The builds use `DEBUG_KEYS`, and the battery captures add `-DBATTERY_READ_MS=5000`, so three reads take 15 s. Only the key lines are kept.

```
PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DBATTERY_READ_MS=5000" bun upload     # firmware only, NVS kept
bun run serial:capture -- --seconds N [--reset] --keys "t:keys,..." [--boot "t:secs"]
```

## Group 2: reading the cell

**Boot burst.** It ran after a real Wi-Fi join and NTP sync, between `[heap] wifi off` and `[heap] lvgl display`:

```
[battery] 4150 mV (±2) --% Unknown
[battery] 4150 mV (±2) --% Unknown
[battery] 4149 mV (±2) 95% Ok
```

The board is on USB. The log cannot tell whether a cell is fitted, so a steady ~4.15 V may be the charger's output (design "Risks"). Task 7.2 covers that.

**Awake reads every 5 s.** `4149 (±4)`, `4148 (±6)`, `4146 (±6)`, `4147 (±6)`, all 95% Ok. The spread is usually 2–8 mV and once 30 mV.

**`=` steps.** Each level arrives on the third read:

```
[battery] DEBUG fake 3900  -> 3900 mV (±0) 64% Ok
[battery] DEBUG fake 3655  -> 18% Ok, Ok, Low
[battery] DEBUG fake 3620  -> 13% Low, Low, VeryLow
[battery] DEBUG fake 3440  -> 0% VeryLow, VeryLow, Empty
[battery] DEBUG fake off   -> 4148 mV (±6) 95% Empty, Empty, then 4146 mV 95% Ok (the multi-step rise in one run)
```

**Dark wake.** After `Z`×3, a BOOT press gives `[power] wake boot gap=9931ms` → `[battery] 4149 mV (±4) 95% Ok` → `[power] backlight 255` → `[power] lit in 131ms`. The read comes before the light. No `wake unconfirmed` and no phantom touches showed up around the reads.

**Still open:** 2.4, the LED colour, needs eyes.
