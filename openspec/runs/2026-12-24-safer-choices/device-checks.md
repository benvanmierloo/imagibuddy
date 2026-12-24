# safer-choices: checks on the board

A spare development board, esp32dev build with `DEBUG_KEYS` and `POWER_NO_SLEEP`. The finger was scripted (debug keys `\`, `_`,
`?`): it stands in for the panel and goes through the same touch code, but it has no jitter of its own. Real fingers are still
to do (see the end). Logs are redacted. Screens were checked with screen dumps, not kept here.

| Task | Checked | Log |
|---|---|---|
| 2.1 | Picker tile, wardrobe tile, a game's close button: act on lift, sliding off does nothing | `03`, `06`, `10` |
| 2.2 | The settings question reacts on lift, sliding off "Annuleren" leaves it open. Gear: a tap shows the hint, 3 s opens the question. Erase: 2 s does nothing, 3 s erases | `04`, `05`, `11` |
| 2.3 | Picker, game and wardrobe closed above a button, contact lost for 50 ms, then the finger wiggles on: nothing pressed. The gear's finger sliding onto "Openen": nothing opened. Catch follows the finger that started it | `04`, `05`, `06`, `10` |
| 2.5 | BOOK held for 2 s only reads. The animals button opens the picker with the pet awake and asleep. A read counts when the picker was open and closed again before its end, not when it ends under the picker | `03`, `12`, `13` |
| 3.1, 3.2 | No left, green yes right in the egg, settings, "Later" and name questions. A yes that starts within 0.6 s does nothing | `02`, `04`, `08` |
| 4.2 | Duck's egg at warmth 50 with one crack, back to the panda, opened again: warmth 50, one crack | `04` |
| 4.3 | Restart on the duck's egg, arrow: the panda. After `E`: "back arrow none", a tap there does nothing | `07`, `02` |
| 5.1-5.3 | Delete held empties the name, sliding off a letter types nothing, "terug" keeps the letters, yes saves. Name held 2 s: pink, then nothing. 3 s: keyboard with the current name, the arrow keeps it, yes changes it (`01`: "L" to "Lu") | `01`, `02` |
| 5.4 | A rename left open closes and stays closed; a new pet's keyboard opens again | `05`, `07` |

## Found and fixed

In `05`, pressing a game's close button and swiping off it still closed the game. While a game draws, the panel is read only
every 50 ms or so, so every sample of the swipe was more than 40 px from the one before and the glitch rule skipped them all. Now
one far sample is skipped and a second one in a row counts as a move (a native test, and `06` on the board).

In `01`, "terug", and in `02`, the second hold on the name did nothing: the script's next touch came within 100 ms of the
one before, which is held back on purpose (D3).

## Not measured

- That a rename changes only the name was read from the code (`onNamed` writes nothing else); there is no before / after log.
- The largest free block was at its lowest, 4,084 B, with the settings question over the open picker (`04`). There is no
  1.2.0 number for that moment.

## Flash and memory, against 1.2.0

| | 1.2.0 | Now |
|---|---|---|
| Flash (release build) | 3,317,804 B | 3,321,876 B |
| Static RAM (release build) | 62,948 B | 63,108 B |
| Free heap after setup, debug build | 72.9-74.4 KB (earlier logs) | 73.1-73.5 KB |
| Free heap with the picker open, debug build | 56.3-59.2 KB (earlier logs) | 56.1-57.3 KB |

## Still open, with real fingers

- Setup mode's buttons. They now act on lift too, but its debug keys call the functions directly and the scripted finger works
  only in the pet, so no touch has gone through them yet: the language, "Verder", "Later", "Annuleren", "Later", "Ja", and the
  buttons of the settings screens (serial `G`). To do before 1.2.1.
- Typing a name, sliding off a letter and holding delete on the real panel.
- Closing the picker with a resting, wiggling finger.
- Task 6.2, the whole accident replayed with the maintainer.
