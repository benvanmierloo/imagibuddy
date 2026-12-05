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

## State left on the board

Panda (active, tucked in again with `b` after the reboot; a `[save] write` followed it): weight 12 to **37**, H74 T98 F100 C65 poop0, kid, one bath counted (one Clean
in the style counters). Duck weight 23 unchanged (loaded and saved once by the swap). The other five animals untouched (weight 20, still
unstarted). The board still runs the `-DDEBUG_KEYS -DPOWER_NO_SLEEP` build.
