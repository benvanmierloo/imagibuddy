# visitors-stay-and-play: device checks

Board: the child's CYD (ESP32-32E), USB on `/dev/cu.usbserial-140`, run on 2026-12-20 from about 21:30 to 21:45
local. The raw logs are next to this file; `tools/serial_capture.py` redacts the household details (checked again
by hand: no Wi-Fi name or password, no coordinates, no LAN IP, no child name or birthday in any of them). The pet
names are in the `[life]` lines, as in the earlier runs' logs. The logs carry a stray NUL byte at the
start of the first line after a reset, so `grep` needs `-a` on them.

Saves: the NVS partition (`0x9000`, `0x5000`) was read twice at 115200 baud before anything was flashed or any key
was sent, with identical hashes (`shasum`, sha1):

- `nvs-before-a.bin` and `nvs-before-b.bin`: `9c8dc4e902cac72c326aa4362fac9bd9e4294279` (both).
- A first pair read with esptool's default hard reset after each read did **not** match (`909a10ae…` and
  `4a456782…`): the firmware boots between the two reads and writes to NVS (last-seen, page bookkeeping). Reading
  with `--after no-reset` keeps the chip in the bootloader between the reads, and that pair matched. The first
  pair is kept apart (`mismatched-first-try/`) as the earliest state.

The backups are in `~/imagibuddy-backups/2026-12-20-visitors/`, outside the repo (they hold the Wi-Fi password).
The checks ran on the child's own animals (duck, panda, dragon, the dragon active), so her saves must be written
back afterwards: this run changed the dragon's today record (scene, met flag), its care state (morning appetite,
a meal and a drink, two stars) and `last-seen`. The restore is left for the end of the session.

Build: `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP" pio run -e esp32dev -t upload` from a clean worktree
at `af4b0ec` (Story 1), `.env` linked in, flashed at 460800 baud (hash of data verified). RAM 20.6 %, flash 79.4 %.
Network time synced (`[daynight] time = 2026-12-20 21:34:36 local`). The checks ran at night (21:34, night window
20:15-07:00, the pet asleep), so `D` forced the day after each boot; `D` is RAM only and a reset goes back to the
real clock. Nobody touched the screen for these logs: synthetic taps and debug keys only.

## 1.4 The visitor stays, and a restart keeps it

- `00-scout.log`: boot (`--reset`) and `i`: the dragon active, `[today] dragon day=20807 scene=bird … flags=0x7
  (met 1 …) (boot)`, `[care] boot at night: asleep at once`, room 2 (the Grove).
- `01a-day-and-scene.log`: no reset. `D` → `[care] forced day`, `[care] morning appetite H25 T30`,
  `[bubble] wish food`; `f` and `d` → the two wishes done (`star meal`, `star drink`). `{` →
  `[today] DEBUG: scene -> hedgehog (not met) (not one of this world's visitors)`. The dragon's world (the peaks,
  `Biome::visitors` 0x0F) has butterfly, ladybug, snail and bird only.
