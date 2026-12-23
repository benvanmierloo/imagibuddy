"""Vertical clips (1080x1920, 30 fps) for social media, drawn by the desktop simulator:

    .venv/bin/python tools/social/make_clips.py [clip ...]     -> tools/social/build/<clip>.<nl|en>.mp4 (+ a .png cover)

Needs ffmpeg and a built simulator (bun run sim). Everything on the little screen is the firmware's own drawing; the
text around it comes from CLIPS below. The music is our own (music.py); the device itself is silent.
Keep names out of the clips: the pet's name is the only one that shows.
"""
import math
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from PIL import Image, ImageDraw, ImageFont

import music

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SIM = os.path.join(ROOT, "tools/sim/build/pet_sim")
OUT = os.path.join(ROOT, "tools/social/build")
W, H, FPS = 1080, 1920, 30
ZOOM = 3                                  # 320x240 -> 960x720, whole pixels
SX, SY = (W - 320 * ZOOM) // 2, 640       # the screen; the apps cover the top ~200 and bottom ~380 px of a clip
LAND_Y = 1290                             # where the grass starts, behind the device
SKY, LAND, INK, CREAM, RIM = "#cdeeff", "#7ccf8a", "#2e1729", "#fff8fc", "#a8205e"

PET = ["--name", "Oreo", "--needs", "90,75,60,80"]
GROVE = [*PET, "--room", 2, "--grove-days", 5, "--ball", "--stars", 3]
ANIMALS = [("panda", "Oreo", "flip", "Panda", "Panda"), ("giraffe", "George", "bow", "Giraf", "Giraffe"),
           ("groundhog", "Hank", "wiggle", "Marmot", "Groundhog"), ("flamingo", "Frances", "dance", "Flamingo", "Flamingo"),
           ("cheetah", "Spot", "jump", "Jachtluipaard", "Cheetah"), ("duck", "Waddles", "wiggle", "Eend", "Duck"),
           ("dragon", "Draco", "flip", "Draak", "Dragon")]


def scene(secs, hook, sub, *args, start=2, by="--frames", bath=False):
    """secs of simulator time from `start` (a frame, or ms with by="--meet-t"). hook / sub: (Dutch, English), above /
    below the screen. bath: the sponge goes back and forth over the pet while it gets clean."""
    return dict(secs=secs, hook=hook, sub=sub, args=args, start=start, by=by, bath=bath)


def moment(s, i, n):
    """The simulator's arguments for picture i of n."""
    sponge = ["--bath", f"{round(20 + 75 * i / n)},{round(160 + 38 * math.sin(i / FPS * 7))},{round(95 + 60 * i / n)}"] if s["bath"] else []
    return [*s["args"], *sponge, s["by"], s["start"] + (i * 33 if s["by"] == "--meet-t" else i)]


def egg(secs, warmth, hook, sub):
    return dict(secs=secs, hook=hook, sub=sub, egg=warmth)


END = dict(secs=3.0, end=True, hook=("Maak er zelf een", "Make one yourself"),
           sub=("Gratis en open source\nBordje van ongeveer €20\nNiet solderen, niet programmeren",
                "Free and open source\nRuns on a board of about €20\nNo soldering, no coding"))

