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
