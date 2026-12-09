# tap-to-hatch — device checks

Board: the dev CYD (ESP32-32E), USB on `/dev/cu.usbserial-1140`. Raw log next to this file.

## 2.2 Hatch timing (2026-12-09)

Build: `PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DPOWER_NO_SLEEP"`. Taps were synthetic: the `;` debug key
sends presses through the egg's real press handler (`onEggPress`, wobble + count), 10 a second ("fast",
over the 2-a-second limit) or 1 a second ("calm"). Nobody touched the screen during the run.

`cap1-hatch.log` (`--keys "5:E,110:u,115:E,135:;,170:8,178:E,198:;;,262:8" --allow-reset`):
- **Untouched:** `E` → a fresh egg (`egg screen: panda warmth 0 cracks 0`). About 100 s later `u` (+25)
  printed `warmth 25`: no passive warmth (the old rule would have shown ~45), and no crack lines.
- **Fast (10 presses a second):** cracks at warmth 34 / 66 / 90, then `hatched panda epoch 1796814652`
  (12:10:52). From the clock lines (boot NTP 12:10:11 a few seconds after `E` at 115 s) the hatch came
  ~24–26 s after the first tap. Expected: 50 counted taps, one per 500 ms, 24.5 s.
- **Calm (1 press a second):** cracks at 34 / 66 / 90, `hatched panda epoch 1796814739` (12:12:19),
  ~48–50 s after the first tap. Expected: 49 s (the first press counts at once).
- The two run times differ by 24.2 s on the board's own clock, against an expected 24.5 s. This is
  independent of the boot-to-NTP delay.
- `8` accepted the default name both times (`named panda: Oreo`); no crash, 3 boots (all from `E`).

An earlier run was spoiled by real touches during the "untouched" window (`u` printed `warmth 53`: 14
counted taps). That confirms real presses count through the same path.

Left on the board: the panda hatched as "Oreo", others unstarted (the `E` resets).
