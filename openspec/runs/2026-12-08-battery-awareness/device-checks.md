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