HATCH = ("Er zit iets\nin dit ei…", "Something is\nin this egg…")
GROW = ("Van ei tot groot\nin één week", "From egg to grown-up\nin one week")
CLIPS = {
    "hatch": [
        egg(1.4, 0, HATCH, ("Tik, tik…", "Tap, tap…")),
        egg(1.0, 40, HATCH, ("Tik, tik…", "Tap, tap…")),
        egg(1.0, 70, HATCH, ("Tik, tik…", "Tap, tap…")),
        egg(1.2, 95, HATCH, ("Bijna!", "Almost!")),
        scene(2.8, ("Hallo, kleintje!", "Hello, little one!"), ("Dag 0: baby", "Day 0: baby"),
              *PET, "--room", 2, "--stage", 1, "--burst", "star"),
        scene(2.0, GROW, ("Dag 3: kind", "Day 3: kid"), *PET, "--room", 2, "--grove-days", 3, "--stage", 2, "--burst", "star"),
        scene(2.0, GROW, ("Dag 5: tiener", "Day 5: teen"), *PET, "--room", 2, "--grove-days", 5, "--stage", 3, "--burst", "star"),
        scene(2.8, GROW, ("Dag 7: groot!", "Day 7: grown-up!"), *PET, "--room", 2, "--grove-days", 7, "--ball", "--stage", 4,
              "--gift", 4, "--trick", "flip"),
        END],
    "care": [
        scene(2.6, ("Een huisdier om\nvoor te zorgen", "A little pet\nto take care of"), ("Goeiemorgen! Eerst ontbijt", "Good morning! Breakfast first"),
              "--name", "Oreo", "--needs", "30,60,70,80", "--room", 3, "--play", "eat"),
        scene(3.0, ("Samen spelen", "Play together"), ("Er is een egel op bezoek!", "A hedgehog came to visit!"),
              *GROVE, "--meet", "hedgehog", start=33, by="--meet-t"),
        scene(2.4, ("Lekker in bad", "Bath time"), ("Schrobben maar!", "Scrub, scrub!"),
              "--name", "Oreo", "--needs", "90,75,80,40", "--room", 1, "--emotion", "dirty", bath=True),
        scene(2.4, ("Met goede zorg\ngroeit de tuin", "Good care makes\nthe garden grow"), ("Een schommel, een boomhut…", "A swing, a treehouse…"),
              *PET, "--room", 2, "--grove-days", 8, "--ball", "--stars", 6, "--trick", "dance"),
        scene(2.4, ("Slaapwel!", "Sleep tight!"), ("Tot morgen", "See you tomorrow"),
              *PET, "--room", 0, "--night", "--bedtime", "lay", start=20),
        END],
    "seven-animals": [
        *[scene(1.7, ("Welk dier zou\njouw kind kiezen?", "Which one would\nyour kid pick?"), (f"{i}. {nl}", f"{i}. {en}"),
                "--species", sp, "--name", name, "--needs", "90,75,60,80", "--room", 2, "--grove-days", 5, "--ball",
                "--stars", 3, "--trick", trick)
          for i, (sp, name, trick, nl, en) in enumerate(ANIMALS, 1)],
        END],
}


def font(size, weight=700):
    f = ImageFont.truetype(os.path.join(ROOT, "site/fonts/fredoka.woff2"), size)
    f.set_variation_by_axes([weight])
    return f


