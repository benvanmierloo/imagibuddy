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

## 3.2 and 3.4 The home town (2026-12-23): PASS, without a phone

Six Saves through the page's own address (`04-town-saves.log`):

| Save | Result |
|---|---|
| latitude 95, missing parts, 200 letters | refused on the `place` field, nothing written |
| Gent with a forecast | stored, 54 hours kept; the page shows Gent when it is opened again |
| no `place` field | Gent and its forecast stay |
| Gent again with a web page as forecast | the kept forecast stays |
| another town, 40 characters, no forecast | stored, Gent's forecast dropped |
| a town the font can't write | stored; the closing screen shows only the time and the sun times |
| an empty field | town and forecast removed |

At least 168 KB stays free during a Save. The closing screens (`05-closing-screen.log`) were looked at in NL and EN: a name of
40 characters takes two lines.

## 4.2 Through every kind of weather (2026-12-23): PASS

A made-up forecast `CFORRFSSOWCWR`, one hour further at a time (key `` ` ``), with a picture from the board for each
(`06-weather-walk.log`): blue sky, clouds, grey sky, rain with a puddle for two hours, a rainbow above the puddle, snow with
a pile for two hours, the pile staying under grey, windy, clear, windy and rainy skies, and a rainbow in the first dry hour.
Leaves only blow in the dry windy hours. The last tap to the next room did nothing, as the pet was at school.

## 4.4 Frame times (2026-12-23): PASS

Averages of the 3 s `[rig]` lines, the pet at school in both:

| | before this change | now |
|---|---|---|
| random rain / rain from the forecast | 18.7 ms | 19.3 ms |
| rainbow with clouds crossing | | 13.5 ms |
| overcast | | 10 ms |

The lowest free heap in these runs: 73.8 KB before, 73.4 KB now.

## 5.2 Weather thoughts (2026-12-23): PASS

A cold evening (`WEATHER_FAKE_TEMP=2`, snow the next day, bedtime 100 minutes away) and a panda that owns the beanie
(`09-weather-thoughts.log`), with a picture of both thoughts: the snow cloud comes first and once, then the beanie and the
day's idea take turns, and after a morning appetite the food wish comes ahead of them.

## 7.1 A real night (2026-12-23): PASS

`TIME_CHECK_MIN` a few minutes ahead and bedtime in the afternoon (`10-nightly-check.log`). The dark board woke by its timer,
restarted, synced the time, read the weather (590 ms, 54 hours) and the version (765 ms), and had Wi-Fi off 7.4 s after the
restart. The backlight stayed at 0 throughout, and the board went back to sleep until the morning. Lowest free heap 73.0 KB.

## 7.2 The service unreachable, and a forecast that runs out (2026-12-23): PASS

- The weather at an address that never answers (`11-nightly-check-weather-unreachable.log`): given up after 5.0 s, the kept
  54 hours stay, the version is still read, Wi-Fi off 8.1 s after the restart.
- The forecast moved on hour by hour to its end (`12-forecast-runs-out.log`): from hour 54 on the made-up weather is back,
  with a snow day and a windy day among the next six.

## 7.3 Free heap in the running pet (2026-12-23): PASS

Between 73.8 and 74.0 KB before this change and between 73.4 and 73.6 KB now: at most 0.7 KB less.

## 7.4 An update from the current release (2026-12-23): PASS

The board's saves from before this work, first with the published 1.1.1 update file (`13-the-1.1.1-release.log`), then with
this firmware (`14-updated-from-1.1.1.log`; the school region and holidays of the next change are already in it). The
settings, the panda with its needs, name, age, wardrobe and today's plan, and the grove are all the same. There is no home
town, so the day has made-up weather (wind). The board's settings came from a developer build, not from the 1.1.1 setup page.

## 3.5 With a phone (2026-12-23): partly done, the rest accepted

A first-time setup with an Android phone stored a town with 54 hours of weather (`11-android-nl.log` of two-step-setup).
Not done with a phone: seeing that weather in the grove, changing or clearing the town, and the own network's form. The
maintainer accepted the checks without a phone (`04`).
