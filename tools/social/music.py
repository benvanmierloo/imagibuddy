"""A soft music-box tune for a clip, computed here note by note: our own, so there is nothing to license.

The bars fill the clip up to its end card, and the last chord lands exactly when that card appears.
"""
import wave

import numpy as np

RATE = 44100
CHORDS = {"C": (48, 55, 64, 67), "Am": (45, 52, 60, 64), "F": (41, 53, 60, 65), "G": (43, 55, 59, 62)}  # bass first
# Eight eighth notes a bar (MIDI numbers, 0 = rest): four bars that repeat, then two that lead to the last chord.
TUNES = [
    ([("C", (76, 0, 79, 0, 76, 74, 72, 0)), ("Am", (72, 0, 76, 0, 81, 0, 79, 0)),
      ("F", (77, 0, 81, 0, 79, 77, 76, 0)), ("G", (74, 0, 79, 0, 74, 0, 71, 0))],
     [("F", (72, 0, 77, 0, 81, 0, 77, 0)), ("G", (79, 0, 77, 0, 74, 0, 71, 0))]),
    ([("C", (72, 74, 76, 0, 79, 0, 76, 0)), ("F", (77, 0, 76, 74, 72, 0, 0, 0)),
      ("Am", (72, 74, 76, 0, 81, 0, 79, 0)), ("G", (79, 0, 76, 0, 74, 0, 0, 0))],
     [("F", (81, 0, 79, 77, 0, 77, 76, 0)), ("G", (74, 0, 76, 0, 74, 0, 71, 0))]),
]


def note(mix, at, midi, gain, ring, partials):
    """Adds one struck note: each partial is (multiple of the pitch, strength, how much faster it dies out)."""
    start = round(at * RATE)
    t = np.arange(max(0, min(round(ring * 5 * RATE), len(mix) - start))) / RATE
    f = 440 * 2 ** ((midi - 69) / 12)
    tone = sum(a * np.sin(2 * np.pi * f * m * t) * np.exp(-t * fast / ring) for m, a, fast in partials)
    mix[start:start + len(t)] += gain * tone * np.minimum(1, t / 0.004)


BELL = [(1, 1, 1), (2, 0.35, 1.8), (4, 0.18, 4), (6.3, 0.05, 9)]
WARM = [(1, 1, 1), (2, 0.4, 1.5), (3, 0.12, 2.5)]


def write(path, secs, end_secs, tune=0, key=0):
    """A stereo wav of `secs`; the last chord comes `end_secs` before the end. key: semitones up."""
    body, close = TUNES[tune % len(TUNES)]
    span = secs - end_secs
    bars = max(2, 2 * round(span / 2.2 / 2))
    plan = [body[i % len(body)] for i in range(bars - 2)] + close
    bar = span / bars
    mix = np.zeros(round(secs * RATE))
    for b, (chord, melody) in enumerate(plan):
        bass, *upper = CHORDS[chord]
        for beat in (0, 2):
            note(mix, (b + beat / 4) * bar, bass + key, 0.30, 0.5, WARM)
        for i in range(8):
            note(mix, (b + i / 8) * bar, upper[(0, 1, 2, 1)[i % 4]] + key, 0.11, 0.25, WARM)
            if melody[i]:
                note(mix, (b + i / 8) * bar, melody[i] + key, 0.32, 0.45, BELL)
    note(mix, span, 48 + key, 0.32, 1.0, WARM)
    for i, m in enumerate((64, 67, 72, 76, 79, 84)):
        note(mix, span + i * bar / 16, m + key, 0.22, 0.8, BELL)

    # A small room: two different fading echoes make it stereo.
    rng = np.random.default_rng(1)
    t = np.arange(round(0.9 * RATE)) / RATE
    size = len(mix) + len(t)
    dry = np.fft.rfft(mix, size)
    sides = []
    for _ in range(2):
        room = rng.standard_normal(len(t)) * np.exp(-t / 0.18)
        room = np.convolve(room, np.ones(8) / 8, "same")
        sides.append(mix + 0.22 * np.fft.irfft(dry * np.fft.rfft(room / np.linalg.norm(room), size), size)[:len(mix)])
    out = np.stack(sides, 1)
    fade = np.minimum(1, (len(out) - np.arange(len(out))) / (0.5 * RATE))
    out *= fade[:, None] * 0.7 / np.abs(out).max()
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((out * 32767).astype("<i2").tobytes())
