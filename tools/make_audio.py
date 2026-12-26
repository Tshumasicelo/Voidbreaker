#!/usr/bin/env python3
"""Makes every sound in Content/Audio: effects and looping music. Needs numpy.

Run: python3 tools/make_audio.py

Everything here is original. The opening and hangar music is written for this game, with a climbing organ,
a lonely piano, warm synth and a deep bass in a very large space.

Music is written as chords and patterns. Notes and echoes that ring past the end of a loop wrap round to its
start, so every track repeats without a gap. Names that start with Music_ or Loop_ repeat in the game.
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
    """Signals are one long row, or two columns for left and right."""
    signal = signal / max(1e-9, np.abs(signal).max()) * peak
    data = (np.clip(signal, -1, 1) * 32767).astype("<i2")
    with wave.open(str(OUT / (name + ".wav")), "wb") as file:
        file.setnchannels(signal.ndim), file.setsampwidth(2), file.setframerate(RATE)
        file.writeframes(data.tobytes())


def space(seconds, seed):
    """The echo of an enormous empty place, for the left and right ear. Low sounds ring longest."""
    t = time(seconds)[:, None]
    noise = np.random.default_rng(seed).standard_normal((len(t), 2))
    out = np.zeros_like(noise)
    for low, high, ring in ((30, 400, 1.0), (400, 2500, 0.75), (2500, 9000, 0.35)):
        for ear in range(2):
            out[:, ear] += band(noise[:, ear], low, high) * np.exp(-6.9 * t[:, 0] / (seconds * ring))
    out *= np.minimum(1, t / 0.03)
    return out / np.sqrt((out ** 2).sum(0))


def echo_in(signal, seconds, seed, wrap=False):
    """Plays a signal (one row or two columns) in that place. With wrap, the echo of the end is heard at the start."""
    if signal.ndim == 1:
        signal = np.stack([signal, signal], 1)
    place = space(seconds, seed)
    size = len(signal) if wrap else len(signal) + len(place)
    folded = np.zeros((size, 2))
    for start in range(0, len(place), size):
        part = place[start:start + size]
        folded[:len(part)] += part
    return np.fft.irfft(np.fft.rfft(signal, size, axis=0) * np.fft.rfft(folded, axis=0), size, axis=0)


# ---- Effects ----

def laser(seconds, top, bottom, thump, crack, seed):
    """A blaster in three parts: a crack of noise, a whistle that dives in pitch, and a deep punch."""
    t = time(seconds)
    whistle = np.sin(2 * np.pi * np.cumsum(bottom + (top - bottom) * np.exp(-t / (seconds * 0.16))) / RATE)
    under = np.sin(np.pi * np.cumsum(bottom + (top - bottom) * np.exp(-t / (seconds * 0.12))) / RATE)
    punch = np.tanh(2.2 * np.sin(2 * np.pi * np.cumsum(thump * (0.7 + 0.9 * np.exp(-t / 0.018))) / RATE))
    # Phone speakers cannot play the deepest notes, so the punch also has a part they can.
    knock = np.sin(2 * np.pi * np.cumsum(thump * 3.2 * (0.6 + 1.2 * np.exp(-t / 0.012))) / RATE)
    noise = band(hiss(seconds, seed), 500, 7500)
    # A second, fainter whistle and a little echo make it sound as if it was fired somewhere real.
    late = int(0.05 * RATE)
    second = np.concatenate([np.zeros(late), whistle[:-late] * np.exp(-t[:-late] / (seconds * 0.14))])
    dust = band(hiss(seconds, seed + 40), 300, 4200) * np.exp(-t / 0.085)
    return (0.34 * whistle * np.exp(-t / (seconds * 0.17)) + 0.13 * second + 0.16 * dust + 0.22 * under * np.exp(-t / (seconds * 0.2)) + 0.62 * punch * np.exp(-t / 0.045)
            + 0.40 * knock * np.exp(-t / 0.03) + crack * noise * np.exp(-t / 0.028)) * np.minimum(1, t / 0.0008) * np.minimum(1, (seconds - t) / 0.03)


def rumble(seconds, seed, parts):
    """An engine heard through the hull: bands of noise that swell slowly. It repeats without a gap."""
    n = int(seconds * RATE)
    t = np.arange(n) / RATE
    f = np.fft.rfftfreq(n, 1 / RATE)
    out = np.zeros(n)
    rng = np.random.default_rng(seed)
    for centre, width, level in parts:
        spectrum = np.fft.rfft(rng.standard_normal(n)) * np.exp(-((f - centre) / width) ** 2)
        layer = np.fft.irfft(spectrum, n)
        turns = rng.integers(1, 4)
        out += level * layer / layer.std() * (1 + 0.22 * np.sin(2 * np.pi * turns * t / seconds + rng.uniform(0, 6)))
    return out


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
    s["Laser"] = (laser(0.26, 7200, 2050, 62, 0.55, 1), 0.46)
    launch = band(hiss(1.1, 1), 120, 2400) * fade(1.1, 0.03, 1.6) + 0.7 * np.sin(sweep(62, 170, 1.1)) * fade(1.1, 0.02, 1.4)
    s["Missile"] = (launch + 0.6 * pad_to(laser(0.3, 2600, 500, 58, 0.5, 3), 1.1), 0.55)
    s["EnemyShot"] = (laser(0.30, 3100, 720, 74, 0.35, 5), 0.34)
    s["Hit"] = (band(hiss(0.08, 2), 900, 7000) * fade(0.08, 0.001, 3) + 0.5 * np.sin(sweep(900, 400, 0.08)) * fade(0.08, 0.001, 3), 0.24)
    s["Explosion"] = (boom(0.8, 60, 3, 1.0), 0.6)
    big = pad_to(boom(2.6, 38, 5, 2.2), 3.0)
    for delay, seed in ((0.28, 7), (0.55, 9), (0.95, 11)):
        part = boom(1.6, 48, seed, 1.5)
        at = int(delay * RATE)
        big[at:at + len(part)] += 0.6 * part
    far = echo_in(big, 3.5, 71)[:, 0]
    s["BigExplosion"] = (pad_to(big, len(far) / RATE)[:len(far)] + 1.1 * far / np.abs(far).max() * np.abs(big).max() * 0.5, 0.9)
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
    # In the key of the opening music.
    ping = chime([880], 0.01, 1.4, 0.10)
    s["Ping"] = (pad_to(ping, 4.0) + 3.0 * pad_to(echo_in(ping, 3.2, 73)[:, 0], 4.0)[:int(4.0 * RATE)], 0.4)
    # A ship the size of a city going by.
    t = time(6.0)
    near = np.exp(-((t - 2.7) / 1.5) ** 2)
    s["GiantPass"] = ((rumble(6.0, 81, [(38, 14, 1.0), (72, 18, 0.8), (150, 40, 0.45), (340, 60, 0.18)]) * (0.12 + near) + 0.5 * np.sin(2 * np.pi * np.cumsum(47 - 6 * np.tanh((t - 2.7) / 1.2)) / RATE) * near * 3)
                      * np.minimum(1, t / 1.0) * np.minimum(1, (6.0 - t) / 1.2), 0.8)
    s["FlyBy"] = ((band(hiss(3.0, 83), 150, 1800) + 0.8 * rumble(3.0, 85, [(90, 30, 1.0), (240, 60, 0.5)]) * 0.5) * np.exp(-((time(3.0) - 0.9) / 0.55) ** 2), 0.5)
    deep = np.tanh(2 * np.sin(sweep(82, 30, 4.5, 0.25))) * fade(4.5, 0.004, 1.8) + 0.5 * pad_to(boom(2.2, 40, 87, 2.0), 4.5)
    s["TitleHit"] = (pad_to(deep, 5.5) + 0.8 * pad_to(echo_in(deep, 4.0, 89)[:, 0], 5.5)[:int(5.5 * RATE)], 0.85)
    # The player's engine, and the hum inside a ship. The game changes the engine's pitch and loudness with speed.
    s["Loop_Engine"] = (rumble(8.0, 91, [(52, 14, 1.0), (104, 16, 0.75), (208, 30, 0.42), (345, 26, 0.34), (700, 160, 0.10)]), 0.5)
    s["Loop_Cabin"] = (rumble(12.0, 93, [(34, 12, 0.8), (88, 26, 0.8), (190, 60, 0.55), (365, 22, 0.40), (560, 90, 0.16)]), 0.4)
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
    """A stereo track with a dry part and a part that is sent into a large space."""

    def __init__(self, bpm, bars):
        self.beat = 60 / bpm
        self.length = int(bars * 4 * self.beat * RATE)
        self.out = np.zeros((self.length, 2))
        self.far = np.zeros((self.length, 2))

    def add(self, beat, signal, level, side=0.0, far=0.0):
        """Adds a sound at a beat. Side is -1 for left to 1 for right. Anything past the end wraps to the start."""
        at = int(beat * self.beat * RATE)
        ears = np.array([np.cos((side + 1) * np.pi / 4), np.sin((side + 1) * np.pi / 4)]) * level * 1.414
        for start in range(0, len(signal), self.length):
            part = signal[start:start + self.length, None] * ears
            index = (at + start + np.arange(len(part))) % self.length
            self.out[index] += part * (1 - far * 0.5)
            if far:
                self.far[index] += part * far

    def echo(self, beats, amount):
        """Repeats that bounce from ear to ear."""
        step = int(beats * self.beat * RATE)
        self.out += amount * np.roll(self.out, step, 0)[:, ::-1] + amount ** 2 * np.roll(self.out, 2 * step, 0)

    def finish(self, name, ring, wet, drive=1.1, peak=0.8):
        mixed = self.out + wet * echo_in(self.far, ring, 61, wrap=True)
        save("Music_" + name, np.tanh(drive * mixed / np.abs(mixed).max()), peak)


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


def organ(number, seconds, attack=0.08):
    """Pipes: steady waves that start with a little breath."""
    t = time(seconds + 0.5)
    f = note(number)
    out = np.zeros(len(t))
    for pipe, level in ((0.5, 0.45), (1, 1.0), (2, 0.6), (3, 0.20), (4, 0.28), (6, 0.07), (8, 0.09)):
        if f * pipe < 7000:
            out += level * (np.sin(2 * np.pi * f * pipe * t) + 0.5 * np.sin(2 * np.pi * f * pipe * 1.0015 * t + pipe))
    breath = band(hiss(len(t) / RATE, number)[:len(t)], f, f * 6) * np.exp(-t / 0.05)
    return (out + 0.5 * breath) * np.minimum(1, t / attack) * np.minimum(1, (seconds + 0.5 - t) / 0.5) * (1 + 0.04 * np.sin(2 * np.pi * 5.1 * t))


def piano(number, seconds, touch=0.5):
    """A soft piano. A harder touch is brighter."""
    t = time(seconds)
    f = note(number)
    out = np.zeros(len(t))
    for k in range(1, 15):
        pitch = f * k * np.sqrt(1 + 0.00035 * k * k)
        if pitch > 9000:
            break
        level = np.exp(-k * f / (900 + 3200 * touch)) / k ** 0.9
        fall = (0.45 + f / 900) * (1 + 0.32 * k)
        out += level * (np.sin(2 * np.pi * pitch * t) + 0.8 * np.sin(2 * np.pi * (pitch + 0.35) * t + 0.7 * k)) * (0.75 * np.exp(-fall * t) + 0.25 * np.exp(-fall * 0.25 * t))
    hammer = band(hiss(seconds, number + 300), 80, 900) * np.exp(-t / 0.012)
    return (out + 0.18 * hammer) * np.minimum(1, t / 0.002) * np.minimum(1, (seconds - t) / 0.2)


def voice(number, seconds, seed=0):
    """A far, wordless voice."""
    t = time(seconds)
    f = note(number) * 2 ** (np.sin(2 * np.pi * 5.0 * t) * np.minimum(1, t / 1.5) * 0.18 / 12)
    phase = 2 * np.pi * np.cumsum(f) / RATE
    base = note(number)
    out = np.zeros(len(t))
    for k in range(1, 22):
        pitch = base * k
        shape = sum(g * np.exp(-((pitch - centre) / width) ** 2) for centre, width, g in ((620, 160, 1.0), (1050, 200, 0.55), (2600, 380, 0.16), (320, 200, 0.4)))
        out += shape * np.sin(k * phase) / k ** 0.3
    breath = band(hiss(seconds, 400 + seed + number), 900, 4500) * 0.08
    return (out + breath) * np.sin(np.pi * np.minimum(1, t / seconds) ** 0.7) ** 1.3


def deep(number, seconds):
    """A bass so low that it is felt. It has a quiet octave for small speakers."""
    t = time(seconds)
    f = note(number)
    return (np.sin(2 * np.pi * f * t) + 0.28 * np.sin(4 * np.pi * f * t) + 0.10 * np.sin(6 * np.pi * f * t)) * np.minimum(1, t / 0.4) * np.minimum(1, (seconds - t) / 0.8)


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
            track.add(start, pad_sound(root + 12 + tone, seconds, bright, 50 + i), 0.085, side=(-0.7, 0.4, -0.3, 0.8)[i], far=0.7)
        for bar in range(hold):
            for beat in bass_beats:
                track.add(start + bar * 4 + beat, bass(root - 12 if root > 40 else root, track.beat * 0.45, 1.6), 0.26)
            for i, beat in enumerate(arp):
                # The pattern climbs, and rises an octave in the second half of the track.
                order = [0, 2, 1, 3, 2, 1, 3, 0]
                high = 36 if step >= bars // hold // 2 else 24
                track.add(start + bar * 4 + beat, pluck(root + high + shape[order[(i + bar * 3) % 8]], 0.7, bright), 0.10, side=0.55 * (-1) ** i, far=0.45)
    track.echo(0.75, 0.32)
    if kit:
        drums(track, bars, *kit, level * 0.55)
    # A far voice over the second half, so that every region sounds like space and not like a machine.
    for step in range(bars // hold // 2, bars // hold, 2):
        root, shape = chords[step % len(chords)]
        track.add(step * hold * 4, voice(root + 24 + shape[2], hold * 4 * track.beat * 1.4), 0.10, far=1.0)
    track.finish(name, 3.2, 0.55)


def opening():
    """Written against Core/VBOpening.h. One beat is one second, and the film's cuts fall on these bars."""
    track = Track(60, 12)
    chords = [  # Bass, then the hand. One bar each.
        (26, [50, 57, 62]), (26, [50, 57, 60, 64, 65]), (34, [50, 53, 57, 62]), (31, [50, 55, 58, 64]),
        (29, [53, 57, 62, 64]), (28, [52, 55, 60, 62]), (33, [52, 57, 62, 64]), (34, [53, 57, 62, 65]),
        (36, [55, 60, 64, 67]), (38, [54, 57, 62, 64, 66]), (26, [50, 57, 62, 66, 69]), (26, [50, 57, 62]),
    ]
    # How strongly each layer plays in each bar.
    pads = [0.45, 0.6, 0.65, 0.6, 0.6, 0.65, 0.8, 1.25, 1.25, 0.85, 1.25, 0.5]
    pipes = [0, 0.25, 0.2, 0.3, 0.45, 0.55, 0.8, 1.5, 1.5, 0.8, 1.4, 0]
    runs = [0, 0, 0, 0, 0.35, 0.5, 0.75, 1.5, 1.5, 0.7, 0.9, 0]
    for bar, (low, hand) in enumerate(chords):
        track.add(bar * 4, deep(low, 4.6), 0.34 * (0.22 + 0.78 * pads[bar] ** 2))
        for i, tone in enumerate(hand):
            side = -0.8 + 1.6 * i / (len(hand) - 1)
            track.add(bar * 4, pad_sound(tone, 4.0, 1500, 60 + i), 0.060 * pads[bar], side, 0.9)
            if pipes[bar]:
                track.add(bar * 4, organ(tone, 4.0, 0.5), 0.045 * pipes[bar], side * 0.6, 0.7)
        if runs[bar]:
            # The organ climbs in groups of three against the beat, so it never seems to land.
            ladder = [n + 12 for n in hand] + [n + 24 for n in hand]
            for i in range(16):
                level = runs[bar] * (0.75 + 0.25 * (i % 3 == 0)) * 0.055
                track.add(bar * 4 + i * 0.25, organ(ladder[(i % 3) * 2 % len(ladder) + (i // 3) % 3], 0.24, 0.012), level, 0.5 * np.sin(i * 1.3), 0.6)
    melody = [  # Beat, note, touch.
        (2.0, 69, 0.3), (3.5, 74, 0.3), (5.0, 76, 0.35), (6.5, 72, 0.3), (9.0, 70, 0.3), (10.5, 69, 0.3), (12.0, 74, 0.35), (14.5, 67, 0.3),
        (16.0, 77, 0.4), (17.5, 76, 0.4), (19.0, 69, 0.4), (20.0, 74, 0.45), (21.5, 72, 0.45), (23.0, 67, 0.45), (24.0, 76, 0.5), (25.5, 81, 0.5), (27.0, 79, 0.5),
        (28.0, 82, 0.8), (29.5, 81, 0.7), (31.0, 77, 0.65), (32.0, 79, 0.75), (33.5, 76, 0.7), (35.0, 84, 0.7),
        (36.0, 81, 0.6), (37.5, 78, 0.5), (39.0, 76, 0.4), (40.0, 86, 0.85), (42.0, 81, 0.6), (43.5, 78, 0.4), (45.0, 74, 0.3),
    ]
    for beat, tone, touch in melody:
        track.add(beat, piano(tone, 5.0, touch), 0.15 + 0.16 * touch, 0.15 * np.sin(beat), 0.65)
        if touch >= 0.6:
            track.add(beat, piano(tone - 12, 5.0, touch), 0.10, -0.2, 0.6)
    for beat, tone, seconds, level in ((4, 69, 4.5, 0.10), (12, 74, 5, 0.10), (20, 72, 4.5, 0.12), (24, 76, 4.5, 0.16), (28, 77, 4.5, 0.24), (32, 79, 4.5, 0.24), (36, 78, 4.5, 0.18), (40, 81, 6, 0.24)):
        track.add(beat, voice(tone, seconds), level, 0.25 * np.sin(beat), 1.0)
    rise = band(hiss(4.0, 95), 300, 5000) * np.linspace(0, 1, int(4.0 * RATE)) ** 3
    track.add(24, rise, 0.10, 0, 0.6)
    track.finish("Opening", 6.0, 0.95, 1.35, 0.88)


def hangar():
    """Quiet and wide, with a piece of the opening's tune."""
    track = Track(72, 16)
    chords = [(26, [50, 57, 60, 64]), (34, [50, 53, 57, 62]), (29, [53, 57, 60, 67]), (31, [50, 55, 58, 62])]
    tune = [(0, 69), (1.5, 74), (3, 76), (6, 72), (8, 70), (9.5, 69), (11, 65), (16, 69), (17.5, 72), (19, 77), (22, 76), (24, 74), (25.5, 70), (27, 67)]
    beat_sound = np.tanh(1.6 * np.sin(sweep(95, 42, 0.4, 0.4)) * fade(0.4, 0.004, 2.0))
    for step in range(8):
        low, hand = chords[step % 4]
        start = step * 8
        track.add(start, deep(low, 8 * track.beat), 0.26)
        for i, tone in enumerate(hand):
            track.add(start, pad_sound(tone, 8 * track.beat, 1300, 70 + i), 0.055, -0.8 + 0.53 * i, 0.9)
            if step >= 4:
                track.add(start, organ(tone, 8 * track.beat, 1.2), 0.020, 0.5 - 0.33 * i, 0.8)
        for i in range(16):
            track.add(start + i * 0.5, pluck(hand[(i * 3) % 4] + 24, 0.9, 1500), 0.030 + 0.015 * (step >= 4), 0.7 * (-1) ** i, 0.7)
        for beat in range(8):
            track.add(start + beat, beat_sound, 0.13 if beat % 2 == 0 else 0.07)
    for beat, tone in tune:
        track.add(beat, piano(tone, 5.0, 0.35), 0.20, 0.2, 0.6)
        track.add(beat + 32, piano(tone + (12 if beat < 16 else 0), 5.0, 0.4), 0.17, -0.2, 0.7)
    for beat, tone in ((8, 69), (24, 70), (40, 74), (56, 74)):
        track.add(beat, voice(tone, 7.0), 0.09, 0, 1.0)
    track.finish("Hangar", 5.0, 0.8, 1.15, 0.72)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with ProcessPoolExecutor() as pool:
        for done in [pool.submit(effects), pool.submit(opening), pool.submit(hangar)] + [pool.submit(song, name) for name in SONGS]:
            done.result()
