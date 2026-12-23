# school-holidays: checks on the board

Development board, esp32dev build with `DEBUG_KEYS`, a made-up child, Gent as the town. A computer on the same home network
sent the setup page's requests with `curl`. Logs are redacted.

## 2.2 Three requests in a row (2026-12-23): PASS

Five boots with the Netherlands, Noord (`02-five-boots.log`): weather, holidays (7.6 KB, the largest answer) and version, none
skipped, the list unchanged and not written again each time.

| | Over five boots |
|---|---|
| Free heap before the first request | 117.2 KB (largest block 38.9 KB) |
| Lowest free heap during all three | 57.8 KB (the limit was 20 KB) |
| Least stack left | 1,984 B |
| The holiday request | 1.0-1.2 s |

The lowest in any run was 53.6 KB, in the boot that stored a new list.

## 2.3 When it goes wrong (2026-12-23): PASS

A test server in place of all three services (`03-holidays-go-wrong.log`). The six known holidays stayed every time, and the
version was still read except in the last case.

| The holiday service gives | Log line |
|---|---|
| a 404 | not a 200 answer |
| a web page | refused after 32 bytes |
| a header only | none known: the kept list stays |
| a cut-off list | not a list of holidays |
| a connection closed at once | not a 200 answer |
| nothing, and neither do the other two | given up after 6, 8 and 8 s; Wi-Fi off 27 s after the restart |

An address that never answers (`05-holidays-address-dead.log`): given up after 5.0 s, the version is still read, the six dates stay.

## 3.3 Saves (2026-12-23): PASS

Through the page's own address (`01-region-saves.log`):

| Save | Result |
|---|---|
| three bad regions | refused on the region field, nothing written |
| Flemish Community with its dates | stored, 6 holidays; the page gets them back when it is opened again |
| no region field (what the own network's form sends) | kept |
| the same region with 31 February | the kept dates stay |
| German-speaking Community, one date | stored; the service has none, so it stays |
| Kärnten, no dates | the old dates are gone; the request at the next boot brings 9 |
| an empty region | removed |

The seventh round didn't happen in that log: the board could not join the home Wi-Fi within 15 s, once, and showed its
"failed" screen as it should. It was done at the start of `03`.
