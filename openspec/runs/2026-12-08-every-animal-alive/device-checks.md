# every-animal-alive: device checks

This run was on the dev board (CYD, `/dev/cu.usbserial-1130`) on 2026-12-08 between 20:34 and 21:07 CET, with firmware at `f440015` (clean tree) built with `DEBUG_KEYS` and `POWER_NO_SLEEP`. Twelve captures of 30 s to 8.6 min each (about 27 min in total) moved time with `F`, `K` and `N`/`D` instead of waiting. The raw captures are not kept in the repo (as in the previous run); the key lines are quoted below.

```
PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP" bun upload     # firmware only, NVS kept
bun run serial:capture -- --seconds N [--reset] [--allow-reset] --keys "t:keys,..."
```

**The animals.** At the first `I`, four animals were hatched, all babies (stage 1, need rate x384/256):
- giraffe (slot 0, "George");
- groundhog (slot 1, "Hank", the active one);
- panda (slot 5, "Oreo");
- dragon (slot 6, "Draco").

The duck (slot 4), the flamingo and the cheetah are unstarted eggs. **The dragon stands in for "the duck" in every check below**; the duck was not hatched. Hatching it is irreversible and not needed: the checks need two or more hatched animals, and four gives a fuller herd. For every swap I tracked the active slot so that `s` / `-` never landed on an egg slot (2–4).

**Rates at baby stage (x1.5).** One point of a need takes:
- Hunger: 240 s × 256/384 = **160 s**;
- Thirst: 162 s × 256/384 = **108 s**;
- Fun: 288 s × 256/384 = **192 s**.

**The real clock.** It was night: bedtime 20:00, wake 07:00 (`night 1200-420`), and Tuesday is a school day (`days=0x3E 510-930`). The day checks force day with `D`. NTP failed on 2 of the 8 boots (`time sync failed — staying in daytime`), as in the grove-steady-care run, and synced on the others.

## 2.1 Two reboots in a row: identical `[herd] boot` lines — PASS

Boots b and c, 52 s apart (both synced, at night):

```
[herd] boot 0 giraffe H100 T100 F100 C100 poop0 sick0 away0 tucked0 missed0 grumpy0s at=home badge=moon
[herd] boot 1 groundhog (active) H96 T69 F47 C65 poop0 sick0 away0 tucked0 missed0 grumpy0s at=home badge=moon
[herd] boot 5 panda H100 T100 F100 C100 poop0 sick0 away0 tucked0 missed0 grumpy0s at=home badge=moon
[herd] boot 6 dragon H100 T100 F100 C100 poop0 sick0 away0 tucked0 missed0 grumpy0s at=home badge=moon
```

The two boots printed the same lines, character for character. Boot a, the one before them, had no NTP, so the clock read daytime: it shows the same values with `badge=none`, because the night window decides the moon.

The later boots show the same with changed values:
- **Before the 6.3 reboot.** After `K`, three animals were at H25 T25 F25 C25 poop4 and the dragon was at grandma's. The boot after it printed the same four lines.
- **The final boot.** It printed what the restore had left: H100 T99 F75 C65 ×3 and the dragon H98 T99 F95 C100.

## 2.3 `[swap] now <name>` with no heap change — PASS

A swap logs `[swap] now <name>` and `[heap] swap` every time. Free heap over 18 swaps in four captures:

| Captures | `[heap] swap` free |
|---|---|
| 6.1 | 77036, 77036, 77448, 76632, 77232 |
| 6.2 | 76720 |
| 6.4 | 77144, 76644, 77052, 76636, 76624, 76908 |
| rehearsal | 77016, 77016, 77428, 76816, 76816, 77240 |

Free heap varies by about ±400 B, and the size depends on the animal: panda and groundhog about 77.2–77.4 KB, dragon and giraffe about 76.6–77.0 KB. There is no trend, so the swap does not leak: the herd is static memory. The largest block stays as it was through swaps. It changes only when the picker opens (see 5.1).

## 3.1 `K` logs a `[herd] caught up` line for every animal — PASS

The dragon was off screen at grandma's (6.3 below). `K` gave:

