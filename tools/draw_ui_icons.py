#!/usr/bin/env python3
"""Draw the candy UI icon sources into img/ui/*.png (candy-redesign D6).

  bun run icons:draw      # = .venv/bin/python tools/draw_ui_icons.py

The sources are hand-drawn with Pillow at 4x the target size (anti-aliased by the
LANCZOS downscale in tools/ui_icons.py). Deterministic: a re-run on unchanged code
rewrites byte-identical PNGs. Edit a shape here (or replace a PNG in img/ui/ with
your own art at 4x size) and run `bun run icons` to regenerate src/ui/icons.{c,h}.

Sizes (target px; the PNG here is 4x): actions + context + game/bubble pictures 20, particles 12,
cake 40x42, pumpkin 26x22, plug 40 and 64. The four need icons (12 / 16 px) are made from the
bowl / drop / ball / soap sources by ui_icons.py, and so are the four 40 px wish
icons (books-tricks-wishes D9) from glass / ball / soap / medicine. The idea pictures
(fresh-days-and-wardrobe D5) are 20 px sources shown at 40 (idea_*, plus book / catch / memory),
and the idea mark and the dream mark (D6) are 16 px.
"""
import math
import os
import sys

from PIL import Image, ImageDraw

K = 4
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "img", "ui")

INK = (0x4A, 0x25, 0x40, 255)
PINK = (0xFF, 0x4F, 0x9A, 255)
PINK_D = (0xC2, 0x2E, 0x72, 255)
PINK_L = (0xFF, 0xB3, 0xD9, 255)
WHITE = (255, 255, 255, 255)
CREAM = (0xFF, 0xF4, 0xDC, 255)
SUN = (0xFF, 0xC8, 0x2E, 255)
SUN_D = (0xD9, 0x96, 0x0A, 255)
ORANGE = (0xFF, 0x8A, 0x3D, 255)
ORANGE_D = (0xC2, 0x58, 0x14, 255)
BLUE = (0x4A, 0xA8, 0xE8, 255)
BLUE_D = (0x2A, 0x78, 0xB8, 255)
BLUE_L = (0xC4, 0xE8, 0xFF, 255)
GREEN = (0x4C, 0xC0, 0x7A, 255)
GREEN_D = (0x1B, 0x7A, 0x51, 255)
BROWN = (0x9A, 0x5C, 0x2E, 255)
BROWN_D = (0x6B, 0x3A, 0x1A, 255)
LAV = (0xB0, 0x8C, 0xF0, 255)
RED = (0xE8, 0x3E, 0x4E, 255)


def canvas(w, h):
    im = Image.new("RGBA", (w * K, h * K), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)


def S(*pts):
    return [(x * K, y * K) for x, y in pts]


def box(x0, y0, x1, y1):
    return [x0 * K, y0 * K, x1 * K, y1 * K]


def circle(d, cx, cy, r, fill, outline=None, w=0.8):
    d.ellipse(box(cx - r, cy - r, cx + r, cy + r), fill=fill, outline=outline, width=int(w * K) if outline else 0)


def poly(d, pts, fill, outline=None, w=0.8):
    d.polygon(S(*pts), fill=fill)
    if outline:
        d.line(S(*pts, pts[0]), fill=outline, width=int(w * K), joint="curve")


def save(im, name):
    os.makedirs(OUT, exist_ok=True)
    im.save(os.path.join(OUT, name + ".png"), optimize=True)


def heart_pts(cx, cy, s, n=40):
    """Parametric heart, width ~2s, centred at (cx, cy)."""
    pts = []
    for i in range(n):
        t = 2 * math.pi * i / n
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        pts.append((cx + x * s / 17.0, cy - y * s / 17.0))
    return pts


# ----------------------------------------------------------------- actions (20 px)
def bowl():
    im, d = canvas(20, 20)
    for cx, cy in [(6.5, 8.5), (10, 6.2), (13.5, 8.5), (8.3, 10)]:
        circle(d, cx, cy, 2.6, ORANGE, ORANGE_D, 0.7)
    d.pieslice(box(1.5, 2.5, 18.5, 19), 0, 180, fill=PINK, outline=PINK_D, width=int(0.8 * K))
    d.rounded_rectangle(box(0.8, 10.6, 19.2, 13.0), radius=1.2 * K, fill=PINK_L, outline=PINK_D, width=int(0.7 * K))
    circle(d, 6.2, 15.2, 1.0, WHITE)
    save(im, "bowl")


def drop():
    im, d = canvas(20, 20)
    poly(d, [(10, 1.2), (4.3, 10.2), (15.7, 10.2)], BLUE)
    circle(d, 10, 13, 6.2, BLUE)
    d.line(S((10, 1.2), (4.3, 10.2)), fill=BLUE_D, width=int(0.8 * K))
    d.line(S((10, 1.2), (15.7, 10.2)), fill=BLUE_D, width=int(0.8 * K))
    d.arc(box(3.8, 6.8, 16.2, 19.2), 20, 160, fill=BLUE_D, width=int(0.9 * K))
    d.ellipse(box(6.2, 11.2, 8.4, 14.6), fill=WHITE)
    save(im, "drop")


def ball():
    im, d = canvas(20, 20)
    circle(d, 10, 10, 8.6, PINK, None)
    stripes, sd = canvas(20, 20)   # decoration, clipped to the ball below
    sd.line(S((10, 1.0), (10, 19.0)), fill=WHITE, width=int(1.1 * K))
    sd.arc(box(-6, 1, 6, 19), 300, 60, fill=WHITE, width=int(1.1 * K))
    sd.arc(box(14, 1, 26, 19), 120, 240, fill=WHITE, width=int(1.1 * K))
    clip = Image.new("L", im.size, 0)
    ImageDraw.Draw(clip).ellipse(box(1.4, 1.4, 18.6, 18.6), fill=255)
    im.paste(stripes, (0, 0), Image.composite(stripes.getchannel("A"), Image.new("L", im.size, 0), clip))
    d.ellipse(box(1.4, 1.4, 18.6, 18.6), outline=PINK_D, width=int(0.9 * K))
    d.ellipse(box(5.2, 4.2, 8.2, 7.2), fill=(255, 255, 255, 170))
    save(im, "ball")


def soap():
    im, d = canvas(20, 20)
    for cx, cy, r in [(7.2, 12.2, 5.6), (14.2, 6.6, 4.0), (15.2, 14.8, 2.8)]:
        circle(d, cx, cy, r, BLUE_L, BLUE, 0.8)
        d.ellipse(box(cx - r * 0.62, cy - r * 0.62, cx - r * 0.12, cy - r * 0.12), fill=WHITE)
    save(im, "soap")


