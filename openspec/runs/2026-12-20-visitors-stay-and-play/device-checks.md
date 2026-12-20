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
