#!/usr/bin/env python3
"""Convert img/ui/*.png into const LVGL icons (candy-redesign D6).

  bun run icons                      # = .venv/bin/python tools/ui_icons.py
  bun run icons -- --sheet out.png   # also write a zoomed contact sheet (look-check)

Reads  img/ui/<name>.png (sources drawn at 4x the target size, tools/draw_ui_icons.py)
Writes src/ui/icons.{c,h}   const lv_image_dsc_t RGB565A8 with a real 8-bit alpha plane
                            (no magenta key, no 1-bit hardening), drawn straight from
                            flash: no heap, no filesystem.

Deterministic: a second run leaves both files byte-identical. To add an icon: drop a PNG
into img/ui/ (any size), add a row to ICONS below, run `bun run icons`.
"""
import os
import sys

import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "img", "ui")
OUT_C = os.path.join(ROOT, "src", "ui", "icons.c")
OUT_H = os.path.join(ROOT, "src", "ui", "icons.h")

# (C symbol, source png, width, height[, "flip"]).  Symbol = icon_<symbol>. "flip" = mirrored left-right.
ICONS = [
    # actions + context actions, 20 px
    ("bowl", "bowl", 20, 20), ("drop", "drop", 20, 20), ("ball", "ball", 20, 20),
    ("soap", "soap", 20, 20), ("book", "book", 20, 20),
    ("house", "house", 20, 20), ("medicine", "medicine", 20, 20),
    ("moon", "moon", 20, 20), ("treat", "treat", 20, 20), ("gear", "gear", 20, 20),
    # grove-and-rooms: the Games corner's catch / memory buttons, and the "not bedtime yet" bubble
    ("catch", "catch", 20, 20), ("memory", "memory", 20, 20), ("sun", "sun", 20, 20),
    # fresh-days-and-wardrobe D8: the Bedroom's wardrobe button
    ("hanger", "hanger", 20, 20),
    # need icons: tummy / drink / fun / clean, in the top bar (12) and the bubble (16)
    ("need_hunger_12", "bowl", 12, 12), ("need_thirst_12", "drop", 12, 12),
    ("need_fun_12", "ball", 12, 12), ("need_clean_12", "soap", 12, 12),
    ("need_hunger_16", "bowl", 16, 16), ("need_thirst_16", "drop", 16, 16),
    ("need_fun_16", "ball", 16, 16), ("need_clean_16", "soap", 16, 16),
    # wish pictures for the thought bubble (books-tricks-wishes D9): 40 px, the same size as an
    # animal's food, from the 4x action sources (80 -> 40, the glass source is drawn for this)
    ("wish_glass", "glass", 40, 40), ("wish_ball", "ball", 40, 40),
    ("wish_soap", "soap", 40, 40), ("wish_medicine", "medicine", 40, 40),
    # battery-awareness D3, D6: the plug thought (40 px, drawn at 4x = 160) and the charge-me screen (64 px, 256)
    ("wish_plug", "wish_plug", 40, 40), ("plug_big", "plug_big", 64, 64),
    # fresh-days-and-wardrobe D5: today's idea in the thought bubble, 40 px like a wish (never a wish's
    # picture: a tub, not soap; a hug, not a heart), from 20 px sources; book / Catch / Memory reuse the
    # button sources. The idea mark (16 px) sits in the cloud's corner beside the picture.
    ("idea_pond", "idea_pond", 40, 40), ("idea_swing", "idea_swing", 40, 40),
    ("idea_treehouse", "idea_treehouse", 40, 40), ("idea_book", "book", 40, 40),
    ("idea_catch", "catch", 40, 40), ("idea_memory", "memory", 40, 40),
    ("idea_bathtub", "idea_bathtub", 40, 40), ("idea_hug", "idea_hug", 40, 40),
    ("idea_mark", "idea_mark", 16, 16),
    # fresh-days-and-wardrobe D6: the morning dream's mark (16 px), in the same corner as the idea mark
    ("dream_mark", "dream_mark", 16, 16), ("snow_cloud", "snow_cloud", 40, 40),
    # fresh-days-and-wardrobe D7: the day's visitor in the Grove, about 32 px, drawn at its own size. The side-view
    # critters face left; a fifth field "flip" mirrors the source, their facing-right frame (no transform at run
    # time). The butterfly's second frame is its wings up.
    ("visitor_butterfly", "visitor_butterfly", 32, 26), ("visitor_butterfly_up", "visitor_butterfly_up", 32, 26),
    ("visitor_ladybug", "visitor_ladybug", 28, 20), ("visitor_ladybug_r", "visitor_ladybug", 28, 20, "flip"),
    ("visitor_snail", "visitor_snail", 32, 24), ("visitor_snail_r", "visitor_snail", 32, 24, "flip"),
    ("visitor_bird", "visitor_bird", 26, 26), ("visitor_bird_r", "visitor_bird", 26, 26, "flip"),
    ("visitor_hedgehog", "visitor_hedgehog", 32, 24), ("visitor_hedgehog_r", "visitor_hedgehog", 32, 24, "flip"),
    ("visitor_frog", "visitor_frog", 30, 26),
    # particles, 12 px
    ("p_heart", "p_heart", 12, 12), ("p_star", "p_star", 12, 12), ("p_spark", "p_spark", 12, 12),
    ("p_flake", "p_flake", 12, 12), ("p_petal", "p_petal", 12, 12), ("p_leaf", "p_leaf", 12, 12),
    ("p_drop", "p_drop", 12, 12),   # fresh-days-and-wardrobe D7: the rain day
    # props
    ("cake", "cake", 40, 42), ("pumpkin", "pumpkin", 26, 22),
]


