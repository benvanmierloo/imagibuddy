# per-day-school-times: device checks

Not run yet. Stories 1–3 are host-verified only: `bun native` and `bun compile` pass.
The dev board is shared with the `setup-deep-sleep` session. Take it only after that session says "board: free".
Check 4.1 needs the board to still hold a complete **v1** settings blob (284 B). That means flashing this branch before any save on it.

**Order on the shared board.** Run 4.x only after `setup-deep-sleep` is completely finished.
- The first save here writes a v2 blob, which that branch's firmware ignores (it opens first-time setup).
- 4.3's `bun erase` wipes the pets.

## Open

- **4.1 Upgrade without loss.** Flash a board holding a v1 blob (`bun upload`, NVS kept). Expect:
  - `[setup] settings: v1 upgraded`, straight to the pet, Wi-Fi and name kept;
  - `[care]` lists the old window on every school day;
  - Settings shows that window on every row.
  - Then change one day and save. The next boot reads a 308 B v2 blob, with no "unknown blob" and no first-time setup.
  - **Make the window non-default first.** The `.env` `SETUP_SKIP` seed stores no school times, so a seeded v1 blob upgrades to the compiled 08:30–15:30 and the check proves little. On the old firmware, save e.g. 08:15–15:45 via Settings first, then flash this branch.
  - **Exercise the flag-only write too.** After the upgrade and before any save, trigger a `setFlag` write (e.g. holiday on/off, or the seeded flag) and reboot. Expect no "unknown blob": the RAM header was already stamped v2.
- **4.2 Wednesday half day.** `SCHEDULE_FROM_BUILD` gives every day the same times, so this needs a save through the page (a phone). Set Wednesday's end a few minutes ahead in Settings and save. Expect:
  - the pet goes to school and comes home at Wednesday's own end;
  - dark: `[power] timer … (edge)` lands on that end;
  - reopening Settings shows Wednesday's times.
- **4.3 Fresh setup.** Run `bun erase`, which wipes NVS, then first-time setup without opening the optional section. Expect `[care] school days=0x3E Mon 08:30-15:30 … Fri 08:30-15:30`.
- **3.2 `cfg.json` size.** Read the size log while the page loads.
  - The reserve is now 1536 B, not 1024. With 16 scan results of long names the JSON can reach ~1.5 KB, and it was ~1.4 KB before this change. Typical is ~1 KB.
  - Check it stays under 1536 and that heap is fine (`h` key in setup mode).
- **3.3 Phone.** Open the page on a phone (iOS Safari and Android Chrome if possible). Expect:
  - seven rows that each fit on one line;
  - an unticked day greys out its times and keeps them;
  - NL/EN switching relabels the rows and the Begint/Eindigt header.
  - Only desktop Chrome at 320/360 px was checked, in a 24 h locale.
