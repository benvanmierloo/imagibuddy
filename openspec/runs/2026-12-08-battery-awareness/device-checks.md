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

## Group 3: the plug thought

Same dev board and build flags as group 2 (`-DDEBUG_KEYS -DBATTERY_READ_MS=5000`), 2026-12-08 about 22:05–22:15. Three captures of 115–155 s, each from `--reset`. The fake voltage is RAM only, so each capture sends `=` `=` (→ 3655) and the level is `Low` on the third read.

**It was night.** NTP worked this time (22:04), so the pet boots asleep (`[care] boot at night: asleep at once`, `[sleep] start`). A first capture without `D` showed no `[bubble]` line at all, as it should (no wish, plug or dream while asleep). Every capture after it sends `D` at 25 s: `[care] forced day`, then `[care] morning appetite H25 T30 ...` and `[sleep] stop`. The active animal is the groundhog, which has no daydreams (`dreams nullptr, 0`).

**Wish, wish, plug** (food wish after `D`, `=` `=`, then `f` at 65 s so the next wish is the drink). Only the battery and bubble lines are kept; each battery read is 5 s:

```
[care] morning appetite H25 T30 F74 C65 ... emo=hungry
[bubble] wish food
[battery] DEBUG fake 3900
[battery] DEBUG fake 3655
[battery] 3655 mV (±0) 18% Ok
[battery] 3655 mV (±0) 18% Ok
[battery] 3655 mV (±0) 18% Low
[bubble] wish food
[bubble] wish food
[care] meal (f) H100 T30 F74 C65 ... emo=excited
[bubble] plug
[bubble] wish drink
[bubble] wish drink
[bubble] plug
[bubble] wish drink
[bubble] wish drink
```

Counting reads, a wish follows the previous bubble every about 15 s (three reads), so across a plug two wishes are about 31 s apart. No `[bubble] hide` line shows, and the cloud stays at `[bubble] cloud centre 209,120, right of the head`.

**Content pet** (`D`, `f`, `d`, then `=` `=`; Hunger 100, Thirst 79, no wish):

```
[care] meal (f) H100 T29 F74 C65 ... emo=excited
[bubble] hide (paused)                       <- the meal's own eating, before Low
[battery] 3655 mV (±0) 18% Low
[bubble] plug
[bubble] plug                                <- four reads (about 20 s) later
```

No `[bubble] dream` shows, but the groundhog has no daydreams, so that part is only trivially true here. The dragon capture below is the real check.

**Any mood** (same capture, `e` ×3 → `sad`, then `z`):

```
[rig] emotion override: happy
[rig] emotion override: hungry
[rig] emotion override: sad
[bubble] plug
```

No `[bubble] hide (mood)`: the plug shows with the pet sad, where a daydream would not.

**Not tappable** (`*0` while the plug shows):

```
[rooms] debug tap on the thought bubble (plug)
[rooms] synthetic tap at 210,122
```

The room did not change and no `[rooms] shortcut wish` follows. That line is also absent for a wish with no target, so what shows the target is hidden is the call site: the plug has `what == None`, so `showThought(..., tappable=false)`. A second `*0` two seconds later logged `no thought bubble shown`, the plug having timed out.

**Needs and stars left behind.** `D` is a wake edge for every hatched animal: giraffe, panda and dragon went to `H25 T30` (`badge=food`), as on any real morning, and I did not touch them. The groundhog ended at `H99 T78 F73 C65` on the next boot's `I` (before: `H99 T97 F74 C65`); the dragon capture below then refilled it. Its Grove stars today went 12 → 15 (`f` in the wish capture, `f` and `d` in the content-pet capture, each at a low need, earned one; `~9` no-star mode would have avoided this). `[heap]` and `crash` lines are clean in all three captures.

**A pet with daydreams: the dragon** (the normal `-DDEBUG_KEYS` build, so reads are every 30 s and Low takes up to 90 s, which lets the dreams show first). `~9` (no-star mode), `D`, then `-` twice, spaced 5 s apart (groundhog → giraffe → dragon, both hatched, so no egg is started), `f`, `d`, `=` `=`. At the end `s` twice, `f`, `d`, `I`. Each battery line is one 30 s read:

```
[grove] DEBUG no-star mode on
[swap] now giraffe
[swap] now dragon
[care] meal (f) H100 T27 F92 C100 ... emo=excited
[bubble] wish drink
[bubble] hide (paused)                       <- the drink, `d`
[battery] DEBUG fake 3900
[battery] DEBUG fake 3655
[bubble] dream 1
[battery] 3655 mV (±0) 18% Ok
[bubble] dream 2
[battery] 3655 mV (±0) 18% Ok
[bubble] dream 0
[battery] 3655 mV (±0) 18% Low
[bubble] plug
[bubble] plug
[bubble] plug
[bubble] plug
[bubble] plug
```

Three daydreams before the `Low` line, then only the plug, one about every 24 s (one 30 s read between lines), with no `dream` after it and no `[bubble] hide`. The dragon's cloud sits at `[bubble] cloud centre 201,109, right of the head`.

**Cloud and tabs.** The sim cannot show the tabs, so the shots do not prove it. The numbers do: the cloud centre is 209 (groundhog) or 202 (dragon), its right lobe ends at centre + 52 = 261 or 254, and the right tab starts at 320 − 32 = 288. `thoughtCx` takes the head's anchors only, so the plug's picture changes nothing about the cloud's place.

**Restored.** `s` `s` went back dragon → giraffe → groundhog (`[swap] now groundhog`, `I` shows `(active)` on the groundhog). The groundhog is at `H100 T79 F71 C65`, the dragon is fed (`H99 T76 F91 C100`), and no-star mode left the groundhog's stars at 15. Giraffe and panda stay at `H21 T26`.

**Not exercised on the device:** VeryLow (3620), and the plug hiding itself when the battery recovers (`[bubble] hide (battery)`).

## Group 4: the picker's battery

Same dev board and flags as group 2 (`-DDEBUG_KEYS -DBATTERY_READ_MS=5000`), 2026-12-08 about 22:30–22:40. One capture of 165 s from `--reset`, keys `30:h,32:P,34:$,37:=,47:=,70:=,90:=,110:=,135:B,137:h,140:P,143:B,145:h`. Only `h`, `P`, `B`, `$` and `=` were sent, so no care state changed. The Wi-Fi join worked but the NTP sync failed this boot (`time sync failed - staying in daytime`), so the pet stayed awake and the picker could be opened. The active animal is the groundhog. No crash, no `[lv-assert]`.

**The row on the device** (`$` with the picker open; seven animals, so one page and "more" is hidden):

```
[picker] battery 4 steps green
[heap] picker open: free=59152 largest8bit=8692 minfree=59048
[picker] row x 60..259 (200 px of 320), y 199..232
[picker] row back: x 60..163 (104 wide) y 199..232
[picker] row more: x 60..139 (80 wide) y 199..232 (hidden)
[picker] row gear: x 174..217 (44 wide) y 199..232
[picker] row battery: x 228..259 (32 wide) y 199..232
[picker] battery outline: x 229..254 y 209..222 (box centre y 215, clickable 0)
[picker] battery tip: x 255..257 y 213..218 (box centre y 215, clickable 0)
[picker] battery fill: x 232..251 y 212..219 (box centre y 215, clickable 0)
```