```
[care] catch-up K (8 h): last-seen 1796731427 gap 28800s -> world 14400s
[herd] caught up 0 giraffe H25 T25 F25 C25 poop4 ... at=home badge=food
[herd] caught up 1 groundhog H25 T25 F25 C25 poop4 ... at=home badge=food
[herd] caught up 5 panda (active) H25 T25 F25 C25 poop4 ... at=home badge=food
[herd] caught up 6 dragon H98 T99 F95 C100 poop0 sick0 away1 ... at=grandma badge=house
```

I computed the expected world time for 13:03–21:03:
- school, 13:03–15:30, counts at 1/4: about 2,200 s;
- the day, 15:30–20:00: 16,200 s;
- the night: 0 s.

The sum is above the cap, so the world time is the 4 h cap, 14,400 s. Match.

The clock-unknown path skips the herd too. On both boots without NTP the log has `[care] catch-up boot: skipped (clock unknown)`, and no `[herd] caught up` line follows.

## 3.2 Holiday mode sends every animal to grandma's — PASS

I saved holiday mode in two steps, without the portal: `G` (restart into settings), then `Z` (settings mode: a Save with the values unchanged and holiday mode ticked). The flags went 0x07 → 0x05, and the network, Wi-Fi and other settings were not changed:

```
[setup] DEBUG_KEYS Z: saved with holiday mode
[setup] restart into the pet
[setup] holiday mode: 4 animals went to grandma's
[setup] settings: write ok (284 B, flags 0x05)
[herd] boot 0 giraffe H99 T99 F95 C100 poop0 sick0 away1 tucked1 missed0 grumpy0s at=grandma badge=house
[herd] boot 1 groundhog (active) ... away1 tucked1 ... at=grandma badge=house
[herd] boot 5 panda ... away1 tucked1 ... at=grandma badge=house
[herd] boot 6 dragon ... away1 tucked1 ... at=grandma badge=house
[care] catch-up boot: skipped (at grandma's)
```

Each animal was then called home with `H` (one per swap, as designed), except the dragon, which stayed for 6.3 and came home after it. Call-home lifts needs to 50 if lower and clears poop; it was a no-op here, since the needs were at 99.

A side note, not a failure. The first pass after the holiday boot logged one `[herd] change` line per animal:
- **Why.** `Herd::flags_` is set only in `load` / `store`. A flag set later through the herd (`sendAllAway`, `setNight`) reads as a change at the next `update`.
- **Effect.** One extra dirty mark and one log burst, and nothing else.

The forced wake in 6.2 shows the same burst.

## 5.1 `logHeap("picker open")` before and after — PASS (with a note)

| Case | before (`h`) | picker open | after close (`h`) |
|---|---|---|---|
| 4 badges (`food` ×2, `drink` ×2), daytime | 77052 / largest 25588 | 58964 / 8180 | 77052 / 13300 |
| 4 moon badges, first open after boot | 77652 / 26612 | 59584 / 8692 | 77656 / 14324 |
| 4 moon badges, second open | 77656 / 14324 | 59572 / 9204 | 77656 / 14324 |
| 3 moon badges (the panda tucked in) | 77240 / 14324 | 59380 / 8692 | 77240 / 13812 |
| no badges (all tucked), two opens | 77240 / 13812 | 59984, 59880 / 9204 | 77124, 77156 / 13812 |
| no badges, **first open after boot** | 77688 / 26612 | 60452 / 9716 | 77692 / 14324 |

The picker costs about 17.2 KB while open, as before, plus about 200 B per badge: 18,068 B with four badges against 17,256 B with none. Free heap comes back after the close, within about ±100 B.

**The note: fragmentation.** The first picker open after a boot leaves the largest free block at about 14 KB (it was 26.6 KB). Further opens keep it at 13.8–14.3 KB.
- **Not the badges.** A first open with no badge objects at all does the same (last row).
- **Not a leak.** It is stable over repeated opens and swaps, and free heap is unchanged.
- **Not tested: whether it predates this change.** I only showed that the badge objects do not cause it; no firmware from before the change was flashed. The parts-all-animals run noted "the largest heap block stays flat", so this may have come in later (an unrelated picker change). Worth a look outside this change if a large allocation later fails, such as the Wi-Fi of the nightly time check after the picker was opened.

## 6.1 Off screen — PASS

Steps (a day with no school, forced):
1. `D`: a wake edge, so every animal got morning appetite (H25 T30).
2. Swap to the panda: `-` ×3, through the giraffe and the dragon.
3. `f` and `d` gave the panda H100 T80.
4. `s` to the dragon, and about 477 s off screen.
5. `I`.