def load(name, w, h, flip=False):
    """Source PNG -> straight-alpha RGBA at w x h (LANCZOS; premultiplied while
    resampling so transparent edges do not bleed their colour); flip = mirrored left-right."""
    im = Image.open(os.path.join(SRC, name + ".png")).convert("RGBA")
    if flip:
        im = im.transpose(Image.FLIP_LEFT_RIGHT)
    a = np.asarray(im).astype(np.float64)
    a[..., :3] *= a[..., 3:4] / 255.0
    chans = [Image.fromarray(a[..., i].astype(np.float32), "F").resize((w, h), Image.LANCZOS) for i in range(4)]
    out = np.stack([np.asarray(c) for c in chans], axis=-1)
    alpha = np.clip(out[..., 3], 0, 255)
    rgb = np.where(alpha[..., None] > 0, out[..., :3] * 255.0 / np.maximum(alpha[..., None], 1e-6), 0)
    res = np.concatenate([np.clip(rgb, 0, 255), alpha[..., None]], axis=-1)
    return np.rint(res).astype(np.uint8)


def rgb565a8(rgba):
    """LVGL RGB565A8: RGB565 plane (little-endian) then the A8 plane."""
    r = rgba[..., 0].astype(np.uint16)
    g = rgba[..., 1].astype(np.uint16)
    b = rgba[..., 2].astype(np.uint16)
    c565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
    return c565.astype("<u2").tobytes() + rgba[..., 3].tobytes()


def emit(rows):
    c = ["/* GENERATED by tools/ui_icons.py from img/ui/*.png -- do not edit.",
         "   Regenerate: bun run icons",
         "   LVGL RGB565A8: RGB565 plane (LE) then A8 plane, stride = w*2. const -> flash. */",
         '#include "icons.h"', ""]
    h = ["/* GENERATED by tools/ui_icons.py -- do not edit. Regenerate: bun run icons */",
         "#pragma once", "#include <lvgl.h>", "", "#ifdef __cplusplus", 'extern "C" {', "#endif", ""]
    total = 0
    for sym, rgba in rows:
        hh, w = rgba.shape[:2]
        data = rgb565a8(rgba)
        total += len(data)
        c.append(f"static const uint8_t LV_ATTRIBUTE_LARGE_CONST __attribute__((aligned(4))) icon_{sym}_map[{len(data)}] = {{")
        for i in range(0, len(data), 24):
            c.append("  " + ",".join(f"0x{b:02x}" for b in data[i:i + 24]) + ",")
        c.append("};")
        c.append(f"const lv_image_dsc_t icon_{sym} = {{")
        c.append("  .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565A8,")
        c.append(f"             .flags = 0, .w = {w}, .h = {hh}, .stride = {w * 2}}},")
        c.append(f"  .data_size = {len(data)}, .data = icon_{sym}_map}};")
        c.append("")
        h.append(f"extern const lv_image_dsc_t icon_{sym};   /* {w}x{hh} */")
    h += ["", "#ifdef __cplusplus", "}", "#endif", ""]
    return "\n".join(c), "\n".join(h), total


def sheet(rows, path):
    """Zoomed contact sheet on mid-pink / navy / cream tiles, for a look-check."""
    Z = 6
    bgs = [(0xFF, 0xD0, 0xE7), (0x14, 0x1D, 0x45), (0xC9, 0xF5, 0xD6)]
    cell, cols = 48 * Z // 2, 7
    nrows = (len(rows) + cols - 1) // cols
    img = Image.new("RGB", (cols * cell, nrows * cell * len(bgs) // 1), (255, 255, 255))
    for bi, bg in enumerate(bgs):
        for i, (sym, rgba) in enumerate(rows):
            tile = Image.new("RGBA", (cell, cell), bg + (255,))
            ic = Image.fromarray(rgba, "RGBA")
            ic = ic.resize((ic.width * Z, ic.height * Z), Image.NEAREST)
            ic.thumbnail((cell, cell), Image.NEAREST)
            tile.alpha_composite(ic, ((cell - ic.width) // 2, (cell - ic.height) // 2))
            img.paste(tile.convert("RGB"), ((i % cols) * cell, (bi * nrows + i // cols) * cell))
    img.save(path)


def main():
    rows = [(r[0], load(r[1], r[2], r[3], len(r) > 4 and r[4] == "flip")) for r in ICONS]
    c, h, total = emit(rows)
    os.makedirs(os.path.dirname(OUT_C), exist_ok=True)
    with open(OUT_C, "w", newline="\n") as f:
        f.write(c)
    with open(OUT_H, "w", newline="\n") as f:
        f.write(h)
    print(f"{len(rows)} icons, {total} B of const data -> src/ui/icons.{{c,h}}")
    if "--sheet" in sys.argv:
        sheet(rows, sys.argv[sys.argv.index("--sheet") + 1])


if __name__ == "__main__":
    main()
