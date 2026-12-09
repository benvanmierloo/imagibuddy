# per-day-school-times: device checks

Stories 1–3 are host-verified: `bun native` and `bun compile` pass.

**Boot on the dev board, 2026-12-09 10:32 CET** (this branch, DEBUG_KEYS; the seeded v1 blob was kept):

```
[setup] settings: v1 upgraded
[setup] settings: complete=1 seeded=1 lang=NL network=set
[care] catch-up boot: last-seen 1796808636 gap 85s -> world 21s
[care] school days=0x3E Mon 08:30-15:30 Tue 08:30-15:30 Wed 08:30-15:30 Thu 08:30-15:30 Fri 08:30-15:30  night 1200-420 (min)
```

**4.2, 4.3 and the 3.3 phone check were marked done by the maintainer on 2026-12-09 without a device run.** The notes below are kept for reference.
The dev board is shared with the `setup-deep-sleep` session. Take it only after that session says "board: free".

**Order on the shared board.** Run 4.x only after `setup-deep-sleep` is completely finished.
- The first save here writes a v2 blob, which that branch's firmware ignores (it opens first-time setup).
- 4.3's `bun erase` wipes the pets.

## Open

- **4.1 Upgrade without loss: dropped.** It is a one-time gift, so upgrade paths are not important. The v1 upgrade code stays and is covered by `bun native` only.
- **4.2 Wednesday half day.** `SCHEDULE_FROM_BUILD` gives every day the same times, so this needs a save through the page (a phone). Set Wednesday's end a few minutes ahead in Settings and save. Expect:
  - the pet goes to school and comes home at Wednesday's own end;
  - dark: `[power] timer … (edge)` lands on that end;
  - reopening Settings shows Wednesday's times.
- **4.3 Fresh setup.** Run `bun erase`, which wipes NVS, then first-time setup without opening the optional section. Expect `[care] school days=0x3E Mon 08:30-15:30 … Fri 08:30-15:30`.
- **3.3 Phone.** Open the page on a phone (iOS Safari and Android Chrome if possible). Expect:
  - seven rows that each fit on one line;
  - an unticked day greys out its times and keeps them;
  - NL/EN switching relabels the rows and the Begint/Eindigt header.
  - Only desktop Chrome at 320/360 px was checked, in a 24 h locale.
