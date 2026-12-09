# style-reveal: device checks

Board: the dev CYD (ESP32-32E), USB on `/dev/cu.usbserial-140`. The raw logs are next to this file.
Build: `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DLIFE_DEMO -DPOWER_NO_SLEEP"`, so a teen hints every 60 s and a
grown-up flourishes every 30 s. The care went through the real button path: `]`/`[` to change room, then
`#3` (a synthetic tap on button 3, QUICK in Games and SNACK in the Kitchen). The debug keys `p`/`x` skip
`careNote`, so they don't move the style counters. Nobody touched the screen.

## 3.4 Teen hint and grown-up reveal (2026-12-09, Wed ~14:13–14:21)

- `cap1-hatch.log`: reset, `E` (fresh egg), `W` (warmth 99). Boot shows school Wed 08:30–15:30.
- `cap2-name.log`: `;` (one fast tap) → `hatched panda`, `8` → `named panda: Oreo`, `V` → a school
  holiday covering today, so the pet stays home (`at=home`).
- `cap3-kid-teen.log`:
  - **Kid gives no hint:** `g g` → kid (day 3), `7` → kid party (bow). About 80 s home, happy and awake:
    no `flourish` line. `l` shows `flourish 0`.
  - **Teen hints at its leader:** `g g` → teen (day 5), `7` → teen party (star clip, gifts 0x03). With all
    counters at 0, `l` shows `flourish 1` (sparkly, the fallback). Four QUICK presses →
    `care 1 -> ... sporty 4`, `l` → `flourish 2`, then `[life] flourish style 2 (stage 3)` (the hop).
  - **The hint follows the care:** `F F F` (Hunger 55), four SNACK presses → `foodie 4` (4/18 now beats
    sporty 4/40), `l` → `flourish 4`. The next two hints are `[life] flourish style 4 (stage 3)`
    (the snack bubble), about 60 s apart (one on each side of the `l` at 272 s, both after the `i` at 206 s).
  - The gifts stay 0x03 (bow + star clip) through the teen days: no style accessory.
- `cap4-grown.log`:
  - **Grown-up reveal:** `g` → `stage g panda: 3 -> 4 (day 7, party pending)`, with style settled as 4 (foodie).
    `7` → `party start: panda stage 3 -> 4 style 4`, then `party done: ... gifts 0x23 (+0x20)` (chef hat).
    No `[fx] banner queue full`, so both banners were queued: "Oreo is nu volwassen!" and
    "Oreo houdt van snoepjes!".
  - **Grown-up flourish:** `[life] flourish style 4 (stage 4)` twice in the next ~60 s (30 s demo interval).
- No crash, no reboot across the four captures.

**Not watched by eye:** the second banner's text on screen. The serial log shows the branch ran and the
queue had room. A glance at a real grown-up party is still worth doing.

Left on the board: the demo build. The panda "Oreo" is a grown-up foodie wearing the chef hat. Today is a
test school holiday (`V`), and the other animals are not started.