def text(d, y, s, size, fill, anchor="ma"):
    f = font(size)
    while max(d.textlength(line, font=f) for line in s.split("\n")) > 920:
        size -= 4
        f = font(size)
    d.multiline_text((W // 2, y), s, font=f, fill=fill, anchor=anchor, align="center", spacing=size * 0.14)


def backdrop():
    im = Image.new("RGB", (W, H), SKY)
    d = ImageDraw.Draw(im)
    d.rectangle((0, LAND_Y, W, H), fill=LAND)
    grass = Image.open(os.path.join(ROOT, "site/img/ui/grass.webp")).convert("RGBA")
    grass = grass.resize((grass.width * 4, grass.height * 4), Image.NEAREST)
    for x in range(0, W, grass.width):
        im.paste(Image.new("RGB", grass.size, LAND), (x, LAND_Y - grass.height), grass.getchannel("A"))
    return im


def frame_base(s, lang):
    """Everything but the moving screen."""
    im = backdrop()
    d = ImageDraw.Draw(im)
    if s.get("end"):
        icon = Image.open(os.path.join(ROOT, "site/img/pets/panda.still.webp")).convert("RGBA")
        icon = icon.crop(icon.getbbox())
        icon = icon.resize((icon.width * 4, icon.height * 4), Image.NEAREST)
        text(d, 260, "ImagiBuddy", 136, RIM)
        text(d, 440, s["hook"][lang], 76, INK)
        im.paste(icon, ((W - icon.width) // 2, LAND_Y + 40 - icon.height), icon)
        text(d, LAND_Y + 75, s["sub"][lang], 50, INK)
        return im
    text(d, 580, s["hook"][lang], 96, INK, anchor="md")
    d.rounded_rectangle((SX - 30, SY - 30 + 14, W - SX + 30, SY + 240 * ZOOM + 30 + 14), 56, fill="#d9b9cb")
    d.rounded_rectangle((SX - 30, SY - 30, W - SX + 30, SY + 240 * ZOOM + 30), 56, fill=CREAM)
    text(d, SY + 240 * ZOOM + 70, s["sub"][lang], 68, INK)
    return im


def sim(tmp, key, args):
    out = os.path.join(tmp, f"{key}.png")
    r = subprocess.run([SIM, "--scale", "1", "--shot", out, *map(str, args)], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"pet_sim {args}\n{r.stderr}")
    im = Image.open(out).convert("RGB")
    im.load()
    os.remove(out)
    return im


def egg_frames(still, n):
    """The egg screen, tapped every 0.5 s: the same decaying shake as egg::tick (src/ui/egg.cpp)."""
    a = np.array(still)
    sky, ground, shade = a[100, 10], a[180, 10], a[188, 125]
    box = (slice(50, 181), slice(94, 226))
    c = a[box]
    keep = ~((c == sky).all(2) | (c == ground).all(2) | (c == shade).all(2))
    keep &= c[..., 1].astype(int) <= c[..., 0].astype(int) + 12   # not the shadow's soft corners: the egg has no green
    bare = a.copy()
    row = np.where(keep.any(1))[0]
    for y in row:                                         # behind the egg: what its own row shows beside it
        line = bare[50 + y, 94:226]
        line[keep[y]] = shade if (c[y] == shade).all(1).any() else a[50 + y, 10]
    for i in range(n):
        t = (i * 1000 / FPS) % 500
        dx = round(7 * (1 - t / 450) * math.sin(t * 0.035)) if t < 450 else 0
        f = bare.copy()
        ys, xs = np.where(keep)
        f[50 + ys, 94 + xs + dx] = c[ys, xs]
        yield Image.fromarray(f)


def render(name, lang, pool, tmp):
    code = ("nl", "en")[lang]
    out = os.path.join(OUT, f"{name}.{code}.mp4")
    tune = os.path.join(tmp, f"{name}.wav")
    index = list(CLIPS).index(name)
    music.write(tune, sum(round(s["secs"] * FPS) for s in CLIPS[name]) / FPS, CLIPS[name][-1]["secs"], index, 2 * index)
    ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
                           "-r", str(FPS), "-i", "-", "-i", tune, "-map", "0:v", "-map", "1:a",
                           "-af", "loudnorm=I=-16:TP=-1.5", "-ar", "44100", "-c:a", "aac", "-b:a", "192k", "-c:v", "libx264", "-preset", "slow", "-crf", "16", "-pix_fmt", "yuv420p",
                           "-vf", "scale=out_color_matrix=bt709:out_range=tv", "-colorspace", "bt709", "-color_primaries", "bt709",
                           "-color_trc", "bt709", "-movflags", "+faststart", out], stdin=subprocess.PIPE)
    total = 0
    for k, s in enumerate(CLIPS[name]):
        n = round(s["secs"] * FPS)
        base = frame_base(s, lang)
        flags = ["--lang", "en"] if lang else []
        if s.get("end"):
            screens = [None] * n
        elif "egg" in s:
            screens = egg_frames(sim(tmp, f"{name}{code}{k}", ["--egg", s["egg"], "--frames", 40, *flags]), n)
        else:
            screens = pool.map(lambda i: sim(tmp, f"{name}{code}{k}-{i}", [*flags, *moment(s, i, n)]), range(n))
        for i, scr in enumerate(screens):
            if scr:
                base.paste(scr.resize((320 * ZOOM, 240 * ZOOM), Image.NEAREST), (SX, SY))
            if total == 0:
                base.save(out[:-4] + ".png")
            ff.stdin.write(base.tobytes())
            total += 1
    ff.stdin.close()
    if ff.wait():
        raise SystemExit("ffmpeg failed")
    print(f"{os.path.relpath(out, ROOT)}  {total / FPS:.1f} s  {os.path.getsize(out) / 1e6:.1f} MB")


if __name__ == "__main__":
    names = sys.argv[1:] or list(CLIPS)
    unknown = [n for n in names if n not in CLIPS]
    if unknown:
        raise SystemExit(f"no such clip: {', '.join(unknown)} (there are: {', '.join(CLIPS)})")
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor() as pool:
        for n in names:
            for lang in (0, 1):
                render(n, lang, pool, tmp)
