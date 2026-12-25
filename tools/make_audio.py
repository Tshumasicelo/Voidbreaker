#!/usr/bin/env python3
"""Makes every sound in Content/Audio: effects and looping music. Needs numpy.

Run: python3 tools/make_audio.py

Music is written as chords and patterns. Notes that ring past the end of a loop wrap round to its start,
so every track repeats without a gap.
"""
import wave
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

OUT = Path(__file__).resolve().parent.parent / "Content" / "Audio"
RATE = 32000


def time(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def sweep(start, end, seconds, curve=1.0):
    """The phase of a tone that slides from one pitch to another."""
    t = time(seconds)
    pitch = start + (end - start) * (t / seconds) ** curve
    return 2 * np.pi * np.cumsum(pitch) / RATE


def fade(seconds, attack=0.004, power=2.0):
    t = time(seconds)
    return np.minimum(1, t / attack) * (1 - t / seconds) ** power


def hiss(seconds, seed):
    return np.random.default_rng(seed).uniform(-1, 1, int(seconds * RATE))


def band(signal, low, high):
    """Keeps the frequencies between low and high, with soft edges."""
    spectrum = np.fft.rfft(signal)
    f = np.fft.rfftfreq(len(signal), 1 / RATE) + 1e-9
    return np.fft.irfft(spectrum / np.sqrt(1 + (low / f) ** 6) / np.sqrt(1 + (f / high) ** 6), len(signal))


def pad_to(signal, seconds):
    return np.pad(signal, (0, max(0, int(seconds * RATE) - len(signal))))


def save(name, signal, peak):
    signal = signal / max(1e-9, np.abs(signal).max()) * peak
    data = (np.clip(signal, -1, 1) * 32767).astype("<i2")
    with wave.open(str(OUT / (name + ".wav")), "wb") as file:
        file.setnchannels(1), file.setsampwidth(2), file.setframerate(RATE)
        file.writeframes(data.tobytes())


# ---- Effects ----

def boom(seconds, low, seed, size):
    body = np.sin(sweep(low * 2.4, low * 0.6, seconds, 0.4)) * fade(seconds, 0.002, 2.2)
    crack = band(hiss(seconds, seed), 60, 1400 / size) * fade(seconds, 0.002, 3.0)
    fizz = band(hiss(seconds, seed + 1), 1200, 6000) * fade(seconds, 0.002, 7.0)
    return np.tanh(1.9 * (body + 1.1 * crack + 0.35 * fizz))


def chime(notes, gap, ring, bright=0.35):
    out = np.zeros(int((gap * len(notes) + ring) * RATE))
    for i, note in enumerate(notes):
        t = time(ring)
        tone = (np.sin(2 * np.pi * note * t) + bright * np.sin(4 * np.pi * note * t) + bright * 0.4 * np.sin(6.01 * np.pi * note * t)) * fade(ring, 0.003, 3)
        at = int(i * gap * RATE)
        out[at:at + len(tone)] += tone
    return out


def effects():
    s = {}
    p = sweep(1500, 330, 0.15, 0.55)
    s["Laser"] = ((np.sin(p) + 0.4 * np.sin(2 * p) + 0.2 * np.sign(np.sin(p * 0.5))) * fade(0.15, 0.001, 2.0), 0.34)
    s["Missile"] = (band(hiss(0.7, 1), 200, 2600) * fade(0.7, 0.05, 1.4) + 0.5 * np.sin(sweep(90, 260, 0.7)) * fade(0.7, 0.03, 1.6), 0.5)
    p = sweep(720, 210, 0.2, 0.7)
    s["EnemyShot"] = (np.sin(p + 1.6 * np.sin(p * 1.5)) * fade(0.2, 0.002, 2.2), 0.22)
    s["Hit"] = (band(hiss(0.08, 2), 900, 7000) * fade(0.08, 0.001, 3) + 0.5 * np.sin(sweep(900, 400, 0.08)) * fade(0.08, 0.001, 3), 0.24)
    s["Explosion"] = (boom(0.8, 60, 3, 1.0), 0.6)
    big = pad_to(boom(2.6, 38, 5, 2.2), 3.0)
    for delay, seed in ((0.28, 7), (0.55, 9), (0.95, 11)):
        part = boom(1.6, 48, seed, 1.5)
        at = int(delay * RATE)
        big[at:at + len(part)] += 0.6 * part
    s["BigExplosion"] = (big, 0.9)
    s["PlayerHit"] = (boom(0.45, 85, 13, 1.2) + 0.4 * np.sign(np.sin(sweep(210, 90, 0.45))) * fade(0.45, 0.002, 3), 0.65)
    p = sweep(1250, 860, 0.3)
    s["ShieldHit"] = ((np.sin(p) + 0.6 * np.sin(p * 1.503)) * fade(0.3, 0.002, 2.6), 0.32)
    p = sweep(220, 880, 0.55, 0.6)
    s["ShieldUp"] = ((np.sin(p) + 0.5 * np.sin(p * 1.5) + 0.3 * np.sin(p * 2.01)) * fade(0.55, 0.06, 1.4), 0.45)
    s["Pickup"] = (chime([659, 988, 1319], 0.06, 0.32), 0.42)
    t = time(0.7)
    s["Warning"] = (np.sign(np.sin(2 * np.pi * np.where(t % 0.35 < 0.175, 620, 465) * t)) * 0.5 * np.minimum(1, (0.7 - t) * 20), 0.30)
    s["Warning"] = (band(s["Warning"][0], 200, 2600), 0.34)
    p = sweep(150, 140, 1.0)
    s["Beam"] = (np.tanh(2.4 * (np.sin(p) + 0.7 * np.sin(2.01 * p) + 0.5 * np.sin(5.02 * p) + 0.6 * band(hiss(1.0, 15), 1500, 6000))) * fade(1.0, 0.01, 1.1), 0.5)
    s["Slam"] = (boom(0.9, 46, 17, 1.8) + 0.35 * pad_to(chime([233, 311], 0.0, 0.7, 0.8), 0.9)[:int(0.9 * RATE)], 0.7)
    p = sweep(2000, 180, 0.4, 0.5)
    s["Blink"] = ((np.sin(p) + 0.5 * band(hiss(0.4, 19), 2000, 8000)) * np.sin(np.pi * time(0.4) / 0.4) ** 0.6, 0.38)
    s["Dash"] = (band(hiss(0.45, 21), 300, 3500) * np.sin(np.pi * time(0.45) / 0.45) ** 2 + 0.3 * np.sin(sweep(130, 420, 0.45)) * fade(0.45, 0.05), 0.42)
    p = sweep(70, 560, 0.9, 1.6)
    s["Special"] = (np.tanh(1.5 * (np.sin(p) + 0.5 * np.sin(2 * p) + 0.5 * band(hiss(0.9, 23), 800, 5000) * time(0.9))) * fade(0.9, 0.02, 0.8), 0.6)
    s["Tap"] = (chime([1175], 0.01, 0.07, 0.2), 0.26)
    s["Buy"] = (chime([523, 659, 784, 1047], 0.07, 0.5), 0.45)
    s["Deny"] = (band(np.sign(np.sin(sweep(196, 165, 0.22))), 60, 1500) * fade(0.22, 0.002, 1.2), 0.3)
    s["Talk"] = (chime([880, 1109], 0.035, 0.09, 0.15), 0.2)
    s["Ping"] = (chime([1397], 0.01, 1.8, 0.12) + 0.3 * np.roll(chime([1397], 0.01, 1.8, 0.1), int(0.4 * RATE)), 0.4)
    s["Won"] = (chime([392, 494, 587, 784, 988, 1175], 0.13, 1.5), 0.6)
    s["Lost"] = (chime([392, 370, 311, 233], 0.28, 1.5, 0.5), 0.5)
    rise = np.sin(sweep(55, 220, 1.4, 2.0)) * np.linspace(0, 1, int(1.4 * RATE)) ** 1.5
    s["BossSting"] = (np.concatenate([rise * 0.8 + 0.3 * band(hiss(1.4, 25), 400, 4000) * np.linspace(0, 1, len(rise)) ** 3, boom(2.0, 44, 27, 2.0)]), 0.8)
    for name, (signal, peak) in s.items():
        save(name, signal, peak)


# ---- Music ----

def note(number):
    return 440 * 2 ** ((number - 69) / 12)


class Track:
    def __init__(self, bpm, bars):
        self.beat = 60 / bpm
        self.length = int(bars * 4 * self.beat * RATE)
        self.out = np.zeros(self.length)

    def add(self, beat, signal, level):
        """Adds a sound at a beat. Anything past the end wraps to the start."""
        at = int(beat * self.beat * RATE)
        for start in range(0, len(signal), self.length):
            part = signal[start:start + self.length]
            index = (at + start + np.arange(len(part))) % self.length
            self.out[index] += level * part

    def echo(self, beats, amount):
        self.out += amount * np.roll(self.out, int(beats * self.beat * RATE)) + amount ** 2 * np.roll(self.out, int(2 * beats * self.beat * RATE))


def pad_sound(number, seconds, bright, seed):
    """A slow, wide chord tone made of slightly mistuned waves."""
    t = time(seconds + 1.2)
    rng = np.random.default_rng(seed + number)
    out = np.zeros(len(t))
    for detune in (-0.12, -0.04, 0.05, 0.11):
        f, start = note(number + detune), rng.uniform(0, 6.28)
        for harmonic in range(1, 9):
            out += np.sin(2 * np.pi * f * harmonic * t + start * harmonic) / harmonic * np.exp(-harmonic * f / bright)
    swell = np.minimum(1, t / (seconds * 0.35)) * np.minimum(1, (seconds + 1.2 - t) / 1.2)
    return out * swell * (1 + 0.15 * np.sin(2 * np.pi * 0.23 * t))


def pluck(number, seconds, bright):
    t = time(seconds)
    f = note(number)
    return sum(np.sin(2 * np.pi * f * h * t) / h * np.exp(-t * (4 + 5 * h * 700 / bright)) for h in range(1, 7)) * np.minimum(1, t / 0.003)


def bass(number, seconds, drive):
    t = time(seconds)
    f = note(number)
    body = np.sin(2 * np.pi * f * t) + 0.5 * np.sin(4 * np.pi * f * t) + 0.3 * np.sin(6 * np.pi * f * t)
    return np.tanh(drive * body) * np.minimum(1, t / 0.005) * np.minimum(1, (seconds - t) / 0.03)


def drums(track, bars, kick, snare, hat, level):
    k = np.tanh(2 * np.sin(sweep(150, 44, 0.28, 0.35)) * fade(0.28, 0.001, 2.2))
    s = (band(hiss(0.22, 31), 700, 6500) + 0.5 * np.sin(sweep(230, 160, 0.22))) * fade(0.22, 0.001, 3)
    h = band(hiss(0.06, 33), 5500, 14000) * fade(0.06, 0.001, 3)
    for bar in range(bars):
        for beat in kick:
            track.add(bar * 4 + beat, k, level)
        for beat in snare:
            track.add(bar * 4 + beat, s, level * 0.55)
        for i, beat in enumerate(hat):
            track.add(bar * 4 + beat, h, level * (0.30 if i % 2 else 0.18))
        if bar % 8 == 7:  # A short fill before the loop turns.
            for i in range(4):
                track.add(bar * 4 + 3 + i * 0.25, s, level * (0.2 + 0.1 * i))


# Name: speed, bars, chords (as notes above the root of each chord), root notes, brightness, arpeggio, bass, drums, drum level.
MINOR, MAJOR, SUS, DIM = (0, 3, 7, 10), (0, 4, 7, 11), (0, 5, 7, 12), (0, 3, 6, 9)
EIGHTHS = [i * 0.5 for i in range(8)]
SIXTEENTHS = [i * 0.25 for i in range(16)]
SONGS = {
    "Opening": (60, 8, [(38, MINOR), (34, MAJOR), (41, SUS), (36, SUS)], 1500, [], [0], None, 0),
    "Hangar": (84, 16, [(45, MINOR), (41, MAJOR), (36, MAJOR), (43, SUS)], 1900, [0, 1, 2.5, 3], [0, 2.5], ([0, 2.5], [2], EIGHTHS), 0.35),
    "Region1": (116, 16, [(45, MINOR), (41, MAJOR), (48, MAJOR), (43, SUS)], 2600, EIGHTHS, [0, 1.5, 3], ([0, 1, 2, 3], [1, 3], EIGHTHS), 0.62),
    "Region2": (126, 16, [(40, MINOR), (43, MAJOR), (38, MINOR), (35, SUS)], 2300, SIXTEENTHS[::3], [0, 0.75, 1.5, 2.5, 3], ([0, 1, 2, 3], [1, 3], SIXTEENTHS), 0.72),
    "Region3": (104, 16, [(37, MINOR), (45, MAJOR), (44, SUS), (40, MAJOR)], 3200, [0, 0.75, 1.5, 2.25, 3, 3.75], [0, 2], ([0, 2.5], [2], EIGHTHS), 0.5),
    "Region4": (112, 16, [(36, MINOR), (36, DIM), (39, MAJOR), (34, SUS)], 1700, [0, 1, 2, 3], [0, 0.5, 1, 2, 2.5, 3], ([0, 1, 2, 3], [1, 3, 3.5], [0.5, 1.5, 2.5, 3.5]), 0.8),
    "Region5": (98, 16, [(35, MINOR), (36, DIM), (35, MINOR), (31, SUS)], 1500, [0, 1.5, 2.75], [0, 3], ([0, 0.75, 2.5], [2], [1, 3]), 0.6),
    "Region6": (120, 16, [(38, MINOR), (39, MAJOR), (34, MAJOR), (37, DIM)], 2700, EIGHTHS, [0, 0.75, 1.5, 2.25, 3], ([0, 1, 2, 3], [1, 3], SIXTEENTHS), 0.72),
    "Boss": (138, 16, [(38, MINOR), (38, DIM), (34, MAJOR), (33, SUS)], 2500, SIXTEENTHS[::2], [0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5], ([0, 1, 2, 3], [1, 3], SIXTEENTHS), 0.9),
    "FinalBoss": (146, 16, [(36, MINOR), (37, MAJOR), (39, DIM), (31, SUS)], 3000, SIXTEENTHS, [0, 0.5, 0.75, 1.5, 2, 2.5, 2.75, 3.5], ([0, 0.75, 1, 2, 2.75, 3], [1, 3], SIXTEENTHS), 0.95),
}


def song(name):
    bpm, bars, chords, bright, arp, bass_beats, kit, level = SONGS[name]
    track = Track(bpm, bars)
    hold = 2 if bars > 8 else 2
    for step in range(bars // hold):
        root, shape = chords[step % len(chords)]
        start, seconds = step * hold * 4, hold * 4 * track.beat
        for i, tone in enumerate(shape):
            track.add(start, pad_sound(root + 12 + tone, seconds, bright, 50 + i), 0.085)
        for bar in range(hold):
            for beat in bass_beats:
                track.add(start + bar * 4 + beat, bass(root - 12 if root > 40 else root, track.beat * 0.45, 1.6), 0.26)
            for i, beat in enumerate(arp):
                # The pattern climbs, and rises an octave in the second half of the track.
                order = [0, 2, 1, 3, 2, 1, 3, 0]
                high = 36 if step >= bars // hold // 2 else 24
                track.add(start + bar * 4 + beat, pluck(root + high + shape[order[(i + bar * 3) % 8]], 0.7, bright), 0.10)
    if name == "Opening":
        for beat, tone in ((0, 74), (6, 77), (12, 81), (16, 79), (24, 82), (28, 86)):
            track.add(beat, pluck(tone, 3.0, 900), 0.22)
    track.echo(0.75, 0.32)
    if kit:
        drums(track, bars, *kit, level * 0.55)
    save("Music_" + name, np.tanh(1.15 * track.out / np.abs(track.out).max()), 0.8)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor() as pool:
        for done in [pool.submit(effects)] + [pool.submit(song, name) for name in SONGS]:
            done.result()
