# real-weather: checks on the board

Development board, esp32dev build with `DEBUG_KEYS`, home position Gent (51.1, 3.7) compiled in or set through the page.

## 2.1 and 2.4 The requests (2026-12-23): PASS

Five boots in a row, weather then version (`01-five-boots.log`): every request answered, 54 hours each time, version 1.1.1 as before.

| | Lowest over five boots |
|---|---|
| Free heap before the first request | 117.7 KB (largest block 38.9 KB) |
| Lowest free heap during both | 62.8 KB (the limit was 20 KB) |
| Stack left | 2.3 KB |
| One request | 0.4 to 4.4 s |

| Failure | Log | Result |
|---|---|---|
| 404 | `02` | "not a 200 answer" after 0.6 s, the version request still made |
| Unreachable address | `02` | "no connection" after 5.0 s |
| A server that takes the connection and never answers | `03` | "no connection" after 8.1 s, the version request still made |
| A web page | `03` | "refused" at the first strange byte, 1.2 s |

In both logs the first boot missed its time sync (4 s), so it made no request: as specified.
