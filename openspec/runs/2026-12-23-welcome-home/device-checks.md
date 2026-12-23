# welcome-home: device checks

Board: a CYD (ESP32-32E) in first-time setup, with no settings and no pets saved. Its NVS was backed up first (two
equal reads, kept outside the repo). Build: `-DDEBUG_KEYS -DPOWER_NO_SLEEP`. The logs are redacted by `serial:capture`.

`01-hatch.log`: a test panda hatched and named with debug keys, then `g` to day 2 (no school on the hatch day). There
was no network clock, so school was forced with `S`.

## On serial (2026-12-23): PASS

`02-home.log`, 60 s, no restart, no crash line, no `[fx] banner queue full`. The banner's own line is
`[care] welcome home from grandma's: banner`.

| Case | Keys | Result |
|---|---|---|
| House button, Dutch | `A`, `#1` | `press 10`, `at=home`, one banner line |
| Debug key, English | `L`, `A`, `H` | `at=home`, one banner line |
| Called home in school hours | `S`, `A`, `#1` | `at=school`, no banner line |
| Home early from school | `H` | `at=home`, no banner line |
| A growing-up party is waiting | `g`, `A`, `#1`, `7`, `7` | the banner first; `7` 0.6 s later starts nothing, `7` 7 s later starts the party |

The party case used `7`, which has the same empty-queue condition as a touch, not a real touch.

## By eye (for the maintainer)

The debug build and the test panda are still on the board. Keys go through `bun monitor`; `L` switches the language.

- [ ] `A` in Dutch: "Op vakantie bij oma! Tik op THUIS" on one line.
- [ ] `A` in English: "On holiday at grandma's! Tap HOME" on one line.
- [ ] A finger on the house: the pet is back, and the banner shows once, with hearts, in both languages.
- [ ] `S`, `A`, then the house: the school message shows and no banner. Then the house again: home, no banner.

Afterwards, clean the board: it now holds a debug build that never goes dark (it drains the cell when unplugged),
the home Wi-Fi from `.env` and a test panda. `bun erase`, then `bun upload:gift`, gives first-time setup again, as it
was found. The firmware version it had before was not recorded.