def glass():
    """A candy tumbler of water with a striped straw: the 'thirsty' wish picture (drawn as the
    20 px source, shown at 40 px as wish_glass). Same read as src/ui/drink.cpp: a wide rim, a body
    tapering to a thick base, water below a lighter surface, a shine, and a striped straw that bends."""
    im, d = canvas(20, 20)
    body = [(3.4, 4.2), (14.6, 4.2), (13.4, 18.6), (4.6, 18.6)]
    mask = Image.new("L", im.size, 0)
    ImageDraw.Draw(mask).polygon(S(*body), fill=255)

    inner = Image.new("RGBA", im.size, (0, 0, 0, 0))     # glass tint, water and base, clipped to the body
    idr = ImageDraw.Draw(inner)
    idr.rectangle(box(0, 0, 20, 20), fill=(0xE6, 0xF6, 0xFF, 255))      # empty glass
    idr.rectangle(box(0, 8.2, 20, 20), fill=BLUE)                        # water
    idr.rectangle(box(0, 8.2, 20, 9.7), fill=(0x9A, 0xD8, 0xFF, 255))    # lighter surface
    idr.rectangle(box(0, 16.0, 20, 20), fill=BLUE_L)                     # thick glass base
    idr.line(S((0, 16.0), (20, 16.0)), fill=BLUE_D, width=int(0.5 * K))
    im.paste(inner, (0, 0), mask)

    d.line(S(*body, body[0]), fill=BLUE_D, width=int(0.9 * K), joint="curve")   # outline
    d.rounded_rectangle(box(2.6, 3.3, 15.4, 4.9), radius=0.8 * K, fill=WHITE, outline=BLUE_D, width=int(0.8 * K))  # rim
    d.rounded_rectangle(box(4.9, 6.4, 6.0, 14.6), radius=0.55 * K, fill=WHITE)  # shine
    d.ellipse(box(6.6, 10.6, 7.7, 11.7), fill=(255, 255, 255, 190))             # bubble

    path = [(10.2, 14.2), (11.6, 2.7), (14.8, 2.7)]     # straw: up through the water, over the rim, bends
    d.line(S(*path), fill=PINK_D, width=int(2.3 * K), joint="curve")      # dark edge
    for p in path:
        circle(d, p[0], p[1], 1.15, PINK_D)
    d.line(S(*path), fill=PINK, width=int(1.5 * K), joint="curve")
    for p in path:
        circle(d, p[0], p[1], 0.75, PINK)
    (x0, y0), (x1, y1) = path[0], path[1]
    for t in (0.22, 0.52, 0.82):                                           # white stripes on the upright
        a = (x0 + (x1 - x0) * t, y0 + (y1 - y0) * t)
        b = (x0 + (x1 - x0) * (t + 0.12), y0 + (y1 - y0) * (t + 0.12))
        d.line(S(a, b), fill=WHITE, width=int(1.5 * K))
    # centre the whole picture (the bent straw widens the right side)
    shifted = Image.new("RGBA", im.size, (0, 0, 0, 0))
    shifted.paste(im, (int(1.2 * K), -1))
    im = shifted
    save(im, "glass")


def book():
    im, d = canvas(20, 20)
    poly(d, [(0.8, 4.2), (10, 5.8), (19.2, 4.2), (19.2, 17.2), (10, 18.8), (0.8, 17.2)], PINK, PINK_D)
    poly(d, [(2.2, 3.6), (10, 5.4), (10, 16.8), (2.2, 15.0)], CREAM, BROWN)
    poly(d, [(17.8, 3.6), (10, 5.4), (10, 16.8), (17.8, 15.0)], CREAM, BROWN)
    for i in range(3):
        y = 7.0 + i * 2.4
        d.line(S((3.6, y - 0.2), (8.4, y + 0.9)), fill=(0xC9, 0xA8, 0x86, 255), width=int(0.7 * K))
        d.line(S((16.4, y - 0.2), (11.6, y + 0.9)), fill=(0xC9, 0xA8, 0x86, 255), width=int(0.7 * K))
    d.line(S((10, 5.4), (10, 16.8)), fill=BROWN, width=int(0.8 * K))
    save(im, "book")


# ----------------------------------------------------------------- context actions (20 px)
def house():
    im, d = canvas(20, 20)
    poly(d, [(4, 9.5), (16, 9.5), (16, 18), (4, 18)], (0xFF, 0xE6, 0xA8, 255), BROWN)
    poly(d, [(10, 1.6), (1.2, 10.2), (18.8, 10.2)], PINK, PINK_D)
    d.rounded_rectangle(box(8.2, 12.6, 11.8, 18), radius=1.2 * K, fill=BROWN, outline=BROWN_D, width=int(0.5 * K))
    d.rectangle(box(5.2, 11.6, 7.4, 13.8), fill=BLUE_L, outline=BROWN, width=int(0.5 * K))
    d.rectangle(box(12.6, 11.6, 14.8, 13.8), fill=BLUE_L, outline=BROWN, width=int(0.5 * K))
    save(im, "house")


def medicine():
    big, d = canvas(20, 20)
    cap = Image.new("RGBA", (20 * K, 20 * K), (0, 0, 0, 0))
    cd = ImageDraw.Draw(cap)
    cd.rounded_rectangle(box(1.5, 6.4, 18.5, 13.6), radius=3.6 * K, fill=WHITE)
    cd.rounded_rectangle(box(1.5, 6.4, 10, 13.6), radius=3.6 * K, fill=RED)
    cd.rectangle(box(6, 6.4, 10, 13.6), fill=RED)
    cd.rounded_rectangle(box(1.5, 6.4, 18.5, 13.6), radius=3.6 * K, outline=(0x8A, 0x20, 0x34, 255), width=int(0.8 * K))
    cd.line(S((10, 6.6), (10, 13.4)), fill=(0x8A, 0x20, 0x34, 255), width=int(0.6 * K))
    cd.line(S((4.4, 8.2), (8, 8.2)), fill=(255, 255, 255, 150), width=int(0.8 * K))
    cap = cap.rotate(40, resample=Image.BICUBIC)
    big.alpha_composite(cap)
    save(big, "medicine")


def moon():
    im, d = canvas(20, 20)
    m = Image.new("L", im.size, 0)
    md = ImageDraw.Draw(m)
    md.ellipse(box(2, 2, 18, 18), fill=255)
    md.ellipse(box(6.2, -0.6, 21.2, 14.4), fill=0)
    fill = Image.new("RGBA", im.size, SUN)
    im.paste(fill, (0, 0), m)
    d.arc(box(2, 2, 18, 18), 100, 260, fill=SUN_D, width=int(0.9 * K))
    poly(d, [(15.6, 11.6), (16.2, 13.4), (18, 13.6), (16.6, 14.7), (17, 16.6), (15.6, 15.5), (14.2, 16.6), (14.6, 14.7), (13.2, 13.6), (15, 13.4)], SUN, SUN_D, 0.4)
    save(im, "moon")


def gear():
    """Grown-ups' settings gear for the picker (white on the deep-pink button)."""
    im, d = canvas(20, 20)
    cx = cy = 10
    for i in range(8):
        a = math.radians(i * 45)
        ca, sa = math.cos(a), math.sin(a)
        px, py = -sa, ca
        pts = [(cx + ca * 5.5 + px * 1.9, cy + sa * 5.5 + py * 1.9), (cx + ca * 9 + px * 1.5, cy + sa * 9 + py * 1.5),
               (cx + ca * 9 - px * 1.5, cy + sa * 9 - py * 1.5), (cx + ca * 5.5 - px * 1.9, cy + sa * 5.5 - py * 1.9)]
        poly(d, pts, WHITE)
    circle(d, cx, cy, 6.6, WHITE)
    circle(d, cx, cy, 2.6, PINK_D)
    save(im, "gear")


