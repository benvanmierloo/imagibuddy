# visible-weight: on-device serial checks (tasks 1.3, 4.3, 5.1)

- Date: 2026-12-05 (22:30-22:50 local, so night; `D` forced day, RAM only)
- Firmware: `30e51bc` (main, clean tree), `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP" bun upload`, board `/dev/cu.usbserial-140`
- Tool: `bun run serial:capture` (10 captures, ~6 min in all; two with `--reset` (the first boot look and the reboot check), the rest plain opens with `boots=0`; no crash signature in any)
- Save at the start: panda active, kid (stage 2, cel2, rate x320), **weight 12**, tucked at night; duck baby (stage 1) weight 23;
  giraffe, groundhog, flamingo, cheetah, dragon `kind0` (unstarted) weight 20.
- `D` at the start (night to day edge) applied morning appetite: panda H98 T99 to H25 T30. Everything below followed from that.

## 1.3 Drift: PASS

Keys (panda, kid): `x` x4 (22..28), a fifth `x` (refused at H100), `F`, `x` x2 (30, 32), `i`, `F` x4 (2 s apart), `i`. `night0`, `at=home` all the way.

```
[care] state  H100 T49 F100 C85 poop1 weight32 w1.14 ... night0 tucked0 at=home emo=happy      <- before
[care] +1h    H81 T21 F84 C70 poop2 weight31 w1.14 ...
[care] change H81 T21 F84 C70 poop2 weight31 w1.12 ...
[care] +1h    H62 T0  F68 C55 poop3 weight31 w1.12 ...
[care] +1h    H44 T0  F53 C40 poop4 weight30 w1.12 ...
[care] change H44 T0  F53 C40 poop4 weight30 w1.11 ...
[care] +1h    H25 T0  F37 C25 poop4 weight30 w1.11 ...
[care] state  H25 T0  F37 C25 poop4 weight30 w1.11 ... night0 at=home emo=thirsty              <- after
```

Expected 2 lower, observed 32 to 30 (steps at the 1st and the 3rd `F`; the carried accumulator already held ~1.25 h from the earlier
`F` and real time). I went to 32, not 30, because 4.3 wanted ~32 in one climb. Hunger never needed a second `F` (panda started at H25).

## 4.3 Weight shows on the device: PASS (serial part)

Start: weight 12, `w0.89` (bodyWidth(12) = 0.8875). Each `x` one `--keys` entry 2 s apart; `w` below is the `[care] change` line
(it is the applied width target; `snack` lines print the stale one). Expected = `care::bodyWidth(weight)` from `src/core/care.cpp`.

| weight | change w | bodyWidth | | weight | change w | bodyWidth |
|---|---|---|---|---|---|---|
| 14 | 0.93 | 0.9250 | | 30 | 1.11 | 1.1111 |
| 16 | 0.96 | 0.9625 | | 32 | 1.14 | 1.1389 |
| 18 | 1.00 | 1.0 | | 34 | 1.17 | 1.1667 |
| 20 | 1.00 | 1.0 | | 36 | 1.19 | 1.1944 |
| 22 | 1.00 | 1.0 | | 38 | 1.22 | 1.2222 |
| 24 | 1.03 | 1.0278 | | 40 | 1.25 | 1.25 |
| 26 | 1.06 | 1.0556 | | drift 31 | 1.12 | 1.1250 |
| 28 | 1.08 | 1.0833 | | | | |

Swap (panda at weight 30), `-` to the duck, `i`, `s` back, `i` (the unstarted animals were avoided on purpose: a swap to an
unstarted animal turns it into an Egg and writes its life record):

```
[swap] now duck
[care] change H100 T80 F100 C70 poop2 weight23 w1.01 ...      (duck's own: bodyWidth(23) = 1.0139)
[care] state  H100 T80 F100 C70 poop2 weight23 w1.01 ...
[swap] now panda
[care] change H25 T0 F37 C25 poop4 weight30 w1.11 ...          (panda's width is back)
[care] state  H25 T0 F37 C25 poop4 weight30 w1.11 ...
```