- `01-visitor-three-taps.log`: no reset (no `rst:` line). `{` five times (frog, wet, wind, butterfly, then
  `scene -> ladybug (not met)`; the frog is not this world's, the wet and wind days showed `weather snow` and
  `weather wind` and ended). The ladybug has a ground lane, so the thought cloud (218,63) cannot take the tap (the
  finding in the earlier run's log 12). Then `~6` three times, 8 s apart:

  ```
  [grove] debug tap visitor at 30,172
  [grove] press visitor -1 at 30,172
  [today] visitor ladybug: its move at 16,162
  [today] visitor ladybug met (first today)
  [today] dragon day=20807 scene=ladybug idea=memory flags=0x7 (met 1 done 1 told 1) … (visitor met)
  [today] dragon meets the ladybug at 30,172: its move, hearts
  [grove] debug tap visitor at 40,172
  [today] visitor ladybug: its move at 26,162
  [today] dragon meets the ladybug at 40,172: its move, hearts
  [grove] debug tap visitor at 16,172
  [today] visitor ladybug: its move at 3,162
  [today] dragon meets the ladybug at 17,172: its move, hearts
  ```

  Counts in the file: `met (first today)` 1, `(visitor met)` 1, `visitor ladybug: its move` 3, `says goodbye` 0, `: gone`
  0. The ladybug was still there, and tappable, 16 s after the first tap (before this change it left 3 s after it).
- `02-restart-still-there.log`: `--reset`. At boot, from the save:
  `[today] dragon day=20807 scene=ladybug idea=memory flags=0x7 (met 1 done 1 told 1) … (boot)`, then
  `[daynight] … phase=NIGHT`, `boot at night: asleep at once`. `D` → `forced day`, `morning appetite`,
  `[bubble] wish food`; then `~6` twice (9 s apart), the ladybug in the Grove again:

  ```
  [grove] debug tap visitor at 45,172
  [today] visitor ladybug: its move at 30,162
  [today] dragon meets the ladybug at 44,172: its move, hearts
  [grove] debug tap visitor at 16,172
  [today] visitor ladybug: its move at 3,162
  [today] dragon meets the ladybug at 17,172: its move, hearts
  ```

  Counts: `met (first today)` 0, `(visitor met)` 0, `its move` 2, `not shown` 0, `says goodbye` 0, `: gone` 0.
  So a met visitor survives a restart and keeps playing; no tap writes `FLAG_MET` again.
- `03-goodbye-key.log`: no reset, same boot. `/` → `[today] visitor ladybug says goodbye (debug)`, then
  `[today] visitor ladybug: gone` (it left by its nearest edge); `~6` → `[grove] debug tap visitor: not shown`; `/`
  again → `[today] DEBUG: no visitor to say goodbye (none due today (or it already said goodbye))`. The wave
  itself is only on the screen: the log has the goodbye and the `gone`, nothing between them.

## Beyond 1.4: the night goodbye

- `04-night-goodbye.log`: no reset. `{` → `scene -> snail (not met)` (clears the debug goodbye); `~6` → `its move`,
  `visitor snail met (first today)`, `(visitor met)` (the first tap of the new scene, as it should); `N` →
  `[care] forced night`, `[today] visitor snail says goodbye (night)`, `[today] visitor snail: gone`; `D` →
  `forced day`, `morning appetite`; `~6` → `not shown` (the RAM latch keeps it gone for the day; `D` does not bring
  it back, a `{`, a new day, a swap or a restart does).

## Result

1.4 passes: three taps, one `met (first today)` and three `its move`, no leave; after a restart the met visitor is
still in the Grove (`met 1` at boot, `its move` on a tap, no second `met`); `/` makes it say goodbye and leave
(`says goodbye (debug)`, `gone`), and `~6` then reports `not shown`. The night goodbye line was seen too.
No crash and no unexpected reboot in any capture (the only `rst:` is each `--reset`'s own, in `00` and `02`).

## Left for a real finger and eyes

- That the goodbye reads as a wave and a walk off the screen (the logs only show its start and the `gone`).
- That the staying visitor wanders on without crowding the pet or the flower and ball (the log shows only the taps).

## 3.2 The front twin: heap at boot, and the moment on the board

Build: the working tree after task 3.2 (Stories 1 and 2 committed, 3.1 and 3.2 not yet), `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS
-DPOWER_NO_SLEEP"`, flashed over USB. Run at about 22:00 local, at night (so `D` before the taps). No erase, no
restore; the debug build is left on the board.

Heap at boot (`[heap]` lines; the task says `[mem]`, the firmware logs `[heap]`). To isolate the twin, the same tree
was flashed twice: once with `visitor_view::buildFront` returning at once (a temporary `#ifdef`, removed again), once
as it is.

| `[heap]` free | `02` (af4b0ec) | `05-heap-boot-no-twin.log` | `06-heap-boot-twin.log` |
|---|---|---|---|
| boot | 265764 | 265732 | 265732 |
| rig attached | 111104 | 111072 | 111072 |
| foreground objects | 98080 | 98052 | 97952 |
| objects built | 75780 | 75760 | 75660 |
| first frame | 74604 | 74584 | 74484 |

The twin (one `lv_image`) costs exactly 100 B (`rig attached` → `foreground objects`: 13020 B without it, 13120 B
with it). Against Story 1's build the whole change is 120 B less at the first frame (32 B less static RAM at boot
from Stories 2 and 3.1's code, the 100 B twin): within the 200 B budget.

`07-moments.log` (`--reset`, 105 s, keys only): `D`, `f`, `d`, then on the snail day `~6` → `[today] visitor snail
moment: from 21,158 to its spot 22,158 (twin on; pet x 48-175, head 114,40 half 37)`, `visit snail start: reach -48`,
`arrived`, `[rig] visit snail: 48 frames, avg 65.0 ms/frame`, `moment over (done): rejoins its wander`, `done`, then
`[today] visitor snail: back on its wander at 23,158 (twin off)`. `{` → bird; `~6` → the same lines for the bird
(`from 5,152 to its spot 28,156`, `avg 82.5 ms/frame`, `back on its wander at 2,156 (twin off)`).

- Room change mid-moment: `~6`, then `]` 1.3 s later → `[rooms] 2 -> 3` and at once (inside the room change)
  `[today] visitor bird: left the Grove mid-moment, twin off`; the next pass `moment over (cut short (room changed)):
  it had left its moment already`, `visit bird cut short (room changed)`. `[` back: the next `~6` starts a moment again
  from its wander (`from 24,156`).
- Night mid-moment: `~6`, then `N` 1.4 s later → `moment over (cut short (night)): rejoins its wander`, `visit bird
  cut short (night)`, `[today] visitor bird says goodbye (night)` on the same pass (the goodbye waits for the rejoin),
  then `back on its wander at 16,156 (twin off), now its goodbye` and `[today] visitor bird: gone`.
- `D`, `{` five times to the butterfly: `moment: from 259,49 to its spot 229,50 (... pet x 144-271, head 208,40 ...)`,
  `reach +48`, `avg 75.9 ms/frame`, `back on its wander at 254,45 (twin off)`. `{` → the ladybug: `from 8,162 to its
  spot 26,162`, `avg 73.2 ms/frame`, `back on its wander at 5,162 (twin off)`.

No crash, no `rst:` but the capture's own reset; the `minute` heap line after the moments reads free=72736.
The log shows the swaps and the poses at the start and the end; that the twin draws in front of the pet, that only
one image is ever seen and how the hedgehog and the frog look (not this world's visitors) are left for the sim (3.3)
and 4.1.

`08-taps-mid-moment.log` (same build plus a one-line fix: another kind mid-moment hides the visitor until its first tick;
`--reset`, 62 s; the ladybug day, met). Three earlier tries are not kept: the network time failed at boot
(`time sync failed`), and the dev build's clock-unknown nap (20 s untouched; synthetic taps don't count as a touch)
put the pet to sleep at the first tap, so the visitor hid (`debug tap visitor: not shown`).

- A tap on the visitor in the play window (`~6` 1.5 s into the moment, the ladybug at 57,130, on the pet's side):
  `[grove] debug tap visitor at 57,130`, then nothing: no `press visitor`, no trick, no cut; the moment ran on to
  `done`. The twin is not a press target (the press lands on whatever is under it), which is harmless here since a
  tap during its own moment does nothing anyway; `[grove] tap <kind>: playing with it already` only shows when the
  press finds a Grove tap target under the visitor.
- A tap in the rejoin (`~6` 3.3 s after the start): `press visitor -1 at 75,80` (a Grove target under it) and
  `moment: from 56,85 to its spot 29,162` with no `back on its wander` before it: a new moment straight from the
  rejoin, from where it was.
- `/` during a moment (1.2 s in): `[today] visitor ladybug says goodbye (debug)`, the next pass `moment over (cut short
  (the visitor left)): it had left its moment already`, then `back on its wander at 31,162 (twin off), now its
  goodbye` and `gone`.
- Frame times: full ladybug moments 75.8, 86.4 and 78.4 ms a frame; the cut one 95.3 ms.

Runtime heap: `[heap] minute` (a minute after boot, so it depends on what the run did): `04` (af4b0ec) 73256, `07`
72736, `08` 72996 (minfree 69824 / 69448 / 69588). No like-for-like baseline: the 100 B twin and the 32 B of static
RAM explain about half of `08`'s 260 B; the rest is what each run had going at that minute.

Not seen on the board: the hedgehog and the frog (not in the dragon's world).

## 4.1 and 4.2: every kind's moment, and the taps that only do the move

Build: HEAD `7812e5b` (the moment, the front twin and the body-based spots; Stories 1 to 3 all committed), clean tree,
`PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP" pio run -e esp32dev -t upload --upload-port /dev/cu.usbserial-140`,
hash of data verified. Run on 2026-12-20 from about 23:00 to 23:10 local, at night, so `D` forced the day (the one
`--reset` of this run is the scout's; the later captures run on without a reset, so the forced day and the clock hold,
and each starts with `h`, a key that counts as activity). Network time synced (`[daynight] time = 2026-12-20 22:59:38
local`). The NVS backup is the one from the top of this file; no erase, no restore, no gift upload, and the debug build
stays on the board. Nobody touched the screen: synthetic taps (`~6` the visitor, `~2` the pond) and debug keys only.
They go through LVGL's real pointer path, but they are not a finger: the finger tap and the "does the frog's leap look
jumpy" judgement are left for the maintainer's eyes (4.3).

Side effect to undo with the restore: `F` ages **every** animal, so the scout's two `F` and the eight more below (to
bring Fun down again) left the duck and the panda at every need 0, four poops and sick (`[herd] +1h 4 duck H0 T0 F0 C0
poop4 sick1`, the panda the same). The dragon (the active animal) was fed, given a drink and a bath, and ended well
(`sick0`, H69 T55 Fun 100, Hygiene 35 with a `wish clean` bubble). The saves also carry the debug scene changes of
`{` and `last-seen`.

Logs (all `grep -a`; every one has `rst:` 0 times, except the scout's own `--reset`; no `[lv-assert]`, `Guru`, `abort`):

- `09-scout.log`: `--reset`, `D`, `i`, two `F`. The dragon: scene ladybug, met. The state after: H0 T0 Fun 67.
- `10-eating-and-room-change.log`: 4.2, eating and the room change.
- `11-unlock-visit-and-tap.log`: 4.2, the tap during an unlock visit, plus two undisturbed pond visits.
- `12-kinds.log`: 4.1, ladybug, snail, bird, hedgehog, frog (each: `F`, `f`, `d`, then `~6`; the butterfly's `~6` here
  hit the wish bubble, see below).
- `12a-bath-and-back.log`: `]` back to the Grove, a bath (`c`, `%`) to clear the wish; no taps.
- `13-butterfly-frog.log`: 4.1, the butterfly twice, then the frog twice more.

Privacy: logs 09 to 13 were checked as the earlier ones were: no value of `.env` (Wi-Fi name and password, coordinates,
time zone) appears in any of them, no dotted-quad address, and the only child line is the tool's redacted `[setup] child
name '<child>', birthday set <dd/mm>` (log 09). The pet names are in the `[life]` lines, as before.

### 4.1 Each kind's moment

Per kind (`{` forced it; the pet awake, home and free in the Grove; `F` first so Fun was below 100). Each kind logged the
whole chain, in order: `[grove] debug tap visitor at X,Y`, `[grove] press visitor`, `[today] visitor <kind> moment: from
... to its spot ... (twin on; pet x ..., head ..., body ...)`, `[grove] visit <kind> start: reach ..., Fun a -> b`,
`arrived`, `[today] visitor <kind>: back on its wander at X,Y (twin off)`, `[rig] visit <kind>: frames ...`,
`[today] visitor <kind> moment over (done): already on its way back`, `[grove] visit <kind> done`. The visitor was
tappable again afterwards (the next kind's `{` and the later samples of the same kind).

| kind | log | reach | Fun a -> b | from -> its spot | back on its wander | `[rig] visit` frames, ms/frame | renders (avg, max ms) |
|---|---|---|---|---|---|---|---|
| ladybug | 12 | -48 | 88 -> 100 | 23,162 -> 43,162 | 22,162 | 38, **82.4** | 39 (64.2, 124.1) |
| snail | 12 | -48 | 87 -> 100 | 25,158 -> 38,158 | 26,158 | 46, **67.5** | 47 (49.5, 103.9) |
| bird | 12 | -48 | 88 -> 100 | 24,156 -> 45,156 | 24,156 | 42, **74.6** | 42 (58.2, 107.2) |
| hedgehog | 12 | -48 | 87 -> 100 | 6,158 -> 38,158 | 16,158 | 42, **74.0** | 43 (56.0, 112.0) |
| frog | 12 | -48 | 88 -> 100 | 6,156 -> 41,156 | 6,156 | 35, **89.1** | 36 (69.5, 112.5) |
| butterfly | 13 | +47 | 87 -> 100 | 238,50 -> 230,50 | 243,45 | 43, **72.5** | 42 (56.5, 122.6) |
| *unlock: pond* | 11 | +48 | 99 -> 100 | | | 55, **56.7** | 49 (47.0, 103.5) |

More samples of the same code, to see the spread (ms/frame, frames): ladybug 84.4 (37), 87.1 (36), 75.9 (41); frog 89.9
(35) and 84.2 (37); butterfly 76.0 (41); pond 64.9 (48) and 64.9 (48, the one with the `~6` in it, see 4.2). A moment
visit runs 67 to 90 ms a frame, an unlock visit 57 to 65 (the pond's three: mean 62.2). Against that mean, per kind:
snail 67.5 (+5, on par), butterfly 72.5 and 76.0 (+10 to +14), bird 74.6 and hedgehog 74.0 (+12), ladybug 75.9 to 87.1
(four samples, mean 82.5, +20) and frog 84.2 to 89.9 (three samples, mean 87.7, +25, about 40 % more). So the moment is
close to an unlock visit for the snail, bird, hedgehog and butterfly, and **not clearly close for the ladybug and the
frog**: that call is the maintainer's. The render max is 104 to 133 ms for the moments against 92 to 111 for the pond.
The frog's per-render times (`[rig]   renders (key:ms)`, key = the visit's key index) of its three visits, through the leap
(the slowest renders fall at keys 2 to 5 and 15 to 18; I did not map the keys to the hops):

```
12: 255:30 0:86 1:78 1:39 1:27 2:90 3:108 3:63 4:110 5:87 5:79 6:77 6:82 7:94 8:65 8:44 8:21 9:70 9:36 9:61 10:69 10:69 11:88 11:58 12:68 12:59 13:77 14:67 15:112 15:59 16:95 17:101 17:39 18:87 19:53 19:34
13: 255:43 0:89 1:101 1:73 2:86 3:113 4:96 4:38 5:54 5:70 6:74 6:71 7:93 7:52 8:60 8:51 8:37 9:70 9:71 10:71 10:65 10:69 11:66 11:68 12:62 13:57 14:68 14:39 15:115 15:43 16:100 17:96 17:43 18:84 19:73 19:51
13: 255:44 0:115 1:100 1:92 2:105 3:102 4:132 5:78 5:73 6:72 6:73 7:69 7:69 8:56 8:46 8:19 9:53 9:59 9:34 10:48 10:25 10:45 11:69 11:40 11:43 12:56 13:57 13:63 14:55 14:37 15:82 15:53 16:96 17:91 17:42 18:85 19:62 19:37
```

No numbers were changed (`MOMENT_STEP_MS` is still `critter::STEP_MS`,
100 ms); the frog's frames (84 to 90 ms) are already under the 100 ms step, so the visible rate is the step's, and 50 ms
steps would only help if the frames got well under 60 ms (an inference from these numbers, not measured).

Fun: the first tap read `Fun 67 -> 92` (exactly +25, `10-...log`); every later one read a rise capped at 100 (`88 -> 100`
above), or `100 -> 100` where nothing was left to give (the butterfly's second tap, a ladybug tap in `11`): the quick-play
accounting is the same for every kind. The `F` presses between kinds were only to keep Fun below 100.

New on this board: the hedgehog and the frog (the earlier run could not show them). They are not in the dragon's world (`[today]
DEBUG: scene -> hedgehog (not met) (not one of this world's visitors)`), but forced with `{` they show, are tappable
and play the whole moment (`visitor hedgehog moment: from 6,158`, `visitor frog moment: from 6,156`); the log has no
`guessed` on any moment line (the head and body anchors were found each time).

One miss, and why: in `12-kinds.log` the first butterfly tap (`debug tap visitor at 269,66`) landed on the thought
bubble, not the visitor: `[rooms] shortcut wish clean -> 1`, `[rooms] 2 -> 1`. The dragon's Hygiene was 10 after the
`F`s (`[bubble] wish clean`, the cloud at 218,63, right of the head), and the butterfly flew under it. The bubble sits
above the visitor in the hit order (the thought cloud already noted in 1.4: there the ladybug's ground lane kept it
clear), so a wish takes a tap on a flyer that is under the cloud (the ladybug, snail, hedgehog and frog walk at y 150 to
172, clear of it; the butterfly and the bird fly at 45 to 66). `F` drains Hygiene as well as Hunger and Thirst, so
feeding alone did not clear it. A bath (`c`, `%`; `12a-bath-and-back.log`) fixed Hygiene (C 50, no wish), and
`13-...log` took the butterfly twice with no wish showing. Nothing in the log says a real finger would behave
differently; it is for the maintainer to judge (4.3).

### 4.2 The taps that only do the move

- **A tap while the pet is eating** (`10-...log`): `f` at 4 s, `~6` 0.3 s later (the meal lasts 1.05 s: 450 ms drop and
  three bites), and the same with `d` twice:

  ```
  [care] meal (f) H100 T0 F67 ...
  [grove] debug tap visitor at 35,172
  [grove] press visitor -1 at 35,172
  [today] visitor ladybug: its move at 20,162
  [grove] tap ladybug: eating, the ladybug only does its move
  [today] dragon meets the ladybug at 34,172: its move, hearts
  ```

  Three times (the meal and both drinks), each with `its move` and `only does its move`, and no `visit ... start`. The
  visitor stayed: the `~6` at 16 s, after the meal, started a moment (`moment: from 14,162 to its spot 42,162`, `visit
  ladybug start: reach -48, Fun 67 -> 92`, `done`). The `f` key eats in place (no Kitchen), and `eating` is tested before
  the room in `grovePlayRefusal`, so the Grove stays shown. Pass.
- **A room change mid-moment** (`10-...log`): `~6` at 26 s, `]` 1.3 s later:

  ```
  [grove] visit ladybug start: reach -48 (pet box x 96-223), Fun 92 -> 100
  [grove] visit ladybug arrived: head at 111,40 (start 162,39)
  [rooms] 2 -> 3
  [today] visitor ladybug: left the Grove mid-moment, twin off
  [rig] visit ladybug: 13 frames, avg 104.9 ms/frame; 14 renders, render avg 79.4 ms, max 122.5 ms
  [today] visitor ladybug moment over (cut short (room changed)): already on its way back
  [grove] visit ladybug cut short (room changed): head at 107,40 (start 162,39)
  [grove] visit ladybug back on its spot: head at 160,40 (start 162,39)
  ```

  Then `[` (`[rooms] 3 -> 2`) and `~6` at 38 s: `moment: from 17,162 to its spot 43,162` (a position on its wander, so it
  wandered on while the Grove was away or after) and a whole second moment, `back on its wander at 19,162 (twin
  off)`. Pass. One wording oddity: `moment over (cut short (room changed)): already on its way back` is the `!was`
  text of `visitEnded`; here the twin had been hidden by the room change itself (1.3 s in, before any back hop), so
  "already on its way back" is not what happened (the earlier build said `it had left its moment already`). It is only
  the log text.
- **A tap during an unlock visit** (`11-...log`): `~2` (the pond) at 18 s, `~6` 1 s later:

  ```
  [grove] visit pond start: reach +48 (pet box x 96-223), Fun 100 -> 100
  [grove] visit pond arrived: head at 210,47 (start 162,41)
  [grove] debug tap visitor at 44,172
  [grove] press visitor -1 at 44,172
  [today] visitor ladybug: its move at 31,162
  [grove] tap ladybug: on a visit, the ladybug only does its move
  [today] dragon meets the ladybug at 45,172: its move, hearts
  [rig] visit pond: 48 frames, avg 64.9 ms/frame; ...
  [grove] visit pond done: head at 158,42 (start 162,41)
  ```

  Only the move, no moment (no `visit ladybug start`, no `moment:` line), the pond visit ran to `done`, and a `~6` 8 s
  later started a normal moment. Pass.

### Result

4.1: every kind (ladybug, snail, bird, hedgehog, frog, butterfly) plays its whole moment on the board and the visitor
wanders again (`back on its wander ... (twin off)`), Fun rises as a quick play (`67 -> 92`, then capped at 100), no crash
or reboot. The frame times are in the table: close to an unlock visit's for the snail, bird, hedgehog and butterfly,
+20 to +25 ms a frame for the ladybug and the frog (not clearly close; the maintainer decides). A finger tap and the
look of the frog's leap are for 4.3. 4.2: the three
cases behave as specified (eating, room change, unlock visit), with the one log-text oddity above.

Heap: at boot `free=265732`, first frame `74448` (the `3.2` twin build: 74484; `af4b0ec`: 74604, so 156 B less, inside
the 200 B budget). Over the run the `[heap] minute` line reads 72516 to 73336
(`minfree` 69052): no sign of a leak across 13 moments and 3 unlock visits.

### Left for a real finger and eyes (4.3)

- A finger tap on each visitor (the synthetic tap goes through LVGL's pointer path but not the touch driver).
- Whether the frog's leap looks jumpy at 100 ms steps (frames are 84 to 90 ms), and whether the twin sits in front of the
  pet and beside it right for each kind and species (the sim shots cover it; the board's log cannot).
- That a wish bubble over a flying visitor taking the tap is acceptable, or the bubble should give way.

## Ending

The child's board got the gift build (`pio run -e gift -t upload`, no erase) of `59ae5a5`, so it now runs this change,
not 1.1.0. Then her NVS was written back from `nvs-before-a.bin` (`write_flash 0x9000`, `--after no_reset`) and read
again: the hash matched (`9c8dc4e9…`). A reset boot on the gift build was clean (one `rst:`, no crash) and loaded her
own records: the dragon active with `scene=bird … (met 1 done 1 told 1)`, its wardrobe and 7 stars, the duck and panda
as they were before the checks. The final boot log is kept with the backups, outside the repo.
