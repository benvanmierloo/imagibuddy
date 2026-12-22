# update-notice — device checks

Board: the gift CYD (ESP32-32E), USB on `/dev/cu.usbserial-1130`. The whole flash was erased first (the board had
no progress, by the maintainer's say), then dev builds seeded the home Wi-Fi from `.env`. Raw logs sit next to this
file, redacted by `serial:capture --out`. Every build: `-DDEBUG_KEYS`, and `-DPOWER_NO_SLEEP` unless noted.

The test address for a working request: `https://raw.githubusercontent.com/hashicorp/terraform/v1.9.0/version/VERSION`,
a tag-pinned public file holding `1.9.0` and a line end. That host serves the same certificate chain as GitHub Pages
(`*.github.io`, Let's Encrypt YR2, ISRG Root YR; 5,749 B of PEM, checked with `openssl s_client`), so the handshake
costs the same as the real address. The real address (`benvanmierloo.github.io/imagibuddy/version.txt`) answers 404
until Pages is switched on, and was used for the 404 case.

## 5.1 Heap, stack and duration (2026-12-22)

Build: `-DUPDATE_CHECK_ANY_BOOT` + the test address. Six lit boots in a row (`01-ok-boot1..6.log`):

| Boot | Before: free / largest | Lowest free during | Used | Stack left after | Time | Result |
|---|---|---|---|---|---|---|
| 1 | 118,324 / 38,900 | 60,116 | 58,208 | 3,552 | 456 ms | ok, 1.9.0 |
| 2 | 118,324 / 38,900 | 65,912 | 52,412 | 3,472 | 457 ms | ok, 1.9.0 |
| 3 | 118,324 / 38,900 | 68,384 | 49,940 | 3,552 | 457 ms | ok, 1.9.0 |
| 4 | — | — | — | — | — | NTP did not answer within the lit boot's 4 s: no request (as designed) |
| 5 | 118,420 / 38,900 | 68,472 | 49,948 | 3,552 | 473 ms | ok, 1.9.0 |
| 6 | 118,324 / 38,900 | 60,364 | 57,960 | 3,628 | 714 ms | ok, 1.9.0 |

- "Lowest free during" is `minfree` in the `[update] after` line: it was about 113 KB in the `before` line, so the
  drop is the request's. The stack before the request had 5,456 B left; the handshake leaves at least 3,472 B of
  the loop task's 8 KB. No own task is needed (design Risks).
- After Wi-Fi is off the heap is back where it was: `[heap] wifi off` free 151.7 KB, **largest8bit 38,900** (the
  same as the build without the change, below), so the screen's blocks are untouched.
- Five requests in a row, no failure, no crash line, no unexpected reset. The `remembered 1.9.0` line was never
  captured: the board booted once after the flash, before the first capture, and the captured boots log
  `published 1.9.0 ... newer` and write nothing, because the value is unchanged. That 1.9.0 was stored is inferred
  from the dot on later builds that make no request (5.2, 5.5).
- **Guard set** (design D7): `MIN_FREE` 80,000 (58.2 KB need + about 20 KB for Wi-Fi), `MIN_BLOCK` 20,000 (one TLS
  record buffer is about 16.7 KB). At the nightly check the heap before the request is 118 KB, so the guard only
  stops it if something else has eaten 38 KB.
- `02-hatch-and-picker.log`: the egg hatched with debug keys (`W`, `;`, `8`, named Oreo), then `P`:
  `[picker] gear dot: 1.9.0 is newer than 1.1.1`, `[heap] picker open` free 58,252.

## 5.2 The running pet against the build without the change

Same flags (`-DDEBUG_KEYS -DPOWER_NO_SLEEP`), same saves, a lit boot each (no request on a lit boot). The build
without the change is commit `0532824` (the proposal only). `03-heap-base.log`, `04-heap-head.log`:

| `[heap]` line | Without | With | Difference |
|---|---|---|---|
| wifi off | 152,512 | 152,096 | 416 |
| setup done | 75,136 | 74,740 | 396 |
| first frame | 75,336 | 74,940 | 396 |
| probe (`h`, running) | 74,092 | 73,692 | 400 |
| picker open (with the dot) | 59,156 | 58,576 | 580 |
| picker closed | 59,120 | 58,572 | 548 |

**Under 1 KB everywhere.** About 200 B of it is static RAM (67,628 → 67,828 B). The largest block is the same
(24,564 at the first frame); with the picker open it is 8,692 without and 8,180 with the dot.

## 5.3 Failures

Each with `-DUPDATE_CHECK_ANY_BOOT` and its own address, after 1.9.0 was remembered. Each booted to the first
frame, and `P` then logged `gear dot: 1.9.0 is newer than 1.1.1`, so the remembered version stayed.

| Case | Address | Log | `[update] check:` |
|---|---|---|---|
| A 404 (the real address, Pages off) | default | `05-fail-404-github.log` | not a 200 answer (422 ms) |
| An HTML answer | `https://octocat.github.io/` | `06-fail-html.log` | not a version (635 ms) |
| Unreachable address | `https://10.255.255.1/...` | `07-fail-unreachable-ip.log` | no connection (5,006 ms) |
| A name that does not exist | `https://imagibuddy-test.invalid/...` | `08-fail-no-such-name.log` | no DNS answer (22 ms) |
| A server that never answers | a LAN listener that accepts TCP and sends nothing | `09-fail-server-never-answers.log` | no connection (8,208 ms) |

All end well within 20 s, with no crash line. The longest step limits (DNS 4 s, read 5 s, the 18 s total) were not
reached here: the router answers a bad name at once, and no server here finished the handshake and then went
quiet. Those paths were covered by the host test (26 cases, slowest 17.85 s).

`08a`/`08b`: two earlier tries of the name case where NTP missed the lit boot's 4 s, so no request ran. Over this
session NTP missed on 3 of 13 lit boots. That limit predates this change; the nightly check waits 8 s.

## 5.4 A real nightly check

Build (no `POWER_NO_SLEEP`, no `UPDATE_CHECK_ANY_BOOT`): `-DSCHEDULE_FROM_BUILD -DCARE_BEDTIME_MIN=1140
-DCARE_WAKE_MIN=420 -DTIME_CHECK_MIN=1179` (night from 19:00, the check at 19:39), short idle steps
(`-DDOZE_AFTER_MS=20000 -DDIM_AFTER_DOZE_MS=10000 -DDARK_AFTER_DIM_MS=10000`), the test address.

`10-nightly-a-going-dark.log`: boot at 19:33:57, night, doze, dim, dark, `[power] timer 262s (time check)`.

`10-nightly-b-check.log` (no reset by the capture):
- `[power] wake timer gap=262439ms`, `[power] time check: restart`, `rst:0xc (SW_CPU_RESET)`.
- `[power] boot: reset reason 3, record kept, nightly time check`, Wi-Fi, NTP, then **one** request:
  `[update] check: ok (712 ms)`, lowest free 63,648, 3,552 B of stack left, `published 1.9.0, installed 1.1.1: newer`.
- `[power] dark boot (time check, reset reason 3): the backlight stays 0`; every backlight line is `0`.
- `[power] timer 40855s (edge)`: back to sleep until the wake time (07:00). No crash line.

The request did not lengthen the quiet boot noticeably: it ended 0.7 s after NTP.

## 5.5 With a newer version known

Build: `-DDEBUG_KEYS -DPOWER_NO_SLEEP` from commit `4926518` (installed 1.1.1, no request on a lit boot), with 1.9.0
remembered from the checks above. `11-dot-build.log`: `P` → `[picker] gear dot: 1.9.0 is newer than 1.1.1`,
`[heap] picker open` free 58,468.

For the maintainer, hands on the board (2026-12-22, by eye):
- [x] **The dot**: open the picker (the animals button). A small yellow dot at the gear's top right, the gear
  itself unchanged.
- [x] **The hold**: a finger on the dot itself, held 3 s, opens the settings prompt as a hold on the gear does.
  Confirm, so the board restarts into settings mode.
- [x] **On a phone** (missed the first time, done after the reset with the dot build back on the board, `14-dot-build-again.log`): join the pet's network and open the settings page. A box above the form says a newer
  version (1.9.0) exists, with the address as plain text; the footer says 1.1.1. Switch NL/EN once: both read
  well. Then leave settings (back to the pet) without saving.
- [x] **A power cut**: unplug USB **and** the cell (the board has no switch), wait a few seconds, plug back in.
  The picker still shows the dot.

Then a build that says 1.9.0 (`FW_VERSION` changed in a copy, nothing else): no dot, and the settings page has no
box and a 1.9.0 footer.

After these, the maintainer did a factory reset by mistake. It wipes all of NVS, the remembered version too (a read
of the NVS partition showed no `update` namespace), and the dev build re-seeded the settings from `.env`. So:
- `12-restore-1.9.0.log`: the `UPDATE_CHECK_ANY_BOOT` build again: `check: ok (908 ms)`, `published 1.9.0`,
  **`[update] remembered 1.9.0`** (the line 5.1 never captured).
- `13-installed-1.9.0.log`: the 1.9.0 build (`-DDEBUG_KEYS -DPOWER_NO_SLEEP`, `FW_VERSION` "1.9.0" in a copy of
  commit `4926518`, nothing else changed). The egg hatched with debug keys, then `P`: `[heap] picker open` free
  58,588 and **no `gear dot` line**. A read of the NVS partition afterwards: `update/latest = 1.9.0`, so the dot is
  gone because the installed version caught up, not because nothing was known.
- The maintainer, on a phone, with the 1.9.0 build: no box, the footer says 1.9.0.
- `14-dot-build-again.log`: the 1.1.1 build (`4926518`) flashed back, `P`: `gear dot: 1.9.0 is newer than 1.1.1`.
- The maintainer, on a phone, with that build: the box shows 1.9.0 and the address.

## After the merge: the real address

Pages switched on (source "GitHub Actions"), `main` pushed at `303f9cc`, the workflow succeeded:
`https://benvanmierloo.github.io/imagibuddy/` answers 200 (the page) and `.../version.txt` 200 with `1.1.1` and a
line end. `16-real-pages-address.log`, the `UPDATE_CHECK_ANY_BOOT` build with the default address:
`check: ok (435 ms)`, lowest free 68,068, `published 1.1.1, installed 1.1.1` (not newer), `remembered 1.1.1` (in
place of the test's 1.9.0), then `P`: the picker opens with no `gear dot` line.