Play from weight 40, `p` x3 (3 s apart): weight 39 w1.24, 38 w1.22, 37 w1.21 (each 1 lower, each narrower).

Reboot (`--reset`, after `[save] write panda` followed the last change; `i` 24 s after boot):

```
[save] v2 5 panda H74 T98 F100 C65 poop0 w37 ...
[care] catch-up boot: last-seen 1796506990 gap 9s -> world 0s
[care] caught up H74 T98 F100 C65 poop0 weight37 w1.00 ...     (prints before the width is applied, as noted in 4.2)
[care] state     H74 T98 F100 C65 poop0 weight37 w1.21 ... night1 tucked0 emo=sleepy
```

Weight 37 and w1.21 = bodyWidth(37) (1.2083) after the reboot. The on-screen look (smooth widening, head unchanged) is not judged here.

## 5.1 Frame time: OPEN (no grown-up on this board); kid-stage numbers below

Why no grown-up: panda is stage 2 (kid, body 0.70), duck stage 1, the other five are unstarted (a swap to one turns it into an Egg,
`syncEggScreen`). No debug key calls `pet_view::toggleBaby`, and `g` was off limits. So every number here is the **kid panda**
(`[rig] sweep ... (grown-up)` only reflects the debug baby flag, not the stage). A kid draws every part scaled (`pet_rig.cpp`: plain
blits only at exactly 1.0), so even its "w1.00" is a transformed draw. That is NOT the case the spec describes: a grown-up at 1.0
(plain blit) widened to 1.25 (the biggest part, full size, transformed). That jump is the risk of design D7 and it is untested.

What the lines are (`pet_view::debugStats`): `ms avg` = the whole LVGL refresh (render + flush) of the refreshes that drew; `pet parts` =
the rig's own draw inside it. Today is 12-05, so the snow decor is on: the scene alone costs ~15-17 ms (pet hidden with `a`). Method: `w`
(10 s sweep), frame-weighted mean of the 3 s windows inside the sweep (the one window that ended just after `w` was sent, mostly idle,
is dropped). Baseline = same scene, pet hidden (`a`), idle, windows after the first. Pet cost = whole minus baseline (the glow-up convention).

| case (kid panda) | whole refresh | pet parts | baseline (pet hidden) | pet cost | worst window |
|---|---|---|---|---|---|
| weight 20, w1.00, snow | 31.2 ms (30.9 in a first run) | 8.4 (7.8) | 16.7 (17.4) | 14.5 (13.5) | 33.1 |
| weight 40, w1.25, snow | 32.2 ms | 8.0 | 15.2 | 17.0 | 34.4 |
| weight 40, w1.25, snow, profiler `0` on (the task's literal `0` then `w`) | 33.9 ms | 7.8 | n/a | n/a | 36.0 |
| weight 40, w1.25, decor off (`1`; profiler hooks still installed) | 21.2 ms | 6.7 | 9.8 | 11.4 | 22.2 |

Raw windows (frames, avg ms, pet parts avg), sweep windows:

```
w1.00 snow   : 65 30.7 7.8 | 63 33.1 9.9 | 67 29.8 7.5      baseline 83 15.6 | 84 17.3 | 83 17.1
w1.25 snow   : 62 33.1 7.9 | 66 29.4 7.1 | 60 34.4 9.1      baseline 83 15.5 | 84 14.1 | 83 16.1     (+ the dropped pre-sweep window 72 24.8 5.8)
w1.25 prof on: 62 31.0 6.7 | 54 36.0 8.6 | 56 35.2 8.1      ([prof] reports 30.0 / 36.6 / 35.5 ms for the same windows)
w1.25 no decor: 74 20.1 5.3 | 72 21.2 6.9 | 74 22.2 7.8     baseline 83 9.9 | 81 8.7 | 82 10.7
```

Reading it (kid stage only, so a data point and not a verdict):
- Widened limit (33 ms), whole refresh: 32.2 ms profiler off, 33.9 ms with the profiler on (the profiler hooks add overhead; the
  headline is the profiler-off number because that is the real cost). Either way a snowy scene sits at the limit (worst window 34.4 /
  36.0 ms), with 1 ms or less to spare. 21.2 ms without the snow. The pet's own part is 8.0 ms, its full cost 17.0 ms.
- Kid w1.00 to w1.25: pet parts 8.4 to 8.0, whole 31.2 to 32.2, pet cost 14.5 to 17.0: within window noise (+-1.5 ms). This compares
  scaled with scaled; it does not say what widening costs a grown-up that starts from plain blits.
- Plain limit (20 ms, grown-up as cut): NOT MEASURED. The kid's 31 ms whole refresh at w1.00 is not a test of it (a kid is not a grown-up
  and the 16.7 ms snow scene alone is most of it). Same open question as the glow-up note (`2026-12-04-glow-up/overnight-log.md`,
  pet-parts-rig/6).
