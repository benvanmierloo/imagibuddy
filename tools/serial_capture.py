#!/usr/bin/env python3
"""Time-bounded serial capture for unattended on-device checks.

`bun monitor` never exits; this does. It optionally resets the board (EN via RTS),
captures N seconds of output, and can send DEBUG_KEYS characters at given times.

  bun run serial:capture -- --seconds 40 --reset
  bun run serial:capture -- --seconds 60 --reset --keys "10:f,12:d,15:h"
  bun run serial:capture -- --seconds 60 --reset --boot "20:0.3,40:3.5"   # BOOT press 0.3 s at 20 s, held 3.5 s at 40 s

The --out file is redacted (home SSID, LAN IP, child name/birthday, setup AP code and password, setup session code):
those logs are committed to a public repo. The live terminal output is not.

Exit code 1 if the log shows a crash signature (panic, [lv-assert], abort, boot loop).
--allow-reset: a software restart (esp_restart, e.g. the nightly time check) or a deep-sleep
wake is expected: non-POWERON `rst:` lines and extra boots no longer count as a crash
(panics, [lv-assert], aborts and watchdog resets still do).
--boot presses BOOT (IO0 low) through the CYD's auto-reset circuit: IO0 is low exactly when DTR is
asserted and RTS is not (measured, openspec power-saving measurements.md). It is a real GPIO0 level, so
it wakes light sleep like the button. EN is never pulsed while IO0 is held (download mode).
Run with PlatformIO's Python (it ships pyserial); the bun script does that.
"""
import argparse
import glob
import re
import sys
import time

import serial  # pyserial (bundled with PlatformIO)

CRASH = re.compile(r"Guru Meditation|\[lv-assert\]|abort\(\)|Backtrace:|assert failed|Stack smashing|rst:0x[0-9a-f]+ \((?!POWERON)")
# With --allow-reset only the resets that mean a crash count (watchdogs, brownout); SW / deep-sleep don't.
CRASH_ALLOW_RESET = re.compile(r"Guru Meditation|\[lv-assert\]|abort\(\)|Backtrace:|assert failed|Stack smashing|rst:0x[0-9a-f]+ \((?:[A-Z_]*WDT|RTCWDT|TG[01]WDT|BROWN)")


# --out logs get committed to a public repo: strip what the firmware prints about the household.
REDACT = [
    (re.compile(r"(connecting to WiFi ')[^']*(')"), r"\1<home-wifi>\2"),
    (re.compile(r"(WiFi connected \()[0-9.]+(\))"), r"\1<lan-ip>\2"),
    (re.compile(r"(child name ')[^']+(')"), r"\1<child>\2"),
    (re.compile(r"(birthday set )\d+/\d+"), r"\1<dd/mm>"),
    (re.compile(r"((?:Happy birthday|Fijne verjaardag), )[^!\"]+(!)"), r"\1<child>\2"),   # the [decor] greeting
    (re.compile(r"(\[decor\] )\d+-\d+(: ambient \d+, special 4)"), r"\1<mm-dd>\2"),       # special 4 = Birthday
    (re.compile(r"(Imagi(?:Buddy|Gotchi)-)[0-9A-F]{4}"), r"\1XXXX"),
    (re.compile(r"( pw )\S+(:)"), r"\1<redacted>\2"),
    (re.compile(r"\b(?!192\.168\.4\.\d)(?:192\.168|10\.\d+|172\.(?:1[6-9]|2\d|3[01]))\.\d+\.\d+\b"), "<lan-ip>"),   # any home address; the pet's own network is not one
    (re.compile(r"(<lan-ip>/)[A-Za-z0-9]{6}\b"), r"\1<code>"),                            # two-step-setup D3: the session code
    (re.compile(r"(\[setup\] saved name=).*?( birth=)\S+"), r"\1<child>\2<date>"),
]


def redact(text):
    for pat, rep in REDACT:
        text = pat.sub(rep, text)
    return text


def press_boot(s, hold):
    """IO0 low for `hold` seconds: (dtr, rts) = (asserted, released). Never passes through
    (released, asserted), which is EN low (reset)."""
    if s.rts:            # plain open leaves both asserted: drop RTS
        s.rts = False
        time.sleep(hold)
        s.rts = True
    else:                # after --reset both are released: assert DTR
        s.dtr = True
        time.sleep(hold)
        s.dtr = False


def main() -> int:
    ap = argparse.ArgumentParser()
    ports = sorted(glob.glob("/dev/cu.*usbserial*"))
    ap.add_argument("--port", default=ports[0] if ports else None,
                    help="serial port (default: the first /dev/cu.*usbserial*)")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--seconds", type=float, default=30)
    ap.add_argument("--reset", action="store_true", help="pulse EN (RTS) before capturing")
    ap.add_argument("--keys", default="", help="comma list of t:chars, e.g. '10:f,12:dd'")
    ap.add_argument("--out", default="", help="also write the log to this file")
    ap.add_argument("--allow-reset", action="store_true",
                    help="expected software restarts / deep-sleep wakes are not a crash")
    ap.add_argument("--boot", default="", help="comma list of t:hold_s BOOT presses, e.g. '20:0.3,40:3.5'")
    a = ap.parse_args()
    if not a.port:
        ap.error("no /dev/cu.*usbserial* port found; pass --port")

    sched = []
    for item in filter(None, a.keys.split(",")):
        t, chars = item.split(":", 1)
        sched.append((float(t), chars))
    for item in filter(None, a.boot.split(",")):
        t, hold = item.split(":", 1)
        sched.append((float(t), float(hold)))
    sched.sort(key=lambda e: e[0])

    s = serial.Serial(a.port, a.baud, timeout=0.1)
    if a.reset:
        s.dtr = False
        s.rts = True
        time.sleep(0.15)
        s.rts = False
    start = time.time()
    buf = bytearray()
    boots = 0
    try:
        while (el := time.time() - start) < a.seconds:
            while sched and sched[0][0] <= el:
                _, what = sched.pop(0)
                if isinstance(what, float):
                    press_boot(s, what)
                    sys.stdout.write(f"\n>>> BOOT pressed {what:.1f}s at {el:.1f}s\n")
                else:
                    s.write(what.encode())
                    sys.stdout.write(f"\n>>> sent {what!r} at {el:.1f}s\n")
            chunk = s.read(4096)
            if chunk:
                buf += chunk
                sys.stdout.write(chunk.decode("utf-8", "replace"))
                sys.stdout.flush()
    finally:
        s.close()
    text = buf.decode("utf-8", "replace")
    if a.out:
        with open(a.out, "w") as f:
            f.write(redact(text))
    boots = len(re.findall(r"rst:0x", text))
    bad = (CRASH_ALLOW_RESET if a.allow_reset else CRASH).search(text)
    print(f"\n=== captured {len(text)} chars in {a.seconds:.0f}s; boots={boots}; crash={'YES: ' + bad.group(0) if bad else 'no'}")
    too_many_boots = boots > (1 if a.reset else 0) and not a.allow_reset
    return 1 if bad or too_many_boots else 0


if __name__ == "__main__":
    sys.exit(main())
