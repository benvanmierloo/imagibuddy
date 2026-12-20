# fresh-days-and-wardrobe: device checks

Board: the child's CYD (ESP32-32E), USB on `/dev/cu.usbserial-140`, run on 2026-12-20 from about 13:20 to 14:10 local.
The raw logs are next to this file; `tools/serial_capture.py` redacts the household details (the birthday greeting's
name pattern was added for this run, and `18-…` was redacted after the fact).

Saves: the NVS partition (`0x9000`, `0x5000`) was read twice before anything was flashed (identical hashes), and
the restore was rehearsed right after the flash: written back, read again, the hash matched. The checks ran on the
child's own animals (three grown-ups: duck, panda, dragon; the dragon active), and her saves are written back
afterwards, so none of the debug state below stays on the board.

Build: `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP" bun upload` at `1b80fed`. Network time synced
(`[daynight] time = 2026-12-20 13:24:27 local`). The battery read Low (17 %), so `=` faked 3900 mV to keep the plug
from taking the daydream's turn. Nobody touched the screen for these logs: synthetic taps and debug keys only.

## Update path (the first boot on the new firmware)

- `01-first-boot.log`: every existing blob loads (`[save] v2`, `[life] load v1`, `[play]`, `[grove] record v1`),
  and the new ones start fresh: `[wardrobe] fresh (no record)`, `[today] fresh (no record)`. The grown-ups own
  their earlier gifts through the wardrobe (`owned=0x00016`, `0x00026`), `ms=0`, `worn=0`. The first lit look gives
  the dragon `scene=bird idea=memory (first look)`. So installing this build keeps the child's pets and progress.

## 2.1 The wardrobe save

- `01-first-boot.log`: `[wardrobe] fresh (no record)`. `02-…`: after a reset, `[wardrobe] load v1`, same record.

## 5.3 The today save and the new-day key

- `02-restart-and-new-day.log`: after a reset, `[today] load v1` with the same `day=20807 scene=bird idea=memory`,
  no new `first look`. `&` → `[grove] DEBUG: +1 grove day -> day 20808`, then
  `scene=butterfly idea=swing … recent=bird/none/none prev=0x00@20807 (roll-over from day 20807)`.
- `03-restart-after-new-day.log`: after a reset, still `day=20808 scene=butterfly idea=swing` (no step back).

## 3.3 Milestone parties

- `04-milestone-14.log`: (one earlier `g` → day 13, not kept) `g` → `day 14`; synthetic taps (`|`) do **not**
  start the party: the party gate reads only the real finger (`s_touchDown`), unlike the reveal, which also takes
  the synthetic finger. So the touch itself is left to a real finger (below).
- `05-milestone-14-party.log`: `7` → `[life] milestone start: dragon day 14 milestone 0 -> 1`, then
  `milestone done: … pieces 0x1 (+0x1) worn 7` (flower crown). The morning dream (owed after the `&`) waited for
  the party and played after it.
- `06-restart-then-day-50.log`: after a reset `[wardrobe] … ms=1 pieces=0x1 … worn=7 (boot)`, `7` starts nothing;
  36 × `g` to day 50, `7` → `milestone 1 -> 3`, `pieces 0x7 (+0x6) worn 9` (party hat and rainbow band, the band on).

## 4.3 The wardrobe mode (no finger)

- `07-wardrobe-idle-close.log`: `[` `[` to the Bedroom, `#3` → `[bar] press 12`, `[wardrobe] heap 73196 before open`,
  `open: dragon, 12 tiles on 2 page(s), worn 9`; untouched: `[wardrobe] close (idle)`, `heap 73172 closed`
  (24 B under, within 1 KB). Choosing a tile has no synthetic tap: left to a real finger (below).

## 6.4 Today's idea

- `08-idea-swing.log`: a miss (the pet was still in the Bedroom, so `~3` hit nothing).
- `09-idea-swing.log`: `]` `]` to the Grove, the `[bubble] idea swing` showed, `*0` → `shortcut idea swing:
  already in 2`; `~3` → `visit swing start … Fun 75 -> 100`, `idea swing came true: ideas 1`, `(idea done)`,
  then `[today] idea reaction: hearts, dance on, banner happy`. `~3` again: the visit only, no reaction.
- `10a-idea-setup.log`: `)` → `ideasDone -> 6`; `(` → `idea -> treehouse (not done)`.
- `10-idea-present.log`: `~4` → `idea treehouse came true: ideas 7, a present`, `worn=11`,
  `idea reaction: hearts, dance on, banners happy + present`, `idea present: piece 11 on` (sun hat).
- `11-restart-after-present.log`: after a reset `ideas=7 … worn=11`, flags `done 1`, no reaction.
- Practice counted the swing visits as sporty (`sweatband 1`, `2`) at Fun 75 and 99: as the spec says, practice
  counts as the style counters do (4 an hour per kind, no meter gate).

## 7.2 The visitor

- `12-visitor-meet.log`: **finding.** `~6` aims at the butterfly (271,56) while a drink wish showed: the tap went
  to the thought bubble (`shortcut wish drink -> 3`) and the pet left for the Kitchen. The butterfly's air lane
  (x 236-318, y 40-85) runs through the thought cloud right of the head, which sits above it. A child tapping the
  butterfly behind a wish gets the wish.
