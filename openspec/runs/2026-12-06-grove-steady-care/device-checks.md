# grove-steady-care: device checks

## 0.1 Why three stars on the morning of 2026-12-06

This is a boot capture at 2026-12-06 18:50 CET (`bun run serial:capture -- --seconds 30 --reset`). NTP synced (`[daynight] time = 2026-12-06 18:50:28 local`), and the schedule had wake at 07:00 (`night 1200-420`).

```
[grove] record v1: powered-on 1273 min, clock anchor day 20793 (+696 min at 1273), last day 20793
[grove] panda day=20793 stars=0x7 good=1 lvl=1 reveal=0 (starsDay 20793, credited 20792) (boot)
```

I computed the calendar grove days from the date, with the day starting at wake time 07:00:
- 2026-12-05 is day 20792;
- 2026-12-06 is day 20793.

The anchor is 696 min after 07:00, which is 18:36, consistent with the clock.

**Finding.** The day number is correct and not pinned ahead: `day`, `starsDay` and `last day` all equal today's calendar day. Yesterday (20792) was credited as the panda's first good-care day. The three stars `0x7` (tummy, fun, clean) all belong to today, so they were all earned after 07:00. The soap star is a bath completed today, not yesterday's bath carried over.

This means the "care before the wake time" theory is ruled out for this case. The cause is the one-tap star rule itself, which `grove-steady-care` replaces. The 03:00 day change stays in the change as a separate fix for the general hole, but it was not the cause here.

Side note: the panda's Hygiene was 100 with no poop at boot. Under the new rule, a bath on a green Hygiene meter earns no star.

## 3.3 Counted stars on the device

This is a run on the kid's panda on 2026-12-06 between 19:17 and 19:27 CET, firmware at `4f60289` (clean tree), a `DEBUG_KEYS` build. The captures were short (35 s boot, then 12 to 42 s each, about 5 min in total); needs were moved with `F` (+1 h world time) instead of waiting.

Build and return:
```
PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP" bun upload      # firmware only, NVS kept
bun run serial:capture -- --seconds N [--reset] --keys "t:keys,..."    # the keys below
bun upload                                                             # the normal firmware, flashed back at the end
```

### Step 1: boot, the old `0x7` is converted

`bun run serial:capture -- --seconds 35 --reset --keys "30:i"`, NTP synced at 19:17:45:

```
[grove] slot 4: old star bits 0x6 -> 2 stars
[grove] slot 5: old star bits 0x7 -> 6 stars
[grove] panda day=20793 stars=6 good=1 lvl=1 reveal=0 (starsDay 20793, credited 20792) (boot)
[care] state H74 T53 F89 C100 poop0 weight19 ...
[grove] powered-on 1277 min, bar stars 6
```

Before (0.1): `stars=0x7`. After: `stars=6`, as expected. Slot 4 is the duck, whose `0x6` became 2 stars (the duck is not the active animal and was not touched again). Match.

Why `~9` was not needed: the open day 20793 starts at 6 stars with `credited 20792`, so it is credited once at the day change (03:00) whatever I do. A day is credited once (by `lastCredited`), and the count only saturates at 15, so extra test stars cannot credit a second day. `good=1` stayed 1 in every `[grove]` line of the run and no line said `credited, then star`.

### Step 2: meal (`F`, `f`, `f`)

`F` (+1 h) gave `H55 T25 F73 C85 poop1`. Then `f`, `d`, `f`, `d`:

```
[care] meal (f) H100 T25 F73 C85 ...
[grove] star meal: earned, pop + slot sparkle
[grove] panda day=20793 stars=7 good=1 ... (star)
[grove] star drink: earned, pop + slot sparkle
[grove] panda day=20793 stars=8 good=1 ... (star)
[care] refused meal H100 T75 F73 C85 ...            <- second f: refused, no [grove] line
[grove] drink: green (75), no star                    <- second d: Thirst 75 is below 80, so accepted, but green
```

Hunger 55 gave a star and a pop (count 6 to 7); the second `f` was refused (`[care] refused meal`, no `[grove]` line). The second `d` was not refused (75 is under the 80 line) and gave the green reason instead. Match, and step 4 (a drink star at Thirst 25) too.

### Step 3: play (`F` x3, `p`, `p`, `~8`, `p`)

`F F F` gave `H81 T72 F58`, `H62 T44 F42`, `H44 T16 F26 C40 poop4`. Then keys `p`, `p`, `~8`, `p`, `p` at 5 s steps:

```
[grove] star play: earned, pop + slot sparkle        <- Fun 26, stars=9; Fun 26 -> 51
[grove] play: paced, no star                          <- Fun 51 is under 60, so it counted, but a play star came less than an hour ago; Fun 51 -> 76
[grove] DEBUG pacing cleared
[grove] play: green (76), no star                     <- not a star: the paced play still raised Fun by 25, so Fun is already 76
[grove] play: green (100), no star
```

First `p` star and second `p` "paced, no star": match. After `~8` the third `p` gave `green (76)` and not a star, as the task allowed ("if Fun is still below 60"): every `p` adds 25 Fun, so after the paced one Fun is 76. A `~8` then star for play would need Fun under about 10 before the first `p`. The `~8` effect is shown with drinks below.

### Bath and `~8` (extra)

`c` then `%` at Hygiene 40:

```
[grove] star bath: earned, pop + slot sparkle        <- stars=10
[play] bath complete (poops 4)
```

Then `F` (`H24 T0 F84 C65`). `~8` had cleared the pacing earlier, so `f` earned (`star meal`, stars=11) and `d` at Thirst 0 earned (`star drink`, stars=12, Thirst 0 to 50). Then, in the Kitchen, `~8` and `d` at Thirst 50:

```
[grove] DEBUG pacing cleared
[grove] star drink: earned, pop                       <- stars=13, 15 s after the previous drink star; without ~8 it would be paced
```

Here no bar was on screen (Kitchen), so the log says `pop` without `slot sparkle`, as designed. I did not send a paced `d` before the `~8`, so "paced" is shown for play only. Last, at the end (Hygiene 65) `c`, `%`: `[grove] bath: green (65), no star`. Match.

### Step 5: the bar tap in the Grove

State `H100 T50 F84 C65`, room 2 (Grove), day window (`night0`):

```
[grove] debug tap star bar, box 0,196 224x44
[rooms] synthetic tap at 112,218
[rooms] shortcut star drink -> 3
[rooms] 2 -> 3
```

Drink (Thirst 50) is the lowest meter below 60, so the Kitchen opened. Then `d` (the star above), `<`, then `@` with `H100 T100 F84 C65`:

```
[rooms] tab -> 2, badge "Tuin"
[grove] debug tap star bar, box 0,196 224x44
[rooms] shortcut star: nothing needed
```

Match. The night branch (Bedroom while night and not tucked) was not exercised: the run was before the 20:00 bedtime (`night0`).

### Step 6: reboot keeps the count

`bun run serial:capture -- --seconds 34 --reset --keys "30:i"`, then again after the normal firmware went on:

```
[grove] record v1: powered-on 1281 min, clock anchor day 20793 (+982 min at 1281), last day 20793
[grove] panda day=20793 stars=13 good=1 lvl=1 reveal=0 (starsDay 20793, credited 20792) (boot)
```

The count 13 (shown as a full bar of 6) was kept, and no `old star bits` line came back, so the conversion was saved with the first star. Match. Two boots in this run came up without NTP although Wi-Fi was connected (`[daynight] time sync failed — staying in daytime`, `clock unknown: retry #1 in 60 min`): the 19:23 reset on the debug build and the reset a couple of minutes later on the normal build. A third boot at 19:27 synced (`time = 2026-12-06 19:27:15 local`). It failed and worked on both builds, so nothing ties it to this change; the cause is not diagnosed (a guess: many resets in a short time). On the unknown-clock boots the day number stayed 20793 from the powered-on anchor and `stars=13` was kept. The 19:27 boot, with the clock known, shows `stars=13 good=1` again.

### Result and what is left

All steps match the expected log lines. The gold-star fill (six stars gold on a full bar, the newest star twinkling, the pop) still needs the maintainer's eye on the device; the log can only say it was drawn (`bar stars 6`).

Effects on the kid's panda: 5 h of world time went by (five `F`; needs were topped up at the end: `H100 T100 F84 C100 poop0`), the `p` presses burned weight 19 (at boot) to 16 (it drifts back one step per 2 h awake), the care-style tallies moved a little (`[life] care 0 -> sparkly 19 sporty 56 ...` on the bath), and today's stars are 13 (a day is still credited once, `good=1`). The normal firmware (`bun upload`, no flags) was flashed back and checked: the `F` and `i` sent to it produced no `[care]` line, and the 19:27 boot shows `H100 T100 F84 C100`, so the `F` never applied. With 13 of 15 stars, only two more can pop today.