def treat():
    im, d = canvas(20, 20)
    poly(d, [(5.2, 10), (0.8, 5.2), (0.8, 14.8)], PINK_L, PINK_D, 0.7)
    poly(d, [(14.8, 10), (19.2, 5.2), (19.2, 14.8)], PINK_L, PINK_D, 0.7)
    circle(d, 10, 10, 6.2, PINK, PINK_D, 0.9)
    d.arc(box(4.2, 4.2, 15.8, 15.8), 200, 330, fill=WHITE, width=int(1.0 * K))
    d.line(S((7, 5.4), (13, 14.6)), fill=(255, 255, 255, 190), width=int(1.1 * K))
    circle(d, 7.6, 7.2, 1.0, WHITE)
    save(im, "treat")


# ----------------------------------------------------------------- grove-and-rooms (20 px)
def catch():
    """The Catch game button: a woven basket with food falling into it. The two pieces of food are
    drawn before the rim so the front of the basket hides the lower part of the one that is landing."""
    im, d = canvas(20, 20)
    TAN = (0xC9, 0xA8, 0x86, 255)
    circle(d, 6.2, 5.5, 3.0, RED, (0x8A, 0x20, 0x34, 255), 0.7)                    # apple, still high
    poly(d, [(6.4, 2.9), (6.6, 1.4), (8.6, 1.4), (8.2, 2.7)], GREEN, GREEN_D, 0.4)  # its leaf
    d.ellipse(box(4.4, 3.9, 5.7, 5.2), fill=(255, 255, 255, 200))
    circle(d, 13.2, 8.2, 3.2, ORANGE, ORANGE_D, 0.7)                                 # orange, landing
    d.ellipse(box(11.5, 6.4, 12.9, 7.8), fill=(255, 255, 255, 190))
    poly(d, [(3.3, 11.4), (16.7, 11.4), (14.7, 18.6), (5.3, 18.6)], BROWN, BROWN_D, 0.8)   # basket body
    for y in (14.0, 16.4):                                                                # weave
        d.line(S((4.5 + (y - 11.4) * 0.28, y), (15.5 - (y - 11.4) * 0.28, y)), fill=TAN, width=int(0.7 * K))
    for x in (7.4, 10, 12.6):
        d.line(S((x, 12.6), (x + (x - 10) * 0.06, 17.8)), fill=TAN, width=int(0.7 * K))
    d.rounded_rectangle(box(1.6, 9.6, 18.4, 12.4), radius=1.3 * K, fill=TAN, outline=BROWN_D, width=int(0.8 * K))  # rim
    save(im, "catch")


def memory():
    """The Memory game button: two playing cards, the back one face-down and the front one face-up."""
    im, d = canvas(20, 20)

    def card(face_up, angle, dx, dy):
        c = Image.new("RGBA", (20 * K, 20 * K), (0, 0, 0, 0))
        cd = ImageDraw.Draw(c)
        x0, y0, x1, y1 = 5.8, 3.4, 14.2, 16.6
        if face_up:
            cd.rounded_rectangle(box(x0, y0, x1, y1), radius=1.6 * K, fill=CREAM, outline=BROWN, width=int(0.8 * K))
            poly(cd, [(10, 6.0), (11.1, 8.5), (13.4, 8.7), (11.7, 10.3), (12.3, 12.7), (10, 11.4), (7.7, 12.7), (8.3, 10.3),
                      (6.6, 8.7), (8.9, 8.5)], SUN, SUN_D, 0.4)
        else:
            cd.rounded_rectangle(box(x0, y0, x1, y1), radius=1.6 * K, fill=PINK, outline=PINK_D, width=int(0.8 * K))
            cd.rounded_rectangle(box(x0 + 1.5, y0 + 1.5, x1 - 1.5, y1 - 1.5), radius=0.8 * K, outline=PINK_L, width=int(0.6 * K))
            poly(cd, [(10, 6.8), (11.8, 10), (10, 13.2), (8.2, 10)], WHITE)
        c = c.rotate(angle, resample=Image.BICUBIC, center=(10 * K, 10 * K))
        shifted = Image.new("RGBA", c.size, (0, 0, 0, 0))
        shifted.paste(c, (int(dx * K), int(dy * K)))
        return shifted

    im.alpha_composite(card(False, 12, -3.3, 0.4))
    im.alpha_composite(card(True, -8, 3.3, 0.6))
    save(im, "memory")


def sun():
    """A sun with eight rays: the 'not bedtime yet' speech-bubble picture (same yellows as the moon)."""
    im, d = canvas(20, 20)
    cx = cy = 10
    rays = []
    for i in range(8):
        a = math.radians(i * 45)
        r0, r1 = (6.0, 7.9) if i % 2 == 0 else (6.0, 7.3)
        rays.append(((cx + r0 * math.cos(a), cy + r0 * math.sin(a)), (cx + r1 * math.cos(a), cy + r1 * math.sin(a))))
    for w, rr, col in ((2.6, 1.3, SUN_D), (1.4, 0.7, SUN)):          # dark edge first, then the yellow core
        for p0, p1 in rays:
            d.line(S(p0, p1), fill=col, width=int(w * K))
            circle(d, p0[0], p0[1], rr, col)
            circle(d, p1[0], p1[1], rr, col)
    circle(d, cx, cy, 5.0, SUN, SUN_D, 0.9)
    d.ellipse(box(6.8, 6.4, 8.8, 8.4), fill=(255, 255, 255, 200))
    save(im, "sun")


