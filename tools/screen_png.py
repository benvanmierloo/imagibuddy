#!/usr/bin/env python3
"""Make PNGs from the screen dumps in a serial log (debug key: `p` in setup mode, `"` in the pet).

  .venv/bin/python tools/screen_png.py LOG OUT_PREFIX      ->  OUT_PREFIX1.png, OUT_PREFIX2.png, ...

A dump is "[px] begin", lines "[px] x1 y1 x2 y2 <base64>" (triples: run length - 1, RGB565 little-endian) and
"[px] end" (src/render/display.cpp). The pictures can show the home network's name: don't commit such a one.
"""
import base64
import re
import sys

from PIL import Image


def main() -> int:
    log, prefix = sys.argv[1:3]
    img, count = None, 0
    for line in open(log, encoding="utf-8", errors="replace"):
        if "[px] begin" in line:
            img = Image.new("RGB", (320, 240), (255, 0, 255))   # magenta = never sent
        elif "[px] end" in line and img:
            count += 1
            img.save(f"{prefix}{count}.png")
            print(f"{prefix}{count}.png")
            img = None
        elif img and (m := re.search(r"\[px\] (\d+) (\d+) (\d+) (\d+) ([A-Za-z0-9+/]+)", line)):
            x1, y1, x2, y2 = map(int, m.groups()[:4])
            raw, px = base64.b64decode(m.group(5)), []
            for i in range(0, len(raw) - 2, 3):
                v = raw[i + 1] | raw[i + 2] << 8
                px += [((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)] * (raw[i] + 1)
            w, h = x2 - x1 + 1, y2 - y1 + 1
            if len(px) != w * h:
                print(f"area {x1},{y1}: {len(px)} of {w * h} pixels (serial bytes lost?)", file=sys.stderr)
                px = (px + [(255, 0, 255)] * (w * h))[:w * h]
            tile = Image.new("RGB", (w, h))
            tile.putdata(px)
            img.paste(tile, (x1, y1))
    return 0 if count else 1


if __name__ == "__main__":
    sys.exit(main())
