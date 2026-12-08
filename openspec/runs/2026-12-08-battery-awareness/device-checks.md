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
