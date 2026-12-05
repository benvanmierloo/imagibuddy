#!/usr/bin/env python3
"""The dragon ("draco"): every pose and prop, drawn in code (pixel_props.py style).

    .venv/bin/python tools/draw_dragon.py            # writes img/dragon/*.png + objects/
    .venv/bin/python tools/draw_dragon.py OUTDIR     # somewhere else (to look first)

Poses are drawn on a 72x76 art grid, padded to 80x84 and saved x14 nearest
(1120x1176), one canvas for every pose. Props are drawn at device size and saved
x16 like pixel_props. Then `bun run cutparts dragon` (no cleanart: the art is
already transparent and registered). The beach ball is copied from the panda.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from pixel_props import Sprite, INK  # noqa: E402

W, H = 72, 76
PAD_X, PAD_Y, CW, CH = 4, 4, 80, 84
SCALE = 14

RED = (220, 72, 52)
RED_SH = (176, 44, 42)
CRIMSON = (136, 22, 48)
CREAM = (250, 226, 170)
CREAM_SH = (222, 184, 122)
MEMB = (246, 156, 80)
MEMB_SH = (232, 126, 60)
WHITE = (255, 255, 255)
CHEEK = (244, 130, 120)
MOUTH = CRIMSON
TONGUE = CHEEK
# extras (pose-only colours)
SWEAT = (120, 196, 240)
SICK = (200, 150, 80)
SICK_SH = (160, 110, 56)
DIRT = (124, 84, 52)
BOOK = (70, 150, 90)
BOOK_SH = (44, 108, 66)
MASK = (112, 92, 184)
STAR = CREAM
CAP = MASK

EYES = [(29, 25), (43, 25)]
ERX, ERY = 4.6, 5.2


def mirror(pts):
    return [(W - x, y) for x, y in pts]


def blob(s, m, colour):
    s.rgb[m] = colour
    s.a |= m


def tri(s, a, b, c):
    return s.poly([a, b, c])


# ---------------------------------------------------------------------------
def draco(pose="happy"):
    s = Sprite(W, H)
    ears_up = pose == "ears_up"
    tail_left = pose == "tail_left"
    kick = pose if pose in ("kick1", "kick2") else None

    # --- wings (behind everything) ----------------------------------------
    for side in (0, 1):
        f = (lambda p: p) if side == 0 else mirror
        memb = s.poly(f([(25, 44), (14, 33), (7, 31), (5, 37), (6, 47), (10, 45),
                         (13, 50), (17, 47), (22, 52)]))
        s.part(memb, MEMB, shade=MEMB_SH, depth=1)
        for a, b in [((14, 33), (6, 46)), ((14, 33), (13, 49)), ((14, 34), (18, 47))]:
            (x0, y0), (x1, y1) = f([a, b])
            s.line(x0, y0, x1, y1, RED_SH)
        (x0, y0), (x1, y1), (x2, y2) = f([(25, 44), (14, 33), (7, 31)])
        bone = s.capsule(x0, y0, x1, y1, 1.3) | s.capsule(x1, y1, x2, y2, 1.1)
        s.part(bone, RED)

    # --- tail ---------------------------------------------------------------
    pts = [(44, 63), (54, 66), (61, 63), (63, 58)]
    tip = [(60, 59.5), (65.5, 52), (66.5, 60.5)]
    if tail_left:
        pts = [(28, 63), (18, 66), (11, 63), (9, 58)]
        tip = [(12, 59.5), (6.5, 52), (5.5, 60.5)]
    radii = [3.4, 3.0, 2.5]
    tail = np.zeros((H, W), bool)
    for (a, b), r in zip(zip(pts, pts[1:]), radii):
        tail |= s.capsule(a[0], a[1], b[0], b[1], r)
    s.part(tri(s, *tip), CRIMSON)
    s.part(tail, RED, shade=RED_SH, depth=1)

    # --- body ---------------------------------------------------------------
    body = s.ellipse(36, 53, 13.5, 14)
    s.part(body, RED, shade=RED_SH, depth=2)

    # --- legs -----------------------------------------------------------------
    legs = []
    legs.append(s.ellipse(28, 67, 5.5, 5))
    if kick == "kick1":
        legs.append(s.ellipse(46, 61, 5.5, 4.6))
    elif kick == "kick2":
        legs.append(s.ellipse(46, 60, 6.2, 6.0))
    else:
        legs.append(s.ellipse(44, 67, 5.5, 5))
    leg_any = np.zeros((H, W), bool)
    for m in legs:
        s.part(m, RED, shade=RED_SH, depth=1)
        leg_any |= m
    # toe claws
    if kick == "kick2":
        claws = []
        sole = s.ellipse(46, 61.5, 3.0, 2.4)
        blob(s, sole, CREAM_SH)
        for x, y in [(42, 57), (46, 56), (50, 57)]:
            blob(s, s.ellipse(x + 0.5, y + 0.5, 1.2, 1.2), CREAM_SH)
    elif kick == "kick1":
        claws = [(43, 65), (46, 65), (49, 65)]
    else:
        claws = [(40, 71), (43, 71)]
        claws += [(46, 71)]
    claws += [(25, 71), (28, 71), (31, 71)]
    for x, y in claws:
        s.px([(x, y)], CREAM)

    # --- belly plates -------------------------------------------------------
    belly = s.ellipse(36, 55, 8.5, 10) & body & ~Sprite._grow(leg_any)
    blob(s, belly, CREAM)
    for y in range(48, 66, 3):
        row = belly & (s.y > y) & (s.y < y + 1)
        s.rgb[row] = CREAM_SH
    edge = belly & ~(Sprite._shift(belly, -1, 0) & Sprite._shift(belly, 1, 0))
    s.rgb[edge] = CREAM_SH

    # --- arms -----------------------------------------------------------------
    if pose == "reading":
        book = s.poly([(25, 47), (36, 49), (47, 47), (47, 58), (36, 60), (25, 58)])
        s.part(book, BOOK, shade=BOOK_SH, depth=1)
        pages = s.poly([(27, 48.5), (35.5, 50), (35.5, 58), (27, 56.5)]) | \
            s.poly([(36.5, 50), (45, 48.5), (45, 56.5), (36.5, 58)])
        blob(s, pages, CREAM)
        for y in (51, 53, 55):
            s.line(28, y, 34, y + 1, CREAM_SH)
            s.line(38, y + 1, 44, y, CREAM_SH)
        s.line(36, 50, 36, 59, BOOK_SH)
        arms = [(23, 46, 25, 53), (49, 46, 47, 53)]
    else:
        arms = [(24, 46, 23, 54), (48, 46, 49, 54)]
    for x0, y0, x1, y1 in arms:
        s.part(s.capsule(x0, y0, x1, y1, 2.6), RED, shade=RED_SH, depth=1)
        s.px([(x1 - 1, y1 + 2), (x1 + 1, y1 + 2)], CREAM)

    # --- frills (the "ears") ----------------------------------------------------
    frill = [(21, 20), (12, 13), (13, 19), (9, 21), (13, 24), (11, 28), (20, 28)]
    if ears_up:
        frill = [(21, 19), (13, 7), (13, 14), (8, 15), (12, 20), (9, 24), (20, 27)]
    for f in (lambda p: p, mirror):
        p = f(frill)
        s.part(s.poly(p), RED, shade=RED_SH, depth=1)
        root = f([(20, 23)])[0]
        for i in (1, 3, 5):
            s.line(round(root[0]), round(root[1]), round(p[i][0]), round(p[i][1]), CRIMSON)

    # --- horns + crest ------------------------------------------------------------
    horn = [(26, 13), (31, 11), (28, 5), (24, 1), (23, 6)]
    for f in (lambda p: p, mirror):
        s.part(s.poly(f(horn)), CREAM, shade=CREAM_SH, depth=1)
        for a, b in [((23, 7), (28, 6)), ((24, 10), (29, 9))]:
            (x0, y0), (x1, y1) = f([a, b])
            s.line(x0, y0, x1, y1, CREAM_SH)
    for cx, top in [(32.5, 5), (39.5, 5), (36, 2.5)]:
        s.part(tri(s, (cx - 2.5, 12), (cx, top), (cx + 2.5, 12)), CRIMSON)

    # --- head -------------------------------------------------------------------
    head = s.ellipse(36, 24, 17, 14) | s.ellipse(36, 29, 14.5, 10)
    s.part(head, RED, shade=RED_SH, depth=2)
    for x, y in [(40, 14), (42, 15), (41, 16), (44, 14), (27, 15), (29, 14), (28, 16)]:
        s.px([(x, y)], RED_SH)                                     # freckle spots
    s.px([(34, 31), (38, 31)], INK)                                # nostrils
    for cx in (25, 47):                                            # cheeks
        s.px([(cx - 1, 31), (cx, 31), (cx + 1, 31), (cx, 32)], CHEEK)

    face(s, pose)
    extras(s, pose)
    return s


def eye_mask(s, i):
    ex, ey = EYES[i]
    return s.ellipse(ex, ey, ERX, ERY)


def open_eyes(s, dx=0, dy=0, big=False):
    for i, (ex, ey) in enumerate(EYES):
        s.part(eye_mask(s, i), WHITE)
        rx, ry = (2.4, 3.0) if big else (1.9, 2.6)
        blob(s, s.ellipse(ex + dx, ey + dy, rx, ry), INK)
        s.px([(ex + dx - 1, ey + dy - 2)], WHITE)
        if big:
            s.px([(ex + dx - 1, ey + dy - 1), (ex + dx - 2, ey + dy - 2), (ex + dx + 1, ey + dy + 1)], WHITE)


def lids(s, frac):
    """Half-close the open eyes: head-coloured lid down to frac of the eye."""
    for i, (ex, ey) in enumerate(EYES):
        m = eye_mask(s, i)
        cut = ey - ERY + 2 * ERY * frac
        lid = m & (s.y < cut)
        blob(s, lid, RED)
        line = m & (s.y >= cut) & (s.y < cut + 1)
        blob(s, line, INK)


def closed_eyes(s):
    for ex, ey in EYES:
        s.px([(ex - 3, ey), (ex - 2, ey + 1), (ex - 1, ey + 1), (ex, ey + 1),
              (ex + 1, ey + 1), (ex + 2, ey + 1), (ex + 3, ey)], INK)
        s.px([(ex - 4, ey - 1)] if ex < 36 else [(ex + 4, ey - 1)], INK)   # lash


def mouth_px(s, pts):
    s.px(pts, INK)


SMILE = [(31, 33), (32, 34), (33, 34), (34, 34), (35, 34), (36, 33),
         (37, 34), (38, 34), (39, 34), (40, 34), (41, 33)]


def open_mouth(s, rx, ry, teeth=False):
    m = s.ellipse(36, 32.5, rx, ry) & (s.y > 32.5)
    s.part(m, MOUTH)
    t = s.ellipse(36, 32.5 + ry, rx * 0.6, ry * 0.55) & m
    blob(s, t, TONGUE)
    if teeth:
        s.px([(33, 33), (39, 33)], WHITE)


def face(s, pose):
    if pose in ("happy", "ears_up", "tail_left", "kick1", "kick2", "dirty"):
        open_eyes(s)
        mouth_px(s, SMILE)
    elif pose == "blink":
        closed_eyes(s)
        mouth_px(s, SMILE)
    elif pose == "excited":
        open_eyes(s, big=True)
        open_mouth(s, 5.5, 4.0)
    elif pose == "happy3":
        open_eyes(s)
        open_mouth(s, 6.0, 3.2, teeth=True)
    elif pose == "hungry":
        open_eyes(s, dy=2)
        s.part(s.ellipse(36, 34, 1.6, 1.8), MOUTH)
    elif pose == "sad":
        open_eyes(s, dy=1)
        s.line(25, 18, 31, 16, INK)
        s.line(41, 16, 47, 18, INK)
        mouth_px(s, [(32, 35), (33, 34), (34, 33), (35, 33), (36, 33), (37, 33),
                     (38, 33), (39, 34), (40, 35)])
        blob(s, s.ellipse(25.5, 33, 1.0, 1.6), SWEAT)               # a tear
    elif pose == "bored":
        open_eyes(s, dx=2, dy=1)
        lids(s, 0.45)
        mouth_px(s, [(x, 33) for x in range(33, 40)])
    elif pose == "thirsty":
        open_eyes(s, dy=1)
        lids(s, 0.45)
        mouth_px(s, SMILE)
        t = s.ellipse(37.5, 35, 1.8, 2.2) & (s.y > 34)
        s.part(t, TONGUE)
    elif pose in ("sick", "sick_skin"):
        if pose == "sick":        # sick_skin: no eyes, so the cut's tint covers
            open_eyes(s)          # the skin under them (the rig keeps the live eyes)
        mouth_px(s, [(31, 34), (32, 33), (33, 33), (34, 34), (35, 34), (36, 33),
                     (37, 33), (38, 34), (39, 34), (40, 33), (41, 33)])
    elif pose == "sleepy":
        closed_eyes(s)
        s.part(s.ellipse(36, 34, 1.5, 1.6), MOUTH)
    elif pose == "reading":
        open_eyes(s, dy=2)
        lids(s, 0.4)
        mouth_px(s, SMILE)


def drop(s, x, y):
    m = s.ellipse(x, y + 1, 1.6, 1.8) | tri(s, (x - 1.2, y + 0.6), (x, y - 2.2), (x + 1.2, y + 0.6))
    s.part(m, SWEAT)
    s.px([(round(x) - 1, round(y) + 1)], WHITE)


def star(s, cx, cy, colour, r=1):
    pts = [(cx, cy), (cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)]
    if r > 1:
        pts += [(cx - 2, cy), (cx + 2, cy), (cx, cy - 2), (cx, cy + 2)]
    s.px(pts, colour)


def extras(s, pose):
    if pose in ("thirsty", "sick", "sick_skin"):
        drop(s, 53, 9)
    if pose in ("sick", "sick_skin"):
        # the whole head (and its fins) tinted a queasy green
        head = s.ellipse(36, 24, 17, 14) | s.ellipse(36, 29, 14.5, 10)
        fins = s.poly([(21, 20), (12, 13), (13, 19), (9, 21), (13, 24), (11, 28), (20, 28)]) | \
            s.poly(mirror([(21, 20), (12, 13), (13, 19), (9, 21), (13, 24), (11, 28), (20, 28)]))
        zone = Sprite._grow(head | fins)
        s.rgb[zone & np.all(s.rgb == RED, axis=-1)] = SICK
        s.rgb[zone & np.all(s.rgb == RED_SH, axis=-1)] = SICK_SH
    if pose == "dirty":
        for cx, cy in [(31, 52), (40, 58), (22, 50), (46, 44), (42, 18)]:
            m = s.ellipse(cx, cy, 1.8, 1.2)
            blob(s, m & s.a & ~np.all(s.rgb == INK, axis=-1), DIRT)
        # the fly + its dotted path
        s.part(s.ellipse(5, 7, 1.6, 2.4) | s.ellipse(9, 7, 1.6, 2.4), SWEAT)       # wings
        s.part(s.ellipse(7, 9, 1.6, 1.6), INK, outline=False)                   # body
        s.px([(9, 13), (10, 15), (12, 16), (14, 15)], INK)                        # its path
    if pose == "sleepy":
        # sleep mask across the eyes
        head = s.ellipse(36, 24, 17, 14) | s.ellipse(36, 29, 14.5, 10)
        band = head & (s.y > 20) & (s.y < 30)
        s.part(band | s.ellipse(29, 25, 5.8, 5.6) | s.ellipse(43, 25, 5.8, 5.6), MASK)
        star(s, 29, 25, STAR, r=2)
        star(s, 43, 25, STAR, r=2)
        # nightcap
        cap = s.poly([(27, 13), (45, 13), (53, 3), (44, 5), (34, 7)])
        s.part(cap, CAP)
        s.part(s.capsule(27, 13, 45, 13, 1.6), WHITE)
        s.part(s.ellipse(54, 3, 2.2, 2.2), WHITE)
        star(s, 40, 9, STAR)


POSES = ["happy", "blink", "excited", "happy3", "hungry", "thirsty", "bored", "sad",
         "sick", "dirty", "sleepy", "reading", "ears_up", "tail_left", "kick1", "kick2",
         "sick_skin"]     # the cut source of the Sick tint (sick without its eyes)


def pose_image(name):
    s = draco(name)
    out = Image.new("RGBA", (CW, CH), (0, 0, 0, 0))
    out.alpha_composite(s.image(), (PAD_X, PAD_Y))
    return out.resize((CW * SCALE, CH * SCALE), Image.NEAREST)


# ---------------------------------------------------------------------------
# Props (device size, saved x16)

def chili():                       # food (40 box -> 36 art)
    s = Sprite(36, 36)
    pts = [(9, 9), (16, 13), (23, 20), (27, 28), (30, 34)]
    body = np.zeros((36, 36), bool)
    for (a, b), r in zip(zip(pts, pts[1:]), [5.6, 5.0, 3.8, 2.0]):
        body |= s.capsule(a[0], a[1], b[0], b[1], r)
    s.part(body, (226, 40, 40), shade=(170, 24, 36), depth=2)
    s.px([(8, 8), (9, 7), (10, 7), (12, 9), (14, 11), (16, 12), (18, 14)], (255, 150, 140))
    s.part(s.ellipse(8, 7, 5, 3.4) & (s.y < 9), (92, 176, 64), shade=(52, 124, 48), depth=1)
    s.part(s.capsule(7, 5, 3, 1.4, 1.2), (92, 176, 64))
    return s


def marshmallow():                 # snack (32 box -> 28 art)
    s = Sprite(28, 28)
    s.part(s.capsule(16, 16, 26, 27, 1.1), (150, 104, 60))                     # stick
    m = s.poly([(4, 8), (12, 2.5), (21, 9), (13, 15)]) | \
        s.poly([(4, 8), (13, 15), (13, 22), (4, 15.5)]) | \
        s.poly([(13, 15), (21, 9), (21, 16), (13, 22)])
    s.part(m, (252, 242, 226), shade=(224, 196, 160), depth=1)
    top = s.poly([(5.5, 8), (12, 3.8), (19.5, 9), (13, 13.8)])
    blob(s, top, (236, 168, 84))                                                # toasted top
    s.px([(9, 6), (10, 6), (11, 5)], (255, 214, 150))
    s.line(13, 15, 13, 21, (224, 196, 160))
    return s


def dream_star():                  # 64 box -> 60 art
    s = Sprite(60, 60)
    c = np.array([30, 31.5])
    pts = []
    for k in range(10):
        r = 27 if k % 2 == 0 else 11.5
        a = np.radians(-90 + 36 * k)
        pts.append((c[0] + r * np.cos(a), c[1] + r * np.sin(a)))
    s.part(s.poly(pts), (255, 214, 72), shade=(236, 160, 40), depth=2)
    s.px([(22, 25), (23, 25), (22, 26), (28, 17), (29, 15)], (255, 248, 200))
    for x, y in [(24, 30), (36, 30)]:
        s.px([(x, y), (x, y + 1), (x, y + 2)], INK)                              # eyes
    s.px([(28, 35), (29, 36), (30, 36), (31, 36), (32, 35)], INK)              # smile
    s.px([(21, 34), (22, 34), (38, 34), (39, 34)], (250, 150, 120))
    return s


def dream_rainbow():
    s = Sprite(60, 60)
    cols = [(236, 64, 64), (250, 160, 56), (252, 222, 80), (96, 196, 96), (80, 150, 236), (150, 104, 210)]
    arc_c = (30, 42)
    r = 27
    for col in cols:
        m = s.ellipse(*arc_c, r, r) & ~s.ellipse(*arc_c, r - 3.2, r - 3.2) & (s.y < arc_c[1])
        blob(s, m, col)
        r -= 3.2
    outer = s.ellipse(*arc_c, 27, 27) & ~s.ellipse(*arc_c, r, r) & (s.y < arc_c[1])
    ring = Sprite._grow(outer) & ~outer & (s.y < arc_c[1] + 0.5)
    blob(s, ring, INK)
    for cx in (9, 51):
        cl = s.ellipse(cx, 44, 8, 5.5) | s.ellipse(cx - 5, 47, 5, 4) | s.ellipse(cx + 5, 47, 5, 4)
        s.part(cl, WHITE, shade=(200, 220, 236), depth=1)
    return s


def dream_crown():
    s = Sprite(60, 60)
    base = s.poly([(8, 20), (19, 32), (30, 14), (41, 32), (52, 20), (49, 46), (11, 46)])
    s.part(base, (255, 206, 64), shade=(224, 150, 36), depth=2)
    band = base & (s.y > 39) & (s.y < 46)
    blob(s, band, (236, 168, 44))
    for cx, cy in [(8, 18), (30, 12), (52, 18)]:
        s.part(s.ellipse(cx, cy, 3, 3), (255, 230, 120))
    for cx, col in [(20, (236, 64, 96)), (30, (80, 150, 236)), (40, (96, 196, 96))]:
        s.part(s.ellipse(cx, 42.5, 2.6, 2.6), col)
    s.px([(14, 30), (15, 29), (15, 28)], (255, 246, 190))
    return s


def save_prop(sp, path):
    sp.image().resize((sp.w * 16, sp.h * 16), Image.NEAREST).save(path)


def main(out):
    out = Path(out)
    import shutil
    (out / "objects").mkdir(parents=True, exist_ok=True)
    for p in POSES:
        pose_image(p).save(out / f"{p}.png")
    for name, fn in [("food", chili), ("snack", marshmallow), ("dream1", dream_star),
                     ("dream2", dream_rainbow), ("dream3", dream_crown)]:
        save_prop(fn(), out / "objects" / f"{name}.png")
    shutil.copy(ROOT / "img/panda/objects/beach_ball.png", out / "objects" / "beach_ball.png")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT / "img" / "dragon")
