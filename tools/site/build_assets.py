"""The website's pictures (site/img/, site/pets.js), all rendered by the desktop simulator: bun run site:assets [step ...]

Everything the page shows is the firmware's own drawing, so re-run this after a UI or art change and look at the
page before committing. site/ is published as it is (no build step), so only finished files go there.

Two kinds of output:
  pets/<species>.webp  a sprite sheet of the pet cut out of its scene, for the page's canvases. The simulator's plain
                       scene is drawn once by day and once by night: every pixel that is the same in both is the pet.
                       Rows: the gaze grid (eyes open, then closed), then the actions. pets.js says which frame is what.
  screens/*.webp       whole 320x240 device screens, still (NAME.webp) or moving (NAME.anim.webp plus its still).
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SIM = os.path.join(ROOT, "tools/sim/build/pet_sim")
SITE = os.path.join(ROOT, "site")
IMG = os.path.join(SITE, "img")
BOX = (55, 26, 255, 198)          # the pet's cell on the 320x240 screen: under the top bar, above the buttons
COLS = 10                         # sheet columns
STEP_MS = 66                      # two simulator frames
GAZE_X = [2, 60, 110, 155, 200, 250, 318]
GAZE_Y = [30, 95, 235]            # above, level with, below the eyes

SPECIES = {                       # the trick each one shows on the page
    "panda": ["flip", "peekaboo", "dance", "jump"],
    "giraffe": ["bow"], "groundhog": ["wiggle"], "flamingo": ["dance"],
    "cheetah": ["jump"], "duck": ["wiggle"], "dragon": ["flip"],
}
TRICK_MS = {"flip": 1100, "dance": 1600, "bow": 1400, "peekaboo": 1500, "wiggle": 1200, "jump": 1200}

tmp = None      # set in main, as are the pools: simulator runs on threads, the slow encoding in processes
pool = encoders = None
encoding = []
_n = 0


def shot(args):
    global _n
    _n += 1
    out = os.path.join(tmp, f"{_n}.png")
    return pool.submit(_run, out, [str(a) for a in args])


def _run(out, args):
    r = subprocess.run([SIM, "--scale", "1", "--shot", out, *args], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"pet_sim {' '.join(args)}\n{r.stderr}")
    im = Image.open(out).convert("RGB")
    os.remove(out)
    return im


def cutout(args):
    """The pet alone: what day and night draw the same."""
    day, night = shot(args), shot([*args, "--night"])

    def done():
        d, n = np.array(day.result()), np.array(night.result())
        alpha = (d == n).all(axis=2)
        d[~alpha] = 0
        return Image.fromarray(np.dstack([d, (alpha * 255).astype("uint8")])).crop(BOX)
    return done


def save(im, *path):
    f = os.path.join(IMG, *path)
    os.makedirs(os.path.dirname(f), exist_ok=True)
    encoding.append(encoders.submit(_encode_still, f, im))


def _encode_still(f, im):
    im.save(f, lossless=True, quality=100, method=6)


def pets():
    meta = {"w": BOX[2] - BOX[0], "h": BOX[3] - BOX[1], "cols": COLS, "step": STEP_MS,
            "gaze": [len(GAZE_X), len(GAZE_Y)], "sheets": {}}
    for sp, tricks in SPECIES.items():
        base = ["--species", sp]
        cells, acts = [], {}
        for blink in (0, 2):
            cells += [cutout([*base, "--blink", blink, "--frames", 40, "--pointer", f"{x},{y}"])
                      for y in GAZE_Y for x in GAZE_X]
        for kind, frames in (("eat", 38), ("drink", 38)) if sp == "panda" else (("eat", 38),):
            acts[kind] = [len(cells), len(range(1, frames, 2))]
            cells += [cutout([*base, "--blink", 0, "--play", kind, "--frames", f]) for f in range(1, frames, 2)]
        for t in tricks:
            times = range(0, TRICK_MS[t], STEP_MS)
            acts[t] = [len(cells), len(times)]
            cells += [cutout([*base, "--trick", t, "--trick-t", ms]) for ms in times]
        ims = [c() for c in cells]
        w, h = ims[0].size
        sheet = Image.new("RGBA", (w * COLS, h * -(-len(ims) // COLS)))
        for i, im in enumerate(ims):
            sheet.paste(im, (i % COLS * w, i // COLS * h))
        save(sheet, "pets", f"{sp}.webp")
        # the still for a page without scripts, and the first paint
        save(ims[len(GAZE_X) + len(GAZE_X) // 2], "pets", f"{sp}.still.webp")
        meta["sheets"][sp] = acts
    with open(os.path.join(SITE, "pets.js"), "w") as f:
        f.write("// Written by tools/site/build_assets.py: where each frame sits in img/pets/*.webp.\n"
                f"window.PETS = {json.dumps(meta)};\n")


def trim(im, foot=192 - BOX[1]):
    """Side margins off, feet on the bottom edge."""
    l, t, r, _ = im.getbbox()
    return im.crop((l, t, r, foot))


def growing():
    for name, a in {"baby": ["--stage", 1], "kid": ["--stage", 2], "teen": ["--stage", 3],
                    "grown": ["--stage", 4, "--gift", 4]}.items():
        save(trim(cutout(["--blink", 0, "--frames", 40, *a])()), "grow", f"{name}.webp")
    for i, warmth in enumerate((0, 40, 70, 95)):
        a = np.array(shot(["--egg", warmth, "--frames", 40]).result())
        sky, ground = a[100, 10], a[180, 10]
        shade = a[188, 125]                                   # the shadow the egg stands on
        keep = ~((a == sky).all(2) | (a == ground).all(2) | (a == shade).all(2))
        keep &= a[..., 1].astype(int) <= a[..., 0].astype(int) + 12   # its soft edge: the egg itself has no green
        im = Image.fromarray(np.dstack([a, (keep * 255).astype("uint8")])).crop((104, 50, 216, 181))
        save(im, "grow", f"egg{i}.webp")


NAME = ["--name", "Oreo", "--needs", "90,75,60,80"]
GROVE = ["--room", 2, "--grove-days", 5, "--ball"]


def still(name, *a):
    save(shot(["--frames", 40, *NAME, *a]).result(), "screens", f"{name}.webp")


def _encode(f, ims, ms):
    ims[0].save(f, save_all=True, append_images=ims[1:], duration=ms, loop=0, lossless=True, quality=70, method=3)


def anim(name, frames, *a, by="--frames", poster=None, hold=1000):
    """hold: how long the last frame rests, so that the start reads as a replay and not as a jump."""
    ims = [f.result() for f in [shot([*NAME, *a, by, t]) for t in frames]]
    f = os.path.join(IMG, "screens", f"{name}.anim.webp")
    os.makedirs(os.path.dirname(f), exist_ok=True)
    step = frames[1] - frames[0]
    ms = step if by != "--frames" else step * 33
    encoding.append(encoders.submit(_encode, f, ims, [ms] * (len(ims) - 1) + [ms + hold]))
    save(ims[len(ims) // 2 if poster is None else poster], "screens", f"{name}.webp")


def screens():
    for d in range(9):
        still(f"grove{d}", "--room", 2, "--grove-days", d, "--stars", 6 if d else 2, *(["--ball"] if d >= 3 else []))
    # a day
    anim("wake", range(1, 91, 2), "--room", 3, "--needs", "25,30,70,80", "--play", "eat", poster=8)
    still("school", *GROVE, "--away", "--page", 5)
    still("bed", "--room", 0, "--night", "--bedtime", "lay")
    still("asleep", "--room", 0, "--night", "--sleep-blanket", "--emotion", "sleepy")
    # something new every day
    anim("butterfly", range(33, 3000, 66), *GROVE, "--stars", 3, "--meet", "butterfly", by="--meet-t", poster=22)
    anim("hedgehog", range(33, 3000, 66), *GROVE, "--stars", 3, "--meet", "hedgehog", by="--meet-t", poster=34)
    anim("rain", range(100, 292, 2), *GROVE, "--stars", 2, "--weather", "rain", poster=15, hold=0)
    anim("snow", range(150, 342, 2), *GROVE, "--stars", 4, "--weather", "snow", "--date", "12-19", poster=20, hold=0)
    anim("dream", range(10, 110, 2), *GROVE, "--stars", 1, "--dream", "visitor:hedgehog")
    anim("catch", range(60, 180, 2), "--catch")
    still("memory", "--memory", 3, "--memory-flip", 0)
    still("wardrobe", "--room", 0, "--wardrobe", "--milestones", 2, "--ideas", 9, "--piece", "partyhat")


def icons():
    for n in ("bowl", "drop", "treat", "book", "moon", "sun", "house", "gear"):
        save(Image.open(os.path.join(ROOT, "img/ui", f"{n}.png")).convert("RGBA"), "ui", f"{n}.webp")
    for sp in SPECIES:
        for what in ("food", "snack"):
            src = os.path.join(ROOT, "img", sp, "objects", f"{what}.png")
            im = Image.open(src).convert("RGBA")
            save(im.resize((40, 40), Image.NEAREST) if im.width != 40 else im, "food", f"{sp}_{what}.webp")


def grass():
    """A mask of pixel grass, 96x10, that repeats sideways along the top of the ground."""
    rnd = np.random.default_rng(7)
    im = np.zeros((10, 96, 4), "uint8")
    for x in range(0, 96, 2):
        tall = int(rnd.choice([1, 1, 2, 2, 3, 4, 6, 9]))
        im[10 - tall:, x, 3] = 255
        im[10 - max(1, tall // 2):, x + 1, 3] = 255
    save(Image.fromarray(im), "ui", "grass.webp")


def dither():
    """A mask that breaks one sky up into the next: 4x4 ordered dither, 16 px tiles, solid at the bottom."""
    bayer = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]])
    h = 16
    a = np.zeros((h, 16), bool)
    for y in range(h):
        for x in range(16):
            a[y, x] = (y + .5) / h * 16 > bayer[y % 4, x % 4]
    im = np.zeros((h, 16, 4), "uint8")
    im[..., 3] = a * 255
    save(Image.fromarray(im), "ui", "dither.webp")


def share():
    """The browser tab's icon, and the picture a link to the site shows in a chat."""
    pet = cutout(["--blink", 0, "--frames", 40])()
    l, t, r, _ = pet.getbbox()
    head = pet.crop((l, t, r, t + 90))
    icon = Image.new("RGBA", (112, 112))
    icon.paste(head, ((112 - head.width) // 2, 11))
    icon.save(os.path.join(IMG, "icon.png"), optimize=True)
    card = Image.new("RGB", (1200, 630), "#deefe7")
    d = ImageDraw.Draw(card)
    d.rectangle((0, 500, 1200, 630), fill="#528e5a")
    big = pet.resize((pet.width * 3, pet.height * 3), Image.NEAREST)
    card.paste(big, (620, 68), big)
    font = os.path.join(ROOT, "assets/fonts/Fredoka-SemiBold.ttf")
    d.text((70, 150), "ImagiBuddy", font=ImageFont.truetype(font, 96), fill="#a8205e")
    d.multiline_text((74, 280), "Je eigen virtuele\nhuisdier", font=ImageFont.truetype(font, 52), fill="#2e1729", spacing=10)
    card.save(os.path.join(IMG, "share.png"), optimize=True)


if __name__ == "__main__":
    subprocess.run(["sh", os.path.join(ROOT, "tools/sim/run.sh"), "--list-species"], check=True,
                   stdout=subprocess.DEVNULL)   # builds what changed
    steps = {f.__name__: f for f in (pets, growing, screens, icons, dither, grass, share)}
    todo = sys.argv[1:] or list(steps)
    if set(todo) - set(steps):
        raise SystemExit(f"steps: {' '.join(steps)}")
    tmp = tempfile.mkdtemp(prefix="imagibuddy-site-")
    cores = max(2, (os.cpu_count() or 4) - 2)
    pool, encoders = ThreadPoolExecutor(cores), ProcessPoolExecutor(min(cores, 6))
    for name in todo:
        steps[name]()
    for e in encoding:
        e.result()
    shutil.rmtree(tmp)
    size = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(IMG) for f in fs)
    print(f"wrote {' '.join(todo)}; site/img/ is {size / 1024:.0f} KB")