```
[herd] state 5 panda H100 T80 F100 C100 ...                (just swapped away)
[herd] state 5 panda H99 T78 F99 C100 ...                  (+~220 s)
[herd] state 5 panda H97 T76 F98 C100 ... badge=none       (+477 s)
```

The panda lost Hunger 3 and Thirst 4 off screen. Expected at the baby rate: 477/160 = 3.0 and 477/108 = 4.4. The task's "about 2–3" is for the grown-up rate. The other off-screen animals lost the same as the shown dragon over the same time (giraffe, groundhog and dragon: H25→22, T30→26). Same rules.

Swapped back with `-`:

```
[swap] now panda
[care] state H97 T76 F98 C100 poop0 weight20 ... emo=happy
[herd] state 5 panda (active) H97 T76 F98 C100 ... badge=none
```

The `[herd]` and `[care]` lines agree, and the swap forces the meters to refresh in the same frame (`lastStats` reset). The meter pixels were not looked at.

## 6.2 Night and morning — PASS

Steps, with the panda active:
1. `N`, then `b`: only the panda was tucked in.
2. `F`: +1 h, past the 60 min grace.
3. `D`, then `I`.

```
[herd] +1h 0 giraffe ... tucked0 missed1 ...
[herd] +1h 5 panda (active) ... tucked1 missed0 ... badge=none
[herd] +1h 6 dragon ... tucked0 missed1 ... badge=moon
[herd] forced day 6 dragon H22 T25 ... missed0 grumpy1800s at=home badge=food
[herd] forced day 5 panda (active) ... grumpy0s ...
[care] morning appetite H25 T30 ...                          (panda)
```

- **Wake values.** Every animal woke with Hunger ≤ 25 and Thirst ≤ 30: panda H25 T30, the off-screen ones H22 T25. Those were already below the cap, so this edge shows no change for them. The cap on the off-screen ones is shown by the 6.1 `D` edge: the giraffe, panda and dragon went from H100 T100 to H25 T30 off screen.
- **Grumpy.** The dragon (and the giraffe and groundhog, who also missed bedtime) show `grumpy1800s`; the panda shows `grumpy0s`.
- **2 min later, off screen.** `I`: the dragon still shows `grumpy1800s`, with H21 T24.
- **Shown.** I swapped to the dragon and waited 118 s:

  ```
  [herd] state 6 dragon (active) H21 T23 F96 C100 ... grumpy1682s ...
  [care] state H21 T23 F96 C100 ... emo=hungry
  ```

  The countdown runs while shown (1800 → 1682 s), and the face is `hungry`, not grumpy: a low need outranks grumpy. The other two still read 1800 s.

## 6.3 Catch-up and reboot — PASS

- **Catch-up.** `K`, then `I`: see 3.1. Every animal at home went down to the floor of 25 (world 14,400 s is about 90 Hunger points at the baby rate, so the floor holds). The dragon at grandma's was skipped and stayed at H98 T99 F95 C100 away1.
- **Reboot.** The last `[save] write` (last-seen 1796760231, 21:03:51) came after the last `I`, and the reset followed about 5 s later. The four `[herd] boot` lines after the reset are identical to the last `[herd] state` lines before it. This boot had no NTP (catch-up skipped, clock unknown), so the boot lines are exactly the saved blocks.

## 6.4 Rests, badges and the marker — PASS (serial)

FEED was pressed through the real button path (`]` to the Kitchen, page 3, then `#1`); `f`/`d` would bypass the rests.

**Feeding round.**
1. FEED on the panda (H24): `[care] meal H100`, then `[actionbar] id 0 rest step 0/24`, `look resting`.
2. `s` to the dragon, 6 s later: `id 0 rest step 24/24`, `look normal`. The dragon has no rest of its own.
3. FEED on the dragon (H21): `[care] meal H100`, then `id 0 rest step 0/24`, `look resting`. The duck eats, and FEED rests for it.
4. FEED again, 5 s later: `[bar] press 0`, and no `[care] meal` or `[care] refused meal` line followed. The resting gate stopped it (it runs before the refusal), not the full tummy.