The row is 200 px (104 + 44 + 32 + 2 x 10). With "more" it is 290 px, so it fits in 320 either way (the sim's `--picker-battery 3900 more` prints `row x 15..304 (290 px)`). The icon's box has the buttons' height (y 199..232). The outline (y 209..222) and the tip (y 213..218) are both centred on y 215.5, and the gear ends at x 217, a 10 px gap before the box (x 228).

**The look follows `=`.** The real ADC first (USB, 4140 mV, 94% Ok), then the fake voltages. Each `[picker]` line follows the `[battery]` read that caused it, and only a changed look logs:

```
[picker] battery 4 steps green                 <- opened on the real reading, 94% Ok
[battery] DEBUG fake 3900
[battery] 3900 mV (±0) 64% Ok
[picker] battery 3 steps green                 <- 3900: green, 3 steps
[battery] DEBUG fake 3655
[battery] 3655 mV (±0) 18% Ok
[picker] battery 1 steps orange                <- 18%, the level is still Ok (debounce): orange
[battery] 3655 mV (±0) 18% Ok
[battery] 3655 mV (±0) 18% Low
[picker] battery 1 steps red                   <- the third read makes it Low: red, 1 step
[battery] DEBUG fake 3620                      <- 13% Low, Low, VeryLow: still red, 1 step, no new line
[battery] DEBUG fake 3440
[battery] 3440 mV (±0) 0% VeryLow
[picker] battery 0 steps red                   <- 0%: the empty outline in red
[battery] 3440 mV (±0) 0% Empty
[battery] DEBUG fake off
[battery] 4138 mV (±20) 94% Empty
[picker] battery 4 steps red                   <- the percent is back at once, the level (Empty) still lags one run
[battery] 4140 mV (±6) 94% Ok
[picker] battery 4 steps green
```

The two orange reads at 3655 are the debounce, not a bug: Low is entered on the third read, and the colour follows the level.

**A tap on the icon does nothing.** `$` also logs LVGL's hit search at the icon's centre and sends a synthetic tap there:

```
[picker] hit search at 243,215: the picker's panel (it absorbs the tap) (battery box clickable 0)
[rooms] synthetic tap at 243,215
```

The box and its three children report `clickable 0`, the topmost clickable object at the icon is the picker's panel, and the picker stayed open: the next fake reading still updated it (`[picker] battery 3 steps green`). A finger on the real glass is still for the maintainer.

**Heap.** Free heap before the picker and after it closed, from the `h` probe (the `[heap] picker closed` line is logged before the async delete runs, so it is not the "after"):

```
[heap] probe: free=77612 largest8bit=26612      <- before the first open
[heap] picker open: free=59152 largest8bit=8692
[heap] probe: free=77648 largest8bit=13300      <- after the first close
[heap] picker open: free=59180 largest8bit=8692
[heap] probe: free=77648 largest8bit=13300      <- after the second cycle: unchanged
```

Free heap is back (+36 B) and the second cycle changes nothing. The largest block fell from 26612 to 13300 on the first open. That is not the icon: an A/B build with the icon left out (`-DAB_NO_BATT`, a throwaway edit that is reverted) gave the same `26612 -> 13300` (`free=76980 -> 76984`). The picker open costs 18460 B with the icon against 18068 B without, so the four objects take about 0.4 KB while it is up, and nothing once it is closed.

**Not checked on the device:** a finger tap on the icon, and a USB-only board with no cell fitted (task 4.2: "no icon shows"). On this board the reading is a steady 4.14 V (94% Ok) with or without the cell, so the icon shows green with 4 steps. Whether a board with no cell reads Unknown is task 7.2.

**Look.** The sim shots `tools/sim/shots/picker_battery_ok.png`, `_low.png`, `_none.png` and `_ok_more.png` (run `bun run sim:shots`) show the row. A photo of the real glass is for the maintainer.

## Group 5: the red blink

The build adds `-DBATTERY_BLINK_MS=20000`, so the blink comes every 20 s instead of every 60 s and a capture stays short. With reads every 5 s, four reads fall between two lit blinks.

```
PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DBATTERY_READ_MS=5000 -DBATTERY_BLINK_MS=20000" bun upload   # firmware only, NVS kept
```

The real clock was 22:55, inside the night window (20:00–07:00). The day checks needed one `D`; `N` came once at the end, which put the world back on the real night. There were five captures, 9.5 min in all. Only the first used `--reset`, and none of the later port opens reset the board (no `rst:` line), so the fake voltage and the forced day carried over.

**The real night: no blink.** `=` ×3 at 3620, lit, from a fresh boot (`night 1200-420`, `[daynight] now=22:55 ... phase=NIGHT`):

```
[battery] DEBUG fake 3620
[battery] 3620 mV (±0) 13% Ok
[battery] 3620 mV (±0) 13% Low
...
[battery] 3620 mV (±0) 13% VeryLow             <- then 8 more reads at VeryLow (about 40 s), no [battery] blink
```

**(a) Lit, day: a blink every period.** After `D` the first blink comes at once (the deadline was held at "now" while the night disallowed it), then every 20 s, four reads apart:

```
[care] forced day H98 T74 ... night0 ...
[care] morning appetite H25 T30 ...
[battery] blink
[battery] blink                                 <- 4 reads later
[battery] blink
[battery] blink
```

**(c) Dark, day: Blink timer wakes, the screen stays dark.** `Z` ×3 while still at 3620:

```
[power] dark
[power] backlight 0
[power] timer 13s (blink)                       <- 20 s after the last lit blink
[power] wake timer gap=13997ms heap=77064 sleep#1
[battery] 3620 mV (±0) 13% VeryLow              <- the read at the top of every dark wake
[battery] blink
[power] timer 20s (blink)
[power] wake timer gap=20867ms heap=77064 sleep#2
[battery] 3620 mV (±0) 13% VeryLow
[battery] blink
[power] timer 20s (blink)
[power] wake timer gap=20865ms heap=77064 sleep#3
...                                             <- sleep#4, #5 the same: gap 20.86 s, one blink each
```

There was no `[power] backlight` and no `[power] lit` between `backlight 0` and the end of the capture. Each wake went straight back to `timer 20s (blink)`. The dark period is the blink period plus the 1 s timer margin. Heap is flat at 77064.

**(d) 3900 (Ok): no blink, no blink timer.** A BOOT press woke the board lit (`wake boot`, `lit in 170ms`). The wake came 15 s into a 20 s dark Blink sleep, so the next blink was due about 5 s after it. `=` ×3 went 3440 → off → 3900 inside one read interval. The level was still VeryLow, so that blink came lit, on schedule:

```
[battery] DEBUG fake 3900
[battery] blink                                 <- still VeryLow: the last one, from the lit loop
[battery] 3900 mV (±0) 64% VeryLow
[battery] 3900 mV (±0) 64% VeryLow
[battery] 3900 mV (±0) 64% Ok                   <- then 8 more reads at Ok (40 s), no blink
[power] dark
[power] backlight 0
[power] timer 5196s (nap start)                 <- not blink; no timer wake in the 50 s that followed
```

**(b) `N`: the blink stops.** BOOT wake, `=` ×2 (3655 → 3620), back at VeryLow after six reads, three lit blinks, then `N`:

```
[battery] 3620 mV (±0) 13% VeryLow
[battery] blink
[battery] blink
[battery] blink
[care] forced night H23 T27 ... night1 ...
[battery] 3620 mV (±0) 13% VeryLow              <- then 9 more reads (about 45 s, over two periods), no blink
```

Then `Z` ×3 at night, still at 3620: `[power] timer 14104s (time check)`. There was no blink timer.

**Side effects on the pets (from `D`, then `N`).** `D` was a real wake edge for every animal:
- morning appetite: groundhog (active) went from H98 T74 to H25 T30, and dragon from H97 T71 to H25 T30;
- giraffe and panda were already below the caps (H19 T21);
- `[grove] groundhog ... (wake)` scored the open day, but the grove record did not move. Every animal's `[grove]` boot line is the same before and after (for example `groundhog day=20795 stars=15 good=0 lvl=0 reveal=0 (starsDay 20795, credited 0)`).

Nobody was tucked in (`tucked0` before), so nothing was lost there. The `[herd] boot` lines, before and after, show only the appetite caps plus about 10 min of decay:

```
before: giraffe H19 T21 F69 · groundhog H98 T74 F69 · panda H19 T21 F69 · dragon H97 T71 F89
after:  giraffe H17 T18 F68 · groundhog H23 T27 F68 · panda H17 T18 F68 · dragon H23 T27 F88
```
 While day was forced, the baby's nap counter ran (`timer 5196s (nap start)`). `N` was then a bedtime edge back onto the real night. The final normal flash boots into the real night with no override (`[care] boot at night: asleep at once`). The Hunger and Thirst caps stay until the real morning applies them again.

**For the maintainer's eyes:** the red LED itself. Check that it flashes briefly in red, that no other colour shows, and that it is fully off between blinks, lit and dark, and after a restart. The log proves only the pin's timing.

## Group 6: the empty stop

Two test builds, a fix and a re-run of the first, then the normal build. The real clock was 23:25–23:53, inside the night window (20:00–07:00). Five captures, about 12.5 min in all.

```
PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DBATTERY_READ_MS=5000 -DBATTERY_CHECK_MS=30000" bun upload   # (a), (b), (d), (e)
PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DBATTERY_FAKE_MV=3440 -DBATTERY_READ_MS=5000 -DBATTERY_CHECK_MS=30000 -DSCHEDULE_FROM_BUILD -DCARE_WAKE_MIN=1418" bun upload   # (f), (c)
```

Nobody touched the board: the presses are the script's `--boot` (DTR), and the cell was unplugged (USB only) for all of it.

**(a) Empty during a catch game.** Capture 1 (`--reset`): `D` at 25 s (the pet was asleep for the night), `=` ×4 at 27 s, `v` at 33 s:

```
[battery] DEBUG fake 3440
[battery] 3440 mV (±0) 0% Ok
[heap] catch start: free=77060 largest8bit=25588 minfree=73596
[play] mode 3
[battery] 3440 mV (±0) 0% Ok
[battery] 3440 mV (±0) 0% Empty
[battery] blink
[battery] empty: stop
[heap] catch end: free=76344 largest8bit=25588 minfree=73176
[play] catch closed by the empty stop: 2 not counted -> pts=1 best=0 (unchanged)
[rooms] auto -> 2 (game end), already there
[play] mode 0
[power] backlight 255                           <- the charge-me screen's one write (it was lit at 255 already)
[battery] charge me: shown (131 ms to light)
[battery] charge me: 4002 ms
[save] write groundhog last-seen 1796768878
[power] backlight 0
[heap] dark: free=76344 largest8bit=25588 minfree=72948
[power] timer 26s (battery check)
```

In this first build the save came after the screen. That was fixed (everything is saved before the screen, then `enterDark` saves once more) and re-checked in capture 3 below.

The boot line had `[play] groundhog pts=1 tricks=0 best=0`: the 2 caught were not counted, so no play point, no best and no banner. The heap at dark equals the heap at the game's end.

**(e) BatteryCheck wakes while empty and dark.** They come every 30 s after the last read. When the blink is due sooner (day was forced), its wake comes first. Every wake reads, then sleeps again with no backlight write:

```
[power] wake timer gap=26532ms heap=76344 sleep#1
[battery] 3440 mV (±0) 0% Empty
[power] timer 29s (blink)
[power] wake timer gap=29933ms heap=76344 sleep#2
[battery] 3440 mV (±0) 0% Empty
[battery] blink
[power] timer 30s (battery check)
```

**(b) A BOOT press while empty: only the charge-me screen.** At 120 s:

```
[power] wake boot gap=20731ms heap=76344 sleep#3
[battery] 3440 mV (±0) 0% Empty                 <- the burst of RUN_READINGS
[battery] 3440 mV (±0) 0% Empty
[battery] 3440 mV (±0) 0% Empty
[battery] empty: charge-me screen (asked)
[power] backlight 255
[battery] charge me: shown (138 ms to light)
[battery] charge me: 4001 ms
[power] backlight 0
[power] timer 26s (battery check)
```

There was no `[power] awake`, no `[rooms] auto` and no `[power] lit`. The heap was 76344 before and after.

**(d) Recovery.** `=` at 122 s, sent inside the 4 s hold, was taken by the next timer wake (`[battery] DEBUG fake off`). That wake had already read the fake 3440, and the next one read the real ADC. Then BOOT at 170 s:

```
[power] wake timer gap=9062ms heap=76196 sleep#5
[battery] 4086 mV (±12) 88% Empty
[power] wake boot gap=9870ms heap=76196 sleep#6
[battery] 4072 mV (±6) 87% Empty
[battery] 4066 mV (±4) 86% Ok                   <- the third real reading of the run: Empty -> Ok in one step
[battery] 4062 mV (±8) 85% Ok
[battery] empty: recovered
[power] awake
[rooms] auto -> 2 (wake: day), already there
[power] backlight 255
[power] lit in 170ms
```

**(f) Empty at boot, lit, then dark.** Capture 2 (`--reset`, a fake of 3440 from boot, the night shifted to 20:00–23:38). The boot burst gives Empty before LVGL. No first frame is drawn and nothing lights until the charge-me screen:

```
[battery] 3440 mV (±0) --% Unknown
[battery] 3440 mV (±0) --% Unknown
[battery] 3440 mV (±0) 0% Empty
[battery] empty at boot
[power] backlight 0                             <- setup()'s pin-low write, as on every boot
[care] boot at night: asleep at once
[power] backlight 0                             <- enterDark (no [heap] first frame line)
[care] empty boot H21 T24 ... night1 ...
[power] backlight 255
[battery] charge me: shown (248 ms to light)    <- SLPOUT + the frame + DISPON
[battery] charge me: 4001 ms
[power] backlight 0
[power] timer 25s (battery check)
```

A lit boot inside the night window still shows the screen: a power-on is asked-for light, like a tap. A BOOT press at 60 s showed it again, as in (b). `!` was sent inside that hold and taken at the next timer wake, so the abort happened at night:

```
[power] DEBUG: abort (a crash at night must boot dark)
rst:0xc (SW_CPU_RESET),boot:0x17 (SPI_FAST_FLASH_BOOT)
[battery] 3440 mV (±0) 0% Empty
[battery] empty at boot
[power] dark boot (reset at night, reset reason 4): the backlight stays 0
[power] backlight 0
[power] backlight 0
[care] dark boot H21 T24 ... night1 ...
[power] timer 29s (battery check)               <- no backlight 255, no charge-me screen
```

**(c) A wake edge while empty stays dark.** At 23:38, still in capture 2:

```
[power] timer 1s (edge)
[power] wake timer gap=1809ms heap=77872 sleep#6
[battery] 3440 mV (±0) 0% Empty
[care] night end H21 T24 ... night0 ...
[power] edge wake (lights)
[battery] empty: the edge stays dark
[care] morning appetite H21 T24 ...
[grove] groundhog day=20795 stars=15 good=0 lvl=0 reveal=0 (starsDay 20795, credited 0) (wake)
[battery] blink
[power] timer 30s (battery check)
```

The care got its morning in the dark. There was no backlight write until the end of the capture.

**Capture 3: the picker path, the save order, the heap.** The fixed build is the capture 1 build. `--reset`, `D`, `P` (the picker), `=` ×4, `h` every 5 s, then three BOOT presses 10 s apart:

```
[battery] 3440 mV (±0) 0% Empty
[picker] battery 0 steps red
[battery] blink
[battery] empty: stop
[power] picker closed (empty)
[heap] picker closed: free=58088 largest8bit=7668 minfree=54968    <- the panel's async delete is still pending
[save] write groundhog last-seen 1796770198      <- saved before the screen
[power] backlight 255
[battery] charge me: shown (130 ms to light)
[battery] charge me: 4002 ms
[save] write groundhog last-seen 1796770202      <- enterDark
[power] backlight 0
[heap] dark: free=77032 largest8bit=13812 minfree=54968    <- the pass between the two steps deleted the picker
[power] wake boot gap=16786ms heap=77032 sleep#1   -> burst, charge me 4001 ms, backlight 0
[power] wake boot gap=5834ms heap=77032 sleep#2    -> burst, charge me 4001 ms, backlight 0
[power] wake boot gap=5784ms heap=77032 sleep#3    -> burst, charge me 4002 ms, backlight 0
```

`h` at 46 s came while the board was empty and dark. It was taken at the next wake and lit nothing.

**Heap.** The charge-me screen keeps nothing:
- Capture 3 stays at 77032 across three screens in one boot.
- Capture 1 stays at 76344 across two.
- Capture 2 dropped 80 B over each of its two BOOT screens' wake passes (78016 → 77936, 77952 → 77872). Each was the first press after a boot. It then stayed flat at 77872 for the next four wakes. That looks like a one-time allocation after boot, not a cost per screen.

**7.2 (USB only, no cell).** After `=` off, the pet was lit for 2 min with reads every 5 s (capture 1, 175–300 s; `h` kept it awake). The readings were plausible and steady, at Ok:

```
[battery] 4120 mV (±10) 92% Ok
[battery] 4123 mV (±12) 92% Ok
[battery] 4094 mV (±8) 89% Ok
[battery] 4100 mV (±4) 90% Ok
[battery] 4110 mV (±12) 91% Ok
[battery] 4110 mV (±8) 91% Ok
[battery] 4118 mV (±6) 92% Ok
[battery] 4109 mV (±16) 91% Ok
[battery] 4072 mV (±8) 87% Ok
[battery] 4126 mV (±6) 93% Ok
[battery] 4061 mV (±6) 85% Ok
[battery] 4119 mV (±6) 92% Ok
[battery] 4069 mV (±10) 86% Ok
...                                             <- 25 reads from the recovery on: 4060-4126 mV, spread ±4-18, 85-93% Ok
```

So USB alone reads like a charged cell: 4.06–4.13 V with a spread of at most 18 mV, never Unknown. That is the harmless case from the design's risks: no warning ever shows. The final boot read 4124, 4120 and 4072 (Ok).

**Final build.** `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS" bun upload` with no fake and no schedule override, flashed last at 23:52. Its boot: `night 1200-420`, `[battery] 4105 mV (±6) 91% Ok`, `[care] boot at night: asleep at once`, `[power] backlight 255`, `[heap] first frame`. The `D` override is gone with the reset.

**Side effects on the pets.** There were three wake edges: `D` in captures 1 and 3, and the shifted wake time in capture 2. Each applied morning appetite and a `[grove] ... (wake)` score. Hunger and Thirst were already under the caps (H17–23, T18–27) from group 5, so neither changed them. The grove record did not move (`groundhog day=20795 stars=15 good=0`). Nobody was tucked in before or after (`tucked0`). The catch round counted nothing (`pts=1 best=0` unchanged). The final boot's herd: `giraffe H14 T13 F67 · groundhog H20 T22 F67 · panda H14 T13 F67 · dragon H20 T22 F87`. That is about 28 min of decay, partly at the day rate while day was forced or shifted.

**For the maintainer's eyes:** the charge-me screen's look (the plug and "Laad me op!" on cream, placement), and a real finger tap and BOOT press while empty, including a held finger: the hold lasts until it lifts, at most 10 s.

## After group 6: a normal-battery cycle (the serial half of 7.4)

This was captured on the final `-DDEBUG_KEYS` build at `0472113`, with the cell unplugged and USB only. It ran 75 s from `--reset`: `Z`×3 at 30 s and a BOOT press at 55 s, with no `D` or `N`. NTP failed on this boot (clock unknown).

```
[battery] 4073 mV (±6) --% Unknown
[battery] 4067 mV (±8) --% Unknown
[battery] 4064 mV (±8) 86% Ok
[power] backlight 255
[power] doze / [power] dim / [power] backlight 28 / [power] dark / [power] backlight 0
[power] timer 3575s (clock retry)
[power] wake boot gap=23029ms heap=77556 sleep#1
[battery] 4119 mV (±6) 92% Ok
[power] awake
[power] backlight 255
[power] lit in 158ms
=== captured 11117 chars in 75s; boots=1; crash=no
```

There was no `[battery] blink`, no `battery check` timer and no charge-me screen. The LED, and a full day cycle with the `N`/`D` schedule wakes, still need the maintainer (7.4).

## 2026-12-09: the maintainer watching the board (cell fitted, USB in)

**With the cell fitted** the board reads 4131–4138 mV (±6–8), 93–94% Ok. That is the charger's voltage while USB is in.

**The `=` sequence, watched** (test build `-DBATTERY_READ_MS=5000 -DBATTERY_BLINK_MS=15000 -DBATTERY_CHECK_MS=30000`):
- the picker went 4 steps green → 3 steps green (3900) → 1 step orange → 1 step red (3655, Low on the 3rd read);
- `[bubble] plug` showed at VeryLow;
- 3440 gave `[battery] empty: stop` → `charge me: 4002 ms` → backlight 0;
- each BOOT press while empty read three times (`empty: charge-me screen (asked)`) and showed the charge-me screen for 4.0 s again;
- the `=` sent while dark and empty was lost: serial doesn't wake light sleep, so recovery wasn't repeated here (it is logged in group 6 (d));
- no dark blink while empty: this boot had no NTP and the pet was in its offline nap, which holds the blink by design.

**The red LED.** The maintainer saw nothing with the 80 ms pulse, front or back. A pin diagnostic (temporary, not committed) lit each pin in turn and then IO22 alone for 10 s: **IO22 is red**, and IO16 and IO17 give green and blue, as the schematic says. The pulse was too faint, so it is now **2 s** (`BATTERY_BLINK_ON_MS`). The maintainer **saw the 2 s red blink** at 3620 (lit, every 15 s in the test build).