def plug(size, name):
    """An electrical plug with a yellow lightning bolt: the 'charge me' picture (battery-awareness D3, D6).
    The same drawing at two sizes, wish_plug in the thought bubble (40) and plug_big on the charge-me screen (64).
    Drawn straight at the size, in 40-unit design coordinates scaled by u: two grey metal prongs, a green body
    with a darker outline (the weight of the glass), a strain-relief neck with a short cable that curls to the
    right, and a sunny bolt. Green reads as 'charging' and keeps clear of the pink ball and the blue glass."""
    u = size / 40.0
    im, d = canvas(size, size)
    METAL, METAL_D = (0xD3, 0xDB, 0xE8, 255), (0x55, 0x66, 0x84, 255)

    def P(*pts):
        return [(x * u * K, y * u * K) for x, y in pts]

    def B(x0, y0, x1, y1):
        return [x0 * u * K, y0 * u * K, x1 * u * K, y1 * u * K]

    def W(w):
        return max(1, int(round(w * u * K)))

    def bez(p0, p1, p2, p3, n=24):
        out = []
        for i in range(n + 1):
            t = i / n
            a, b, c, e = (1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3
            out.append((a * p0[0] + b * p1[0] + c * p2[0] + e * p3[0], a * p0[1] + b * p1[1] + c * p2[1] + e * p3[1]))
        return out

    for x0 in (10.4, 24.1):                                                   # prongs, under the body
        d.rounded_rectangle(B(x0, 1.0, x0 + 5.5, 14.5), radius=1.6 * u * K, fill=METAL, outline=METAL_D, width=W(1.6))
        d.rounded_rectangle(B(x0 + 1.3, 3.2, x0 + 2.4, 9.0), radius=0.5 * u * K, fill=WHITE)           # shine

    cable = bez((20, 32), (20, 38.6), (27, 39.8), (32.6, 35.4))              # cable: dark edge, then the core
    d.line(P(*cable), fill=GREEN_D, width=W(5.4), joint="curve")
    for p in (cable[0], cable[-1]):
        circle(d, p[0] * u, p[1] * u, 2.7 * u, GREEN_D)
    d.line(P(*cable), fill=GREEN, width=W(3.4), joint="curve")
    for p in (cable[0], cable[-1]):
        circle(d, p[0] * u, p[1] * u, 1.7 * u, GREEN)

    d.rounded_rectangle(B(14.4, 28.6, 25.6, 34.0), radius=2.2 * u * K, fill=GREEN, outline=GREEN_D, width=W(1.7))   # neck
    d.rounded_rectangle(B(6.2, 11.2, 33.8, 32.0), radius=7.0 * u * K, fill=GREEN, outline=GREEN_D, width=W(1.9))    # body
    d.rounded_rectangle(B(9.2, 14.4, 11.0, 22.4), radius=0.9 * u * K, fill=(255, 255, 255, 170))                    # shine

    bolt = [(23.0, 12.4), (13.2, 22.6), (19.4, 22.6), (16.6, 30.6), (27.0, 18.8), (21.2, 18.8)]       # lightning bolt
    d.polygon(P(*bolt), fill=SUN)
    d.line(P(*bolt, bolt[0]), fill=SUN_D, width=W(1.1), joint="curve")

    # centre the picture on the canvas from its own extent (the cable curls to one side)
    x0, y0, x1, y1 = im.getchannel("A").getbbox()
    shifted = Image.new("RGBA", im.size, (0, 0, 0, 0))
    shifted.paste(im, (int(round((im.width - (x1 - x0)) / 2 - x0)), int(round((im.height - (y1 - y0)) / 2 - y0))))
    save(shifted, name)


# ----------------------------------------------------------------- particles (12 px)
def particles():
    im, d = canvas(12, 12)
    d.polygon(S(*heart_pts(6, 6.4, 5.6)), fill=PINK, outline=PINK_D)
    d.ellipse(box(3.2, 3.0, 4.8, 4.6), fill=(255, 255, 255, 210))
    save(im, "p_heart")

    im, d = canvas(12, 12)
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        r = 5.6 if i % 2 == 0 else 2.4
        pts.append((6 + r * math.cos(a), 6.4 + r * math.sin(a)))
    poly(d, pts, SUN, SUN_D, 0.5)
    save(im, "p_star")

    im, d = canvas(12, 12)
    pts = []
    for i in range(8):
        a = -math.pi / 2 + i * math.pi / 4
        r = 5.6 if i % 2 == 0 else 1.3
        pts.append((6 + r * math.cos(a), 6 + r * math.sin(a)))
    poly(d, pts, (255, 246, 190, 255), (255, 214, 90, 255), 0.4)
    save(im, "p_spark")

    im, d = canvas(12, 12)
    for a in (0, 60, 120):
        r = math.radians(a)
        d.line(S((6 - 5.2 * math.cos(r), 6 - 5.2 * math.sin(r)), (6 + 5.2 * math.cos(r), 6 + 5.2 * math.sin(r))),
               fill=WHITE, width=int(1.0 * K))
    circle(d, 6, 6, 1.2, WHITE)
    save(im, "p_flake")

    im, d = canvas(12, 12)
    petal = Image.new("RGBA", (12 * K, 12 * K), (0, 0, 0, 0))
    pd = ImageDraw.Draw(petal)
    pd.ellipse(box(3.4, 1.0, 8.6, 11.0), fill=PINK_L, outline=(0xF0, 0x7A, 0xB4, 255), width=int(0.5 * K))
    petal = petal.rotate(35, resample=Image.BICUBIC)
    im.alpha_composite(petal)
    save(im, "p_petal")

    im, d = canvas(12, 12)
    leaf = Image.new("RGBA", (12 * K, 12 * K), (0, 0, 0, 0))
    ld = ImageDraw.Draw(leaf)
    ld.ellipse(box(3.2, 0.8, 8.8, 11.2), fill=(0xE8, 0x7A, 0x2E, 255), outline=(0xA8, 0x4A, 0x14, 255), width=int(0.5 * K))
    ld.line(S((6, 1.6), (6, 10.4)), fill=(0xA8, 0x4A, 0x14, 255), width=int(0.5 * K))
    leaf = leaf.rotate(-30, resample=Image.BICUBIC)
    im.alpha_composite(leaf)
    save(im, "p_leaf")

    # the rain day's drop (fresh-days-and-wardrobe D7): a slim tear, darker rim so it reads on a light sky
    im, d = canvas(12, 12)
    poly(d, [(6, 0.8), (3.6, 7.0), (8.4, 7.0)], BLUE, None, 0)
    circle(d, 6, 8.0, 2.7, BLUE)
    d.line(S((6, 0.8), (3.5, 7.2)), fill=BLUE_D, width=int(0.6 * K))
    d.line(S((6, 0.8), (8.5, 7.2)), fill=BLUE_D, width=int(0.6 * K))
    d.arc(box(3.3, 5.3, 8.7, 10.7), 0, 180, fill=BLUE_D, width=int(0.6 * K))
    d.ellipse(box(4.6, 6.6, 5.8, 8.6), fill=BLUE_L)
    save(im, "p_drop")


# ----------------------------------------------------------------- props
def cake():
    im, d = canvas(40, 42)
    d.rounded_rectangle(box(3, 27, 37, 40), radius=2.5 * K, fill=PINK_L, outline=PINK_D, width=int(0.9 * K))
    d.rounded_rectangle(box(8, 15, 32, 28), radius=2.5 * K, fill=(0xFF, 0xE6, 0xA8, 255), outline=SUN_D, width=int(0.9 * K))
    for x in range(8, 33, 4):   # icing drips
        circle(d, x + 2, 28.2, 2.2, WHITE, None)
    d.rectangle(box(8, 23.5, 32, 27.5), fill=WHITE)
    for x in range(4, 37, 5):
        circle(d, x + 2, 33.5, 1.1, PINK)
    for cx in (13, 20, 27):
        d.rounded_rectangle(box(cx - 1.4, 8, cx + 1.4, 16), radius=0.6 * K, fill=(0xB0, 0xDC, 0xFF, 255), outline=BLUE_D, width=int(0.5 * K))
        d.ellipse(box(cx - 1.7, 2.6, cx + 1.7, 8.4), fill=SUN, outline=ORANGE, width=int(0.5 * K))
    save(im, "cake")


def pumpkin():
    im, d = canvas(26, 22)
    for cx, w in [(6.5, 5.5), (19.5, 5.5), (10, 7.4), (16, 7.4)]:
        d.ellipse(box(cx - w, 5, cx + w, 20.5), fill=ORANGE, outline=ORANGE_D, width=int(0.8 * K))
    d.ellipse(box(7.4, 4.4, 18.6, 20.6), fill=(0xFF, 0x9A, 0x4E, 255), outline=ORANGE_D, width=int(0.8 * K))
    d.line(S((13, 5.4), (13, 20)), fill=ORANGE_D, width=int(0.6 * K))
    d.rounded_rectangle(box(11.6, 1.4, 14.6, 6.2), radius=1.0 * K, fill=GREEN, outline=GREEN_D, width=int(0.6 * K))
    save(im, "pumpkin")


# ----------------------------------------------------------------- fresh-days-and-wardrobe (20 px)
def hanger():
    """The wardrobe button: a candy coat hanger (a gold hook over a pink triangle with a round bar)."""
    im, d = canvas(20, 20)
    d.arc(box(7.6, 0.9, 12.4, 5.7), 160, 380, fill=SUN_D, width=int(1.9 * K))     # the hook: dark edge ...
    d.arc(box(7.6, 0.9, 12.4, 5.7), 160, 380, fill=SUN, width=int(0.9 * K))       # ... and its gold core
    d.line(S((12.3, 4.0), (10, 7.2)), fill=SUN_D, width=int(1.9 * K))
    d.line(S((12.3, 4.0), (10, 7.2)), fill=SUN, width=int(0.9 * K))
    body = [(10, 7.0), (1.4, 15.6), (18.6, 15.6)]
    for w, rr, col in ((2.8, 1.4, PINK_D), (1.6, 0.8, PINK)):                         # dark edge first, then the pink
        for a, b in ((body[0], body[1]), (body[0], body[2]), (body[1], body[2])):
            d.line(S(a, b), fill=col, width=int(w * K))
        for x, y in body:
            circle(d, x, y, rr, col)
    circle(d, 10, 7.2, 1.5, PINK, PINK_D, 0.6)                                        # the knot under the hook
    d.line(S((4.0, 14.6), (8.0, 14.6)), fill=(255, 255, 255, 190), width=int(0.6 * K))   # shine on the bar
    save(im, "hanger")


# ----------------------------------------------------------------- today's idea (fresh-days-and-wardrobe D5)
# The idea pictures for the thought bubble: 20 px sources shown at 40 px (idea_*), the size of a wish
# picture, so the idea mark fits in the cloud's corner beside them. None of them may look like a wish
# (food, glass, ball, soap, medicine): the bath is a tub with a duck (no bubbles), the cuddle two friends
# hugging (no heart). Book, Catch and Memory reuse their button sources.
def idea_pond():
    """A visit to the pond: a round pond in a grassy bank, a lily pad with a flower and two cattails."""
    im, d = canvas(20, 20)
    d.ellipse(box(0.6, 6.4, 19.4, 18.8), fill=GREEN, outline=GREEN_D, width=int(0.8 * K))     # the bank
    d.ellipse(box(2.2, 8.0, 17.8, 17.4), fill=BLUE, outline=BLUE_D, width=int(0.8 * K))       # the water
    d.arc(box(4.4, 10.6, 10.0, 14.6), 200, 320, fill=BLUE_L, width=int(0.8 * K))              # ripples
    d.arc(box(5.8, 12.2, 8.6, 14.2), 200, 320, fill=BLUE_L, width=int(0.6 * K))
    d.pieslice(box(10.4, 11.0, 16.4, 15.6), 20, 340, fill=GREEN, outline=GREEN_D, width=int(0.6 * K))   # lily pad
    for a in range(0, 360, 72):                                                                # its pink flower
        r = math.radians(a - 90)
        circle(d, 13.0 + 1.1 * math.cos(r), 12.6 + 1.1 * math.sin(r), 0.95, PINK_L, PINK_D, 0.4)
    circle(d, 13.0, 12.6, 0.6, SUN)
    for x, top in ((3.6, 1.4), (5.4, 3.0)):                                                    # cattails
        d.line(S((x, top + 2), (x + 0.3, 10.6)), fill=GREEN_D, width=int(0.7 * K))
        d.rounded_rectangle(box(x - 0.75, top + 1.2, x + 0.75, top + 4.6), radius=0.7 * K, fill=BROWN, outline=BROWN_D,
                            width=int(0.4 * K))
    save(im, "idea_pond")


def idea_swing():
    """A visit to the swing: a pink seat on two ropes from a leafy branch."""
    im, d = canvas(20, 20)
    d.rounded_rectangle(box(1.4, 1.6, 18.6, 4.0), radius=1.1 * K, fill=BROWN, outline=BROWN_D, width=int(0.7 * K))  # branch
    for cx, cy, r in ((2.4, 2.0, 2.3), (17.4, 1.8, 2.4), (15.0, 1.2, 1.6)):                                  # leaves
        circle(d, cx, cy, r, GREEN, GREEN_D, 0.6)
    for a, b in (((6.0, 3.6), (5.0, 14.4)), ((14.0, 3.6), (13.0, 14.4))):                                    # ropes
        d.line(S(a, b), fill=BROWN_D, width=int(1.3 * K))
        d.line(S(a, b), fill=(0xC9, 0xA8, 0x86, 255), width=int(0.6 * K))
    seat = Image.new("RGBA", im.size, (0, 0, 0, 0))                                                          # seat, tilted
    sd = ImageDraw.Draw(seat)
    sd.rounded_rectangle(box(2.6, 13.4, 15.4, 16.2), radius=1.2 * K, fill=PINK, outline=PINK_D, width=int(0.8 * K))
    sd.line(S((4.2, 14.2), (8.0, 14.2)), fill=(255, 255, 255, 190), width=int(0.6 * K))
    im.alpha_composite(seat.rotate(6, resample=Image.BICUBIC, center=(9 * K, 14.8 * K)))
    for x0, y0, x1, y1 in ((16.2, 10.8, 18.8, 11.8), (16.6, 13.4, 19.2, 13.8)):                              # swoosh
        d.line(S((x0, y0), (x1, y1)), fill=BLUE_L, width=int(0.8 * K))
    save(im, "idea_swing")


def idea_treehouse():
    """A visit to the treehouse: a little hut with a pink roof in a round tree, a ladder down."""
    im, d = canvas(20, 20)
    poly(d, [(8.6, 19.4), (11.4, 19.4), (11.0, 10.0), (9.0, 10.0)], BROWN, BROWN_D, 0.6)       # trunk
    for cx, cy, r in ((5.0, 7.4, 4.2), (15.0, 7.4, 4.2), (10.0, 4.6, 4.6), (10.0, 9.6, 4.0)):  # crown
        circle(d, cx, cy, r, GREEN_D)
    for cx, cy, r in ((5.0, 7.4, 3.5), (15.0, 7.4, 3.5), (10.0, 4.6, 3.9), (10.0, 9.6, 3.3)):
        circle(d, cx, cy, r, GREEN)
    d.rectangle(box(6.2, 9.4, 13.8, 14.6), fill=(0xFF, 0xE6, 0xA8, 255), outline=BROWN, width=int(0.6 * K))   # hut
    poly(d, [(10.0, 5.2), (4.8, 9.8), (15.2, 9.8)], PINK, PINK_D, 0.7)                         # roof
    d.rectangle(box(7.6, 10.8, 10.0, 13.0), fill=BLUE_L, outline=BROWN, width=int(0.4 * K))    # window
    d.rounded_rectangle(box(11.0, 11.0, 12.8, 14.6), radius=0.5 * K, fill=BROWN, outline=BROWN_D, width=int(0.3 * K))  # door
    d.rectangle(box(5.4, 14.4, 14.6, 15.4), fill=BROWN, outline=BROWN_D, width=int(0.3 * K))   # floor
    for x in (12.6, 14.6):                                                                     # ladder
        d.line(S((x, 15.2), (x + 0.4, 19.4)), fill=BROWN_D, width=int(0.6 * K))
    for y in (16.6, 18.2):
        d.line(S((12.6, y), (15.0, y)), fill=BROWN_D, width=int(0.5 * K))
    save(im, "idea_treehouse")


def idea_bathtub():
    """A bath: a clawfoot tub full of water with a yellow rubber duck (no soap bubbles: soap is the wish)."""
    im, d = canvas(20, 20)
    for x in (4.6, 15.4):                                                                      # gold feet
        circle(d, x, 17.8, 1.4, SUN, SUN_D, 0.5)
    d.chord(box(1.4, 3.6, 18.6, 18.0), 0, 180, fill=WHITE, outline=BLUE_D, width=int(0.8 * K))    # tub body
    d.ellipse(box(1.0, 8.6, 19.0, 12.6), fill=(0x9A, 0xD8, 0xFF, 255), outline=BLUE_D, width=int(0.8 * K))  # water in the rim
    d.arc(box(3.6, 9.8, 9.0, 11.8), 10, 170, fill=WHITE, width=int(0.5 * K))                   # a ripple
    d.line(S((4.0, 13.6), (5.0, 15.6)), fill=BLUE_L, width=int(0.8 * K))                       # shine on the tub
    circle(d, 12.6, 9.0, 3.0, SUN, SUN_D, 0.6)                                                 # duck body
    poly(d, [(9.6, 8.2), (11.0, 6.8), (11.8, 8.6)], SUN, SUN_D, 0.5)                           # its tail
    d.rectangle(box(9.4, 9.6, 16.0, 11.2), fill=(0x9A, 0xD8, 0xFF, 255))                       # floating: water in front
    d.arc(box(1.0, 8.6, 19.0, 12.6), 0, 180, fill=BLUE_D, width=int(0.8 * K))
    circle(d, 14.6, 5.4, 2.2, SUN, SUN_D, 0.6)                                                 # head
    poly(d, [(16.4, 5.2), (18.4, 5.8), (16.4, 6.6)], ORANGE, ORANGE_D, 0.4)                    # beak
    circle(d, 15.0, 4.8, 0.45, INK)                                                            # eye
    d.arc(box(11.0, 7.6, 14.0, 10.0), 200, 340, fill=SUN_D, width=int(0.5 * K))               # wing
    save(im, "idea_bathtub")


def idea_hug():
    """A cuddle: two round friends hugging cheek to cheek, eyes shut (no heart: a heart is a daydream)."""
    im, d = canvas(20, 20)
    LAV_L = (0xDC, 0xCC, 0xFC, 255)
    LAV_D = (0x7A, 0x58, 0xC0, 255)
    circle(d, 6.8, 11.2, 6.0, PINK_L, PINK_D, 0.8)                                             # left friend
    d.ellipse(box(16.0, 11.6, 19.2, 14.2), fill=PINK_L, outline=PINK_D, width=int(0.6 * K))  # its hand behind the right one
    circle(d, 13.2, 11.2, 6.0, LAV_L, LAV_D, 0.8)                                              # right friend
    d.ellipse(box(16.6, 11.8, 19.2, 14.0), fill=PINK_L, outline=PINK_D, width=int(0.6 * K))  # the hand again, in front
    arm = Image.new("RGBA", im.size, (0, 0, 0, 0))                                             # right friend's arm over the left
    ad = ImageDraw.Draw(arm)
    ad.rounded_rectangle(box(2.2, 13.8, 10.8, 16.4), radius=1.3 * K, fill=LAV_L, outline=LAV_D, width=int(0.6 * K))
    im.alpha_composite(arm.rotate(-6, resample=Image.BICUBIC, center=(8 * K, 15.0 * K)))
    for cx, cy in ((4.6, 9.6), (8.0, 9.2), (12.0, 9.2), (15.4, 9.6)):                          # closed happy eyes
        d.arc(box(cx - 1.0, cy - 0.9, cx + 1.0, cy + 0.9), 200, 340, fill=INK, width=int(0.55 * K))
    for cx, cy in ((3.4, 11.2), (16.6, 11.2)):                                                  # blush
        d.ellipse(box(cx - 1.0, cy - 0.5, cx + 1.0, cy + 0.5), fill=(0xFF, 0x7A, 0xAE, 200))
    d.arc(box(5.4, 10.2, 7.4, 11.8), 20, 160, fill=INK, width=int(0.5 * K))                   # smiles
    d.arc(box(12.6, 10.2, 14.6, 11.8), 20, 160, fill=INK, width=int(0.5 * K))
    save(im, "idea_hug")


def idea_mark():
    """The idea mark (16 px): a gold four-point sparkle with a small one, in the thought cloud's corner.
    Dark gold edge so it reads on the white cloud (the pale p_spark would vanish there)."""
    im, d = canvas(16, 16)

    def star4(cx, cy, r, ri):
        pts = []
        for i in range(8):
            a = -math.pi / 2 + i * math.pi / 4
            rr = r if i % 2 == 0 else ri
            pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
        return pts

    poly(d, star4(9.4, 9.2, 6.4, 2.1), SUN, SUN_D, 0.9)
    poly(d, star4(3.2, 3.4, 2.8, 1.0), SUN, SUN_D, 0.6)
    d.ellipse(box(7.6, 7.0, 9.0, 8.4), fill=(255, 255, 255, 220))
    save(im, "idea_mark")


def snow_cloud():
    """Snow tomorrow (real-weather D11): a grey-blue cloud with three snowflakes under it. Never a wish's picture."""
    im, d = canvas(40, 40)
    edge, body, low = (0x5E, 0x78, 0x9C, 255), (0xD4, 0xE2, 0xF2, 255), (0xB4, 0xC8, 0xE0, 255)
    puffs = ((12, 16.5, 7.2), (20.5, 11.5, 9.0), (29, 16.5, 6.8))
    for grow, col in ((1.3, edge), (0, body)):
        for x, y, r in puffs:
            circle(d, x, y, r + grow, col)
        d.rounded_rectangle(box(5.4 - grow, 15 - grow, 35.2 + grow, 23.4 + grow), radius=4.2 * K, fill=col)
    d.rounded_rectangle(box(7.4, 19.8, 33.2, 22.4), radius=1.3 * K, fill=low)
    for x, y in ((10.5, 30.5), (20.2, 34.0), (30, 30.5)):
        for w, c in ((2.6, edge), (1.2, WHITE)):
            for a in (0, 60, 120):
                dx, dy = 3.7 * math.cos(math.radians(a + 30)), 3.7 * math.sin(math.radians(a + 30))
                d.line(S((x - dx, y - dy), (x + dx, y + dy)), fill=c, width=int(w * K))
    save(im, "snow_cloud")


def dream_mark():
    """The dream mark (16 px, fresh-days-and-wardrobe D6): a lavender "z" with a small one, in the thought cloud's
    corner where the idea mark sits, so the morning dream reads as a dream. Dark lavender edge so it reads on the
    white cloud."""
    im, d = canvas(16, 16)
    lav_d = (0x6E, 0x4A, 0xB8, 255)

    def zed(x0, y0, x1, y1, t):
        return [(x0, y0), (x1, y0), (x1, y0 + t), (x0 + t * 1.5, y1 - t), (x1, y1 - t), (x1, y1),
                (x0, y1), (x0, y1 - t), (x1 - t * 1.5, y0 + t), (x0, y0 + t)]

    poly(d, zed(5.6, 5.4, 14.6, 14.4, 2.5), LAV, lav_d, 0.9)
    poly(d, zed(1.0, 1.0, 5.6, 5.4, 1.5), LAV, lav_d, 0.6)
    save(im, "dream_mark")


# ----------------------------------------------------------------- the visitors (fresh-days-and-wardrobe D7)
# The day's critter in the Grove, about 32 px on screen, drawn at its own size (4x here). A dark ink edge so it
# reads on grass and sky alike. The side-view ones face left; ui_icons.py adds their mirror (facing right) as a
# second frame, so a crawler turns round without a transform. The butterfly's second frame is its wings up.
INK_E = 0.9            # the visitors' edge width (px at the target size)


def ell_pts(cx, cy, rx, ry, ang=0.0, n=36):
    """An ellipse as a polygon, rotated by ang degrees (for tilted wings)."""
    a = math.radians(ang)
    ca, sa = math.cos(a), math.sin(a)
    pts = []
    for i in range(n):
        t = 2 * math.pi * i / n
        x, y = rx * math.cos(t), ry * math.sin(t)
        pts.append((cx + x * ca - y * sa, cy + x * sa + y * ca))
    return pts


def ell(d, cx, cy, rx, ry, fill, outline=INK, w=INK_E, ang=0.0):
    poly(d, ell_pts(cx, cy, rx, ry, ang), fill, outline, w)


def eye(d, cx, cy, r=1.3):
    """A shiny black eye with a white glint."""
    circle(d, cx, cy, r, INK)
    circle(d, cx - r * 0.35, cy - r * 0.35, r * 0.4, WHITE)


def visitor_butterfly():
    """A butterfly seen from the front: pink upper wings with white dots, gold lower wings, a dark body with
    curly antennae. Frame 2 (visitor_butterfly_up): the wings raised and narrow, mid-flap."""
    for name, sx in (("visitor_butterfly", 1.0), ("visitor_butterfly_up", 0.5)):
        im, d = canvas(32, 26)
        cx = 16
        for side in (-1, 1):
            ell(d, cx + side * 7.4 * sx, 18.0, 5.4 * sx + 0.6, 4.6, SUN, INK, INK_E, ang=side * -25)      # lower wings
            ell(d, cx + side * 8.2 * sx, 9.6, 7.6 * sx + 0.6, 6.6, PINK, INK, INK_E, ang=side * 20)       # upper wings
            ell(d, cx + side * 8.2 * sx, 9.6, 4.4 * sx + 0.4, 3.6, PINK_L, None, 0, ang=side * 20)        # their light middle
            circle(d, cx + side * 10.0 * sx, 7.8, 1.2 if sx > 0.7 else 0.8, WHITE)                          # dots
            circle(d, cx + side * 6.6 * sx, 18.6, 0.9 if sx > 0.7 else 0.6, WHITE)
        d.rounded_rectangle(box(cx - 1.5, 6.6, cx + 1.5, 23.4), radius=1.5 * K, fill=(0x5A, 0x3A, 0x58, 255),
                            outline=INK, width=int(0.6 * K))                                             # body
        circle(d, cx, 5.4, 2.4, (0x5A, 0x3A, 0x58, 255), INK, 0.6)                                         # head
        for side in (-1, 1):                                                                             # antennae
            d.line(S((cx + side * 0.8, 3.6), (cx + side * 3.4, 0.9)), fill=INK, width=int(0.6 * K))
            circle(d, cx + side * 3.6, 1.0, 0.9, INK)
        circle(d, cx - 0.9, 5.0, 0.45, WHITE)
        circle(d, cx + 0.9, 5.0, 0.45, WHITE)
        save(im, name)


def visitor_ladybug():
    """A ladybug from the side, facing left: a round red shell with black dots and a shine, a black head
    with white eyes and two antennae, six little legs."""
    im, d = canvas(28, 20)
    for x in (10.5, 15.5, 20.5):                                                   # legs, from the rim to the ground
        d.line(S((x, 13.0), (x - 1.8, 18.8)), fill=INK, width=int(0.9 * K))
    d.line(S((4.2, 10.4), (1.4, 5.6)), fill=INK, width=int(0.6 * K))               # antennae
    d.line(S((6.0, 9.8), (5.0, 4.6)), fill=INK, width=int(0.6 * K))
    circle(d, 1.4, 5.6, 0.9, INK)
    circle(d, 5.0, 4.6, 0.9, INK)
    circle(d, 5.8, 13.4, 4.4, INK)                                                 # head, out in front of the shell
    circle(d, 3.6, 12.6, 1.2, WHITE)                                               # eye
    circle(d, 3.3, 12.7, 0.55, INK)
    d.chord(box(7.4, 2.0, 27.4, 24.6), 180, 360, fill=RED, outline=INK, width=int(INK_E * K))   # the shell dome
    d.line(S((8.0, 13.3), (26.8, 13.3)), fill=INK, width=int(INK_E * K))          # its rim
    for cx, cy, r in ((12.0, 8.0, 1.7), (18.0, 5.6, 1.9), (23.4, 9.4, 1.6), (16.8, 10.8, 1.3)):   # dots
        circle(d, cx, cy, r, INK)
    d.arc(box(9.8, 4.6, 17.0, 11.2), 200, 260, fill=(255, 255, 255, 200), width=int(1.0 * K))   # shine
    save(im, "visitor_ladybug")


def visitor_snail():
    """A snail facing left: a soft cream body with eye stalks and a smile, a gold shell with an orange
    spiral on its back."""
    im, d = canvas(32, 24)
    BODY = (0xFF, 0xE2, 0xB8, 255)
    BODY_D = (0xC8, 0x8A, 0x5A, 255)
    d.rounded_rectangle(box(1.2, 16.6, 29.0, 22.6), radius=3.0 * K, fill=BODY, outline=INK, width=int(INK_E * K))   # foot
    d.rounded_rectangle(box(2.0, 9.0, 9.6, 21.0), radius=3.6 * K, fill=BODY, outline=INK, width=int(INK_E * K))     # neck + head
    d.rectangle(box(2.9, 16.8, 9.0, 21.6), fill=BODY)                              # (the seam between head and foot)
    for x0, x1 in ((4.2, 2.4), (7.2, 7.6)):                                       # eye stalks
        d.line(S((x0, 10.4), (x1, 3.4)), fill=INK, width=int(1.5 * K))
        d.line(S((x0, 10.4), (x1, 3.4)), fill=BODY, width=int(0.7 * K))
        eye(d, x1, 3.2, 1.3)
    d.arc(box(2.6, 12.6, 6.6, 15.6), 20, 150, fill=INK, width=int(0.6 * K))     # smile
    d.ellipse(box(6.6, 13.4, 8.6, 14.6), fill=(0xFF, 0x7A, 0xAE, 200))            # blush
    circle(d, 19.6, 11.6, 8.8, SUN, INK, INK_E)                                    # shell
    pts = []                                                                     # the spiral, out to in
    for i in range(60):
        t = i / 59.0
        a = math.radians(-90 + t * 600)
        r = 6.6 * (1 - t) + 0.8
        pts.append((19.6 + r * math.cos(a), 11.8 + r * math.sin(a)))
    d.line(S(*pts), fill=ORANGE_D, width=int(1.1 * K), joint="curve")
    d.arc(box(12.6, 4.4, 20.0, 11.0), 190, 250, fill=(255, 255, 255, 210), width=int(0.9 * K))   # shine
    save(im, "visitor_snail")


def visitor_bird():
    """A round little bird facing left: blue with a pale belly, an orange beak and legs, a wing and a
    tail flick."""
    im, d = canvas(26, 26)
    BELLY = (0xE4, 0xF4, 0xFF, 255)
    for x in (10.6, 14.4):                                                         # legs
        d.line(S((x, 19.6), (x - 0.6, 24.2)), fill=ORANGE_D, width=int(0.9 * K))
        d.line(S((x - 2.2, 24.4), (x + 1.0, 24.4)), fill=ORANGE_D, width=int(0.8 * K))
    poly(d, [(19.6, 13.0), (25.4, 7.4), (24.8, 12.0), (25.6, 15.2)], BLUE_D, INK, 0.7)   # tail
    ell(d, 12.6, 13.4, 8.6, 7.6, BLUE)                                             # body
    ell(d, 11.0, 15.8, 5.6, 4.2, BELLY, None, 0)                                   # belly
    circle(d, 8.4, 8.6, 5.4, BLUE, INK, INK_E)                                     # head
    d.chord(box(3.0, 8.6, 13.8, 14.6), 0, 180, fill=BLUE)                          # (head into body)
    poly(d, [(3.4, 8.0), (0.4, 9.6), (3.6, 10.8)], SUN, ORANGE_D, 0.6)             # beak
    eye(d, 6.4, 7.6, 1.3)
    d.ellipse(box(7.6, 10.0, 9.8, 11.2), fill=(0xFF, 0x7A, 0xAE, 200))             # blush
    ell(d, 15.0, 12.6, 4.8, 3.2, BLUE_D, INK, 0.7, ang=-18)                         # wing
    d.arc(box(8.4, 4.0, 12.4, 7.6), 200, 270, fill=(255, 255, 255, 200), width=int(0.8 * K))   # shine
    save(im, "visitor_bird")


def visitor_hedgehog():
    """A hedgehog facing left: a brown spiky back, a cream pointed face with a black nose, little feet."""
    im, d = canvas(32, 24)
    FACE = (0xFF, 0xE6, 0xC4, 255)
    SPIKE = (0x8A, 0x5A, 0x3A, 255)
    for x in (9.6, 22.4):                                                          # feet
        d.ellipse(box(x - 2.0, 19.6, x + 2.0, 22.8), fill=BROWN_D, outline=INK, width=int(0.6 * K))
    pts = []                                                                       # the spiky back: a zigzag dome
    n = 15
    for i in range(n + 1):
        t = i / n
        a = math.radians(180 + 180 * t)
        r = 12.8 if i % 2 == 0 else 10.2
        pts.append((18.2 + r * 1.06 * math.cos(a), 19.4 + r * 0.98 * math.sin(a)))
    pts = [(6.4, 20.4)] + pts + [(31.4, 20.4)]
    poly(d, pts, SPIKE, INK, INK_E)
    ell(d, 18.6, 15.2, 9.0, 4.4, (0xB0, 0x7A, 0x52, 255), None, 0)                 # lighter middle of the back
    face = ell_pts(10.2, 15.6, 6.6, 5.4)                                           # round face with a snout
    snout = [(4.2, 12.6), (1.2, 16.0), (4.6, 19.4)]
    poly(d, snout, FACE, INK, INK_E)
    poly(d, face, FACE, INK, INK_E)
    poly(d, [(5.2, 13.0), (2.2, 16.0), (5.6, 19.0)], FACE)                         # (snout into the face)
    circle(d, 1.8, 16.0, 1.5, INK)                                                 # nose
    eye(d, 7.6, 14.0, 1.5)
    d.ellipse(box(9.2, 16.4, 12.0, 18.0), fill=(0xFF, 0x7A, 0xAE, 200))            # blush
    d.arc(box(3.4, 16.2, 7.6, 19.6), 30, 140, fill=INK, width=int(0.6 * K))      # smile
    save(im, "visitor_hedgehog")


def visitor_frog():
    """A frog sitting, seen from the front: green with a pale tummy, big round eyes on top, a wide smile and
    pink cheeks, its feet tucked in front."""
    im, d = canvas(30, 26)
    FROG = (0x6C, 0xD0, 0x5C, 255)
    FROG_L = (0xD6, 0xF5, 0xB8, 255)
    for x in (6.0, 24.0):                                                          # back legs
        ell(d, x, 20.8, 5.0, 3.6, FROG)
    ell(d, 15.0, 16.6, 11.0, 8.4, FROG)                                            # body
    ell(d, 15.0, 19.6, 6.4, 4.6, FROG_L, None, 0)                                  # tummy
    for x in (8.6, 21.4):                                                          # eyes
        circle(d, x, 6.8, 4.6, FROG, INK, INK_E)
        circle(d, x, 6.6, 3.0, WHITE)
        eye(d, x + (0.6 if x < 15 else -0.6), 7.0, 1.6)
    d.chord(box(5.0, 7.4, 25.0, 14.0), 0, 180, fill=FROG)                          # (eyes into the head)
    d.arc(box(9.4, 8.4, 20.6, 14.4), 20, 160, fill=INK, width=int(0.8 * K))       # smile
    for x in (6.4, 23.6):                                                          # cheeks
        d.ellipse(box(x - 1.8, 11.6, x + 1.8, 13.4), fill=(0xFF, 0x7A, 0xAE, 210))
    for x in (11.0, 19.0):                                                         # front feet
        ell(d, x, 23.8, 2.6, 1.6, FROG)
    save(im, "visitor_frog")


def main():
    for f in (bowl, drop, ball, soap, glass, book, house, medicine, moon, gear, treat, catch, memory, sun, hanger, particles, cake, pumpkin,
              idea_pond, idea_swing, idea_treehouse, idea_bathtub, idea_hug, idea_mark, dream_mark, snow_cloud,
              visitor_butterfly, visitor_ladybug, visitor_snail, visitor_bird, visitor_hedgehog, visitor_frog):
        f()
    plug(40, "wish_plug")      # drawn at its own size (wish_* are 40 px; the others are the 20 px sources shown at 40)
    plug(64, "plug_big")
    print("wrote img/ui/*.png (4x sources)")


if __name__ == "__main__":
    sys.exit(main())
