# two-step-setup: device checks

Board: a CYD (ESP32-32E) used for development, with developer-seeded settings (no child name) and one hatched test pet.
Its NVS was backed up first (two equal reads, kept outside the repo). A computer on the same home network stood in for
the phone wherever a page had to be opened. Logs are redacted.

## 1.1 Does it fit (2026-12-23): PASS

`01-network-switch.log`: a throwaway build (not committed) went five times, in one boot and with LVGL loaded, from its
own network with the web and DNS servers to the home Wi-Fi, synced the time, served the page and `cfg.json` twice from
there, and went back.

| Measured | Result | Needed |
|---|---|---|
| Lowest free heap, whole run | 167.4 KB | 40 KB |
| Free with the page served at home, rounds 1 to 5 | 186.1, 184.8, 183.7, 182.5, 182.4 KB | 40 KB |
| Largest block, every step of every round | 110,580 B | does not shrink |
| Page loads from the computer | 10 of 10, 8.1 KB in 0.04-0.22 s | each time |
| Joining the home Wi-Fi | 1.3-1.4 s | 15 s |

Free heap goes down by about 1.1 KB a round trip and stays down until the restart that ends setup mode. At that pace
more than 100 round trips fit, so it is left alone. Design D1 stands: all phases in one boot, no restart between them.

## 3.1 The page on the home network (2026-12-23): PASS

`02-home-page-curl.log`, `curl` from a computer on the same network:

| Asked | Answer |
|---|---|
| `/`, `/cfg.json`, `/save`, a wrong code, the code one character short or long | 404, 0 bytes, nothing about the device |
| the code without its last slash | 302 to the page |
| `/<code>/` | the page, 8.1 KB in 0.13 s |
| `/<code>/cfg.json` | `step` 2, `net` home; no network list, no password, not even whether one is stored |
| `/<code>/wifi`, `/<code>/scan` | 404, 0 bytes |
| a Save with a bad date and rule | the errors per field; nothing written |
| a good Save that also sends `ssid=evil` | stored without that network; "Klaar!" with the local time, then the pet, on the home Wi-Fi as before |

Lowest free heap 167.6 KB.

## 3.2 The phases (2026-12-23): PASS

| Case | Log | Result |
|---|---|---|
| First-time setup with a stored network | `03` | the language, then straight to step two |
| Power cut in step two (reset at the second code) | `03` | the language, then step two again: the network was stored at the join |
| "Another Wi-Fi", then a wrong password | `03` | step one; 15 s; the failed screen; "Fix Wi-Fi" goes to step one |
| "Continue offline" after the failed join, and a Save there | `04` | stored with the typed network; the pet starts and says the Wi-Fi failed |
| Settings mode with a network that can't be joined | `04` | the failed screen, step one, and back to the pet |
| "Not working?", then "Continue without internet" | `05` | the help screen, then the full form on the pet's own network |
| "Later" in step two | `05` | the pet starts, joins the Wi-Fi and knows the time |

## 6.3 Idle (2026-12-23): PASS, 15 times faster

Built with `-DSETUP_SLEEP_MS=20000 -DSETUP_PAGE_OPEN_MS=20000 -DSETTINGS_IDLE_MS=40000`: 20 s stands for 5 min, 40 s for 10 min.

| Case | Log | Result |
|---|---|---|
| The second code, no phone | `06` | asleep after 20 s |
| The page open and pinging for 33 s (8 min) | `06` | awake |
| Then silent for 27 s (7 min in another app), and a request without the code | `06` | awake; asleep 40 s after the last ping (5 min "open" + 5 min idle), so the stranger's request didn't count |
| Settings mode: 24 s of pings, then silent | `07` | back to the pet 40 s after the last ping |

## 4.2, 5.1, 5.2 (2026-12-23): PASS

- `08`: the page served by the board, opened in a headless Chrome on the home network: step two without Wi-Fi fields, the update address is a link, nothing is asked from any other address, no script errors.
- `09`: the gift build with an erased NVS: `settings: none`, first-time setup, Later, then the egg without a clock.
- `10`: the order in which the 17 pictures of the English screens were taken (the pictures show the home network's name, so they are not kept here). The Dutch ones were checked the same way.

## 1.2 and 6.1 An Android phone, in Dutch (2026-12-23): PASS

The gift build with empty saves and a real phone, done by the maintainer (`11-android-nl.log`, with the time of each line).

| | Result |
|---|---|
| Language screen to egg | 1 min 38 s |
| Joining the home Wi-Fi | first try, 1.3 s |
| The phone after the access point closed | back on the home Wi-Fi by itself; the second page was open 13 s after the join |
| Browser warning about the address | none |
| Save | a town with 54 hours of weather, a school region with 6 holidays; the right time on the closing screen |

Before it, nobody touched the board for 5 min: it slept, and a tap brought the language screen back.

## 6.1 and part of 6.2 The same phone, in English, with a wrong password first (2026-12-23): PASS

`12-android-en-wrong-password.log`, after a factory reset by hand (BOOT 10 s, then the red button).

| | Result |
|---|---|
| Too short a password | refused on the page itself |
| A wrong password | the failed screen after 15 s, before a name or birthday was asked |
| "Fix Wi-Fi" | step one again, with the network filled in |
| The right password | joined in 1.4 s; the second page open 9 s later |
| A Save without a name and birthday | refused on those two fields |
| Restart after the reset to the egg | 1 min 54 s, the wrong password included |
| The English texts | nothing odd, cut off or still in Dutch |

Lowest free heap 153.9 KB. 
## Accepted without a phone test (2026-12-23)

The maintainer closed these on the strength of the checks above. They have not been seen with a real phone:

- 1.2: an iPhone. Not known: whether it goes back to the home Wi-Fi by itself, and whether its browser warns.
- 6.2: the router off, no Wi-Fi at home, "Lukt het niet?" to the full form, and a new router.