- `13-visitor-meet.log`: `d` (the wish ends), `[` back to the Grove, `~6` → `press visitor`,
  `meets the butterfly … hearts, it leaves in 3 s`, `(visitor met)`, `leaves`, `gone`.
- `14-visitor-restart-and-profile.log`: after a reset, `met 1` at boot and `~6` → `visitor: not shown`. Frame
  profiler (`0`) in the Grove: no visitor 44.0 / 44.3 / 43.3 / 47.0 / 55.6 ms avg; `{` → ladybug (not met):
  48.3 / 46.5 / 53.6 / 41.9 / 44.2 / 49.4 ms avg. About the same.
- `15-ladybug-and-date.log`: `~6` meets the ladybug in the ground lane (46,172), `gone` after it walks off.

## 8.2 Weather

- `16-weather-rain-wind.log`: (`J` to 10 Apr, outside the snow season) `F` × 3, `{` to wet: `[grove] puddle a puddle
  at 240,171 39x10`, `[today] weather rain`; `~7` → `press puddle`, `visit puddle start … Fun 62 -> 87`, `arrived`,
  `done`; `>` → `scenery paused (room 3)`, `<` → `scenery running`; `{` → wind: `grass sway x2 (wind)`,
  `puddle none`, `weather wind`.
- `17-weather-snow.log`: `J` to 24 Dec, `{` round to wet: `a snow pile at 240,171`, `weather snow`; profiler
  40.5 / 37.7 / 43.4 / 39.2 / 50.7 ms avg; `~7` → `visit snow pile start … Fun 87 -> 100`; `A` (to grandma's), `~7`
  → `tap snow pile: not home, the snow pile only puffs`; `H`.
- The rain day itself was not profiled (`J` cycles through the birthday dates, so `18-…`'s profile ran on a January
  snow day: 34-38 ms avg). Rain uses the same particle slots, capped at 6 drops.

## 9.1 The morning dream

- `18-rain-profile-and-dream.log`: `+` (reveal pending), `&` → `roll-over from day 20808`, `prev=0x03@20808`
  (the treehouse idea done; the ladybug's met flag had been cleared by `{`), `N` `D` → morning appetite, `|` →
  `first touch of day 20809`, the reveal `Je tuin groeit! Bloemen` and its burst, then
  `[bubble] morning dream treehouse (the idea done; …)`, `told`, then `wish food`.
- `19-dream-restart.log`: after a reset, `told 1` at boot; `|` → food wishes only, no dream.

## 10.2 The other styles' accessories

- `20-care-present.log`: the dragon is a sleepyhead; `}` → `practice 0 -> 29, one short: a bath (dirty)`; `c`, `%`
  → `star bath: earned`, `practice 0 -> tiara 30 …, a present`, `style=0x1 … worn=3 (care present)`,
  `care present: banner, piece 3`, `care present: piece 3 on`.
- `21-care-present-restart.log`: after a reset `style=0x1 counts=30/5/0/0 worn=3 (boot)`.

No crash and no unexpected reboot in any capture.

## Left for a real finger and eyes

- 3.3: a real touch starts a due milestone party; the banner and the crown on screen.
- 4.3: choosing tiles (bow, restart, "nothing", swap and back), the panel's edge tiles, a locked tile's wiggle.
- 2.1 note: the rainbow band draws cleanly on the board.
- 7.2 / 8.2 notes: each visitor reads as itself at 32 px; the drops, the pile on the horizon drifts.

## With a real finger (the maintainer at the board, about 16:05-16:30)

- `22-finger-party-and-wardrobe.log`: `-` to the panda (life day 18, owed day 14). A real tap:
  `milestone start: panda day 18 milestone 0 -> 1`, `pieces 0x1 … worn 7`; the maintainer saw "Oreo is 2 weken!"
  and the flower crown. The Bedroom's hanger: `open: panda, 12 tiles`, `chose 1` `2` `4` `0` `7` `4`
  (bow, star clip, sweatband, nothing, flower crown, sweatband), `close (button)`, heap 73496 before and after;
  a second open left alone: `close (idle)`. Taps on the locked "?" tiles logged no `chose` (they only wiggle); the
  edge tiles ("nothing" at the left, the crown) chose what was aimed at; the maintainer saw every piece look right.
- `23-finger-restart-nothing-swap.log`: after a reset `worn=4 (boot)` (the sweatband kept); "nothing" chosen
  (`worn=255`), close; the maintainer swapped to the dragon and back twice, then `s` `-`: `l` still `worn=255`.
- `24-finger-band-and-visitors.log`: right after a swap (`[heap] swap: … largest8bit=5620`) the wardrobe opens fine
  (`13 tiles`, heap 73392 before, 73244 after); the rainbow band chosen and seen drawing cleanly; then `D` and `{`
  every 20 s through snail, bird, hedgehog, frog, the snow day, wind, butterfly, ladybug: every kind read as itself,
  the snow pile and the wind look right (the maintainer's eye).

All nine device checks are done. The two findings to carry: the butterfly's lane runs under the thought cloud (a tap
there goes to a showing wish, log 12), and the post-swap largest free block is only 5.6 KB (no earlier run logs it
to compare; the wardrobe still opens).
