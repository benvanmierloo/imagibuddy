# Design

## Context

See `proposal.md` for the motivation. What shapes the approach:

- Setup mode is its own boot path without the pet, the parts or the ball buffer (first-time-setup D2). It had about 143 KB free with a 90 KB largest block on the join screen, with the access point, web server and DNS up.
- `runCheck()` already goes from the access point to the home Wi-Fi in the same boot, with LVGL loaded, and `rescan()` goes to `WIFI_AP_STA` and back. What has never run is the web server on the home network.
- Keeping access point and home Wi-Fi up together was rejected in first-time-setup D6: the access point must follow the home channel, which drops the phone on many networks. Two steps, one after another, avoid that.
- The page is one gzipped file in flash, served as `/`, with `/cfg.json`, `/save`, `/scan`, `/ping` and `/reset`.
- The settings blob (v2) holds the network and all page fields. `complete` says whether setup is done.

## Goals / Non-Goals

**Goals:** at most one more scan than today in first-time setup, one scan for later changes, the same saved data, and a path that always works on the pet's own network.

**Non-Goals:** running both networks at once, encryption on the home network, finding the pet by name (`.local` names are unreliable on some phones), keeping typed fields when the network changes.

## Decisions

### D1. Four phases in one boot
`setup_mode.cpp` gets an explicit phase:

| Phase | Network | Page | Screen |
|---|---|---|---|
| `Step1` | access point | Wi-Fi only | join code, then the page's address, as today |
| `Trying` | joining, 15 s | none | "Verbinden met ..." |
| `Step2` | home Wi-Fi | the rest | second code; then "Vul de rest in op je gsm" |
| `Offline` | access point | full form | join code, then the page's address |

plus the `Failed` and `Help` screens. A stored network starts at `Trying` (settings mode, and first-time setup after an earlier join); without one it starts at `Step1`. The choice of the next phase is a pure function in `setup_rules`, native-tested.

Phase changes stop the web and DNS servers and the radio mode, then start the new ones, in the same boot. The network being tried lives in RAM.
*Alternative:* restart between phases with a boot intent. Kept as the fallback if the measurement in task 1.1 shows a fragmented heap; it costs about 3 s of black screen per step.

### D2. The network is saved by joining
After a successful join, only `ssid` and `pass` of the settings blob are written, and only when they changed. `complete` stays as it was. A power cut in step two therefore resumes at step two. The time is synced right after the join, with the stored rule or Brussels until the page has sent one.

### D3. The code in the address
The address is `http://<ip>/<code>/`, with 6 characters from the alphabet of the access point password (`esp_random()`), new for each boot of setup mode. The server matches the first path segment and answers 404 with an empty body otherwise. The page uses relative addresses (`cfg.json`, `save`), so the same file works at `/` on the access point. 30 bits against a home network's request rate need no lock-out, and a lock-out would let anyone block the setup. The QR stays under version 6.

The page gets `<meta name="referrer" content="no-referrer">`, so later lookups do not pass the address on.

### D4. What each network may do
`portal::begin` gets the mode. On the home network, `/wifi` and `/scan` do not exist, `/cfg.json` has no `nets`, and `/save` ignores `ssid` and `pass`. On the access point, `/wifi` takes the network (step one), and `/save` takes the rest. New: `POST /rewifi` on the home network answers and then goes to `Step1`. `/reset` stays on both, in settings mode only and with its typed confirm; on the home network the code in the address protects it like the rest. `/cfg.json` gets `"step": 1 | 2`, `"net": "home" | "own"` and the joined network's name.

`parseForm` splits: `parseWifi` (ssid, pass, with today's rules for an unchanged password and open networks) and `parseForm` for the other fields, which no longer requires a network.

### D5. One page, two faces
`portal.html` shows the Wi-Fi block or the rest by `step`. "Geen wifi thuis? Ga verder zonder" switches to the full form in place; its Save goes to `/save` with no network. "Andere wifi kiezen" sits at the very top of step two, because the phone loses what was typed: the page then moves to another address.

### D6. Which screen when
"Lukt het niet?" sits next to "Later" or "Terug naar mijn huisdier" on the step-two screen. The first page request with the right code changes the screen to "Vul de rest in op je gsm", with the same two buttons, so a parent who loses the page can get the code back: a tap on "Lukt het niet?" offers "Nog eens proberen".

After Save the screen says "Klaar!" with the local time when it is known, for 3 s, and restarts into the pet. It is the check that the timezone is right, as today.

### D7. Idle and sleep
On the home network the phone is not a counted station. The page already sends `/ping` once a minute while it is visible, and every page request counts as activity. That covers settings mode's 10 minutes. For first-time setup the page counts as open until 5 minutes after the last request, and the 5 idle minutes start after that: a phone that is locked or in another app sends no pings, and today a joined phone keeps setup awake too. A joined access point station still counts as today.

### D8. Developer builds
`SETUP_SKIP` and the `SEED_*` values stay. The setup debug keys get one that jumps to a given phase, so the screens can be looked at without a phone.

## Risks / Trade-offs

- [The web server on the home network, with LVGL loaded, does not fit or fragments the heap] → measured first (task 1.1); fallback in D1.
- [The phone does not go back to the home Wi-Fi by itself] → the screen names the network; "Lukt het niet?" says the same again.
- [The phone's browser warns about an http address, or a VPN blocks the home network] → the help screen names the VPN; the full form on the pet's own network always remains.
- [Name and birthdate travel unencrypted over the home Wi-Fi] → only inside the family's own network, only during setup, and only to someone already on it who listens in. The Wi-Fi password never does.
- [Three scans when the phone does not show the sign-in notice in step one] → the same second code as today; the notice normally saves it.
- [A mesh with separate 2.4 GHz and 5 GHz names] → devices on both names normally reach each other; if not, the help path works.

## Migration Plan

Settings saved by the current firmware are read as they are. Nothing in the pet's saves changes. Going back to older firmware is harmless: it reads the same settings record.
