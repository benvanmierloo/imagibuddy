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