- Not measured: a grown-up at w1.00 or w1.25, and w1.00 with decor off.
- The design's fallback (body slot nearest-neighbour, or max width 1.2) was not applied; whether it is needed is undecided until a
  grown-up is measured. No code was touched.
- To close 5.1 the maintainer has to pick one: allow `g` on a named animal (a life day is permanent), or bind a key to
  `pet_view::toggleBaby` (RAM-only grown-up proportions, a one-line debug change), then re-run weight 20 and weight 40 sweeps.

## 5.1 grown-up (Y key)

Firmware: `30e51bc` plus the uncommitted `Y` key (`pet_view::toggleBaby`) in `src/main.cpp`, flags `-DDEBUG_KEYS -DPOWER_NO_SLEEP`.
Every sweep below was preceded by `Y` `Y` (2 s apart) with `[rig] proportions -> baby` then `[rig] proportions -> grown-up`
confirmed in the log, after the last swap or reboot. Same method as the kid table: `w` (10 s sweep), profiler off, whole refresh and
pet parts from the `[rig]` windows between `sweep 10000 ms` and `sweep done`, frame-weighted, the first window of each sweep dropped
(it starts before the sweep and reads near idle). Baseline = same scene, pet hidden (`a`), windows after the first. Pet cost = whole - baseline.
`~9` (no-star mode) was on before the duck's `p`, so no grove star was credited.

Panda (grown-up proportions, body 1.0), panda weight 40 reached by `D` + `x` x2 (37 to 39 to 40: `[care] change ... weight40 w1.25`), later 22 by `p` x18 (`weight22 w1.00`):

| case | whole refresh | pet parts | baseline (pet hidden) | pet cost | worst window |
|---|---|---|---|---|---|
| panda grown-up, weight 40, w1.25, snow | 46.9 ms (44.0 in a run with a "wish drink" bubble) | 10.1 (9.9) | 17.6 | 29.3 (26.4) | 48.4 |
| panda grown-up, weight 40, w1.25, decor off | 29.8 ms (only 2 windows; 27.7 counting the first) | 6.9 | 9.6 | 20.2 | 31.2 |
| panda grown-up, weight 22, w1.00, snow | 43.7 ms | 7.4 | 18.8 | 24.9 | 51.1 |
| panda grown-up, weight 22, w1.00, decor off | 29.3 ms | 5.9 | 9.4 | 19.9 | 34.7 |
| duck grown-up, weight 22, w1.00, snow (23 to 22 with `p`) | 32.6 ms | 5.5 | 22.2 | 10.5 | 40.0 |
| duck grown-up, weight 22, w1.00, decor off | 20.1 ms | 4.0 | 12.8 | 7.3 | 20.9 |

Raw sweep windows (frames, avg ms, pet parts avg); the first of each list is the dropped one:

```
panda w1.25 snow  s1 (wish bubble): 67 30.2 5.5 | 50 46.4 10.0 | 57 39.6 8.8 | 50 46.7 11.0      baseline 83 16.0 | 82 18.1 | 82 18.7
panda w1.25 snow  s2 (after d)    : 61 34.5 6.9 | 51 44.9 9.4 | 48 48.4 10.8
panda w1.25 snow  s3              : 60 35.3 7.6 | 49 46.4 9.6 | 48 47.9 10.8
panda w1.25 decor off             : 71 23.9 5.5 | 64 28.5 6.7 | 63 31.2 7.1                        baseline 83 10.3 | 82 8.9 | 82 9.6
panda w1.00 snow  s1              : 59 36.8 6.4 | 55 40.8 7.4 | 47 51.1 7.9                        baseline 81 18.8 | 80 18.3 | 83 19.2
panda w1.00 snow  s2              : 62 33.2 5.9 | 55 41.4 7.2 | 53 42.6 7.1
panda w1.00 decor off             : 76 17.5 3.1 | 65 28.7 6.0 | 57 34.7 6.5 | 67 25.3 5.2        baseline 83 8.8 | 83 9.7 | 83 9.6
duck  w1.00 snow  s1              : 61 35.9 5.8 | 56 40.0 6.6 | 70 29.4 5.6
duck  w1.00 snow  s2              : 67 31.9 4.4 | 66 31.1 5.5 | 64 33.7 5.0 | 68 30.4 4.9        baseline 79 21.9 | 81 20.4 | 80 22.3 | 78 24.1
duck  w1.00 decor off             : 79 20.6 4.2 | 80 19.3 3.7 | 78 20.9 4.4                        baseline 83 14.2 | 82 12.8 | 83 11.6 | 83 12.6
```

Window noise is large (one sweep's windows range 40.8 to 51.1), so differences under ~4 ms between rows are not significant.
Thought bubbles ("dream", "wish") came and went during some sweeps; the pet-hidden baseline has none.

Verdict against the spec limits (all measured while the synthetic finger steers the eyes):

- **Widened grown-up, 33 ms limit (panda w1.25):**
  - whole refresh: 44-47 ms with the snow decor, so OVER; 29.8 ms with decor off (two windows), under.
  - pet cost (vs pet hidden): 26-29 ms with snow, 20 ms without: under 33 either way. Pet parts 6.9-10.1 ms.
- **Plain grown-up, 20 ms limit (panda w1.00):**
  - whole refresh: 43.7 ms with snow, 29.3 ms with decor off: OVER either way.
  - pet cost: 24.9 ms with snow (over), 19.9 ms without (at the limit). Pet parts 5.9-7.4 ms.
  - The scene alone is 18.8 ms (snow) / 9.4 ms (no decor), so the whole-refresh figure cannot meet 20 ms in December.
    The same gap showed in the glow-up run (grown-up panda 36 ms whole refresh).
- **What widening costs:** panda w1.00 to w1.25 on the same animal and scene: whole refresh 43.7 to 46.9 (snow) and 29.3 to 29.8 (no decor),
  pet parts 7.4 to 10.1 (snow) and 5.9 to 6.9 (no decor), pet cost 24.9 to 29.3 and 19.9 to 20.2. So widening adds roughly 0.5-4 ms,
  close to the window noise; most of the grown-up cost is there at w1.00 already and is not from this change.
- **Animal spread:** the duck as grown-up at w1.00 is far cheaper than the panda (32.6 ms whole, pet cost 10.5 ms with snow; 20.1 ms whole,
  7.3 ms pet cost without decor). The 20 ms plain limit is met by the duck only without the snow, and by whole-refresh only there.
- No code was changed and no fallback applied. Whether the plain 20 ms limit should be read on the pet's own cost, on a pet-hidden
  baseline, or with decor off is for the maintainer; by whole refresh in December neither limit is met by the panda.

## State left on the board (after the Y-key runs)

Final reboot: `--reset`, `i` then `b` (tuck-in, a `[save] write` followed), then `i`: panda `weight22 w1.00 H100 T80 F100 C65 poop0 tucked1`
(night, asleep). Proportions are back to the kid stage after the reboot (`Y` is RAM only; so are decor off and no-star mode).
Weights: panda 12 at the start of the session, 37 after the first round, now **22**; duck 23 now **22** (one `p`, no star credited, H99 T79 F99 C70
in the save); giraffe, groundhog, flamingo, cheetah, dragon 20 and still unstarted. The board runs the `-DDEBUG_KEYS -DPOWER_NO_SLEEP` build
with the uncommitted `Y` key and needs a normal reflash.