**Back to the panda.** I swapped back with `-` 120 s after the panda's meal: `[swap] now panda`, `id 0 rest step 9/24`. Expected 120/300 × 24 = 9.6, so 9: about two-fifths. The dragon at its own swap-back later showed `10/24` (136 s), and the giraffe showed `24/24 look normal`.

**Badge and dot.** With the panda active and the dragon fed but not watered:

```
[herd] state 6 dragon H100 T22 F96 C100 ... badge=drink
[herd] state 0 giraffe H20 T22 ... badge=food
[actionbar] marker on                      (on since boot; no marker off before the round below)
[heap] picker open: free=58964 ...
```

The picker tile uses the same `herd::badge` call as the `[herd]` line (`pickerBadgeFor`). The open costs 812 B more with four badges than with none (5.1), so the badge objects were built.

**Everyone fed and watered.** `d`, `d` on the panda; `s`, `d`, `d` on the dragon; `s`, then `f`, `d`, `d` on the giraffe; `s` to the groundhog. At that swap, every other animal reads `badge=none`, and `[actionbar] marker off` logs in the same pass: well within the minute. The groundhog was then fed, watered and played with, and `I` 60 s later shows `badge=none` ×4.

**The picker heap** is noted in 5.1.

The pixels (the drop icon on the dragon's tile, the dot on the button) were not looked at in this run. The sim shots cover the look (5.3), and the maintainer sees them in the 6.5 round.

## 6.5 A real bedtime round by touch — OPEN (rehearsed by keys)

This was rehearsed by debug keys, not by touch. The board was at real night (20:58), with every animal untucked (`badge=moon` ×4, `marker on`).

1. `-` ×3 to the panda, then `b` (the key's tuck-in, not the lamp): the panda reads `tucked1 ... badge=none`, and the dragon reads `badge=moon`.
2. The picker (`P` / `B`) opened, costing 17,860 B for three moon badges.
3. `s` to the dragon, then `b`: the dragon reads `tucked1 ... badge=none`.

```
[herd] state 5 panda H98 T99 F95 C100 ... tucked1 missed0 ... badge=none
[herd] state 6 dragon (active) H98 T99 F95 C100 ... tucked1 missed0 ... badge=none
```

I tucked in the giraffe and the groundhog too. `[actionbar] marker off` logged when the last other animal was tucked in, and the picker then opened with no badges (17.2 KB).

Not done: the lamp (no key taps it; `b` calls `tuckIn` and `lightsOut` but not `onLamp`), picking a picker tile by finger, and looking at the moon icons. **The real touch round stays open for the maintainer.** The board is ready for it: real night, every animal home, untucked, and the marker on.

## What the run changed on the board

- **The world.**
  - `K`: 4 h of world time for the three at home.
  - The `F` hour fell in forced night and moved no need.
  - Live: about 20 min.

  There were three `D` wake edges; one, at grandma's, was a no-op.
- **Holiday mode.** Saved and applied once; it cleared itself (flags 0x05). Every animal came home.
- **The end state** (final boot, 21:06:56, synced): giraffe, groundhog and panda at H100 T99 F75 C65; dragon at H98 T99 F95 C100. No poop, nobody sick or away, nobody tucked (it is night, so `badge=moon` ×4, marker on). The groundhog is active again.
- **The rest.**
  - **Care styles.** Tallies moved with the meals, plays and baths.
  - **Weight.** `p` took the groundhog's weight 19 → 17, the panda's 20 → 18 and the giraffe's 20 → 18; the dragon's stays 20. It drifts back.
  - **Grove stars (permanent).** The test cares earned today's stars (day 20795, `star …: earned` ×26).

    | Animal | Stars before → after |
    |---|---|
    | giraffe | 0 → 7 |
    | panda | 0 → 8 |
    | dragon | 0 → 3 |
    | groundhog | 4 → 12 |

    `good=0` for all, and nothing is credited yet. At six stars or more, the giraffe, the panda and the groundhog will each be **credited one good-care day at the next day change**, a lasting grove-record change from test cares. The groundhog had 4 from earlier today. I did not undo it.

  No erase, `X`, `U` or `+` was used.

## Firmware

- **On the board:** the `DEBUG_KEYS` + `POWER_NO_SLEEP` build of `f440015`. Serial keys work, and the screen never goes dark (it stops at dimmed). Flash the normal one with `bun upload`.
- **In `.pio`:** the plain `pio run -e esp32dev` build, not flashed.
