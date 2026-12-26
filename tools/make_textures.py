#!/usr/bin/env python3
"""Paints the textures in Content/Art. Needs numpy and Pillow.

Run: python3 tools/make_textures.py            for everything
     python3 tools/make_textures.py alien sky2 for some of them
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from functools import partial
from pathlib import Path

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parent.parent / "Content" / "Art"


def noise(shape, power, seed):
    """Cloudy noise that tiles in both directions, from 0 to 1. A higher power gives softer clouds."""
    height, width = shape
    rng = np.random.default_rng(seed)
    y = np.fft.fftfreq(height)[:, None] * height
    x = np.fft.rfftfreq(width)[None, :] * width * (height / width)
    distance = np.sqrt(x * x + y * y)
    distance[0, 0] = 1
    spectrum = np.fft.rfft2(rng.standard_normal(shape)) / distance ** power
    spectrum[0, 0] = 0
    field = np.fft.irfft2(spectrum, s=shape)
    low, high = np.percentile(field, [0.5, 99.5])
    return np.clip((field - low) / (high - low), 0, 1)


def smooth(low, high, value):
    t = np.clip((value - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


def save(name, image):
    Image.fromarray((np.clip(image, 0, 1) * 255 + 0.5).astype(np.uint8)).save(OUT / name, optimize=True)


def normals(height, strength):
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    n = np.stack([-dx, -dy, np.ones_like(height)], -1)  # Unreal's convention: green points down the image.
    return n / np.linalg.norm(n, axis=-1, keepdims=True) * 0.5 + 0.5


def panels(prefix, seed, size, smallest, light_colour, light_chance):
    """Armour plates: colour, bumps, and small lights."""
    rng = np.random.default_rng(seed)
    shade, height, light = np.ones((size, size)), np.ones((size, size)), np.zeros((size, size))

    def plate(x0, y0, x1, y1, depth):
        w, h = x1 - x0, y1 - y0
        if (max(w, h) > smallest * 2 and depth < 9) and (depth < 3 or rng.random() < 0.84):
            cut = rng.uniform(0.3, 0.7)
            if w * rng.uniform(0.7, 1.4) > h:
                middle = int(x0 + w * cut)
                plate(x0, y0, middle, y1, depth + 1), plate(middle, y0, x1, y1, depth + 1)
            else:
                middle = int(y0 + h * cut)
                plate(x0, y0, x1, middle, depth + 1), plate(x0, middle, x1, y1, depth + 1)
            return
        shade[y0:y1, x0:x1] = rng.choice([0.62, 0.9, 0.94, 0.97, 1.0], p=[0.07, 0.15, 0.24, 0.27, 0.27])
        gap = 2
        for edge in (np.s_[y0:y0 + gap, x0:x1], np.s_[y0:y1, x0:x0 + gap]):
            height[edge], shade[edge] = 0, 0.28
        kind = rng.random()
        if w > 26 and h > 26:
            if kind < 0.16:  # Vent slats.
                for y in range(y0 + 9, y1 - 7, 7):
                    height[y:y + 3, x0 + 9:x1 - 8], shade[y:y + 3, x0 + 9:x1 - 8] = 0.2, 0.35
            elif kind < 0.34:  # Raised hatch.
                height[y0 + 9:y1 - 8, x0 + 9:x1 - 8] = 1.6
                shade[y0 + 9:y1 - 8, x0 + 9:x1 - 8] *= 0.86
            elif kind < 0.34 + light_chance:  # Slot of light.
                y, x = (y0 + y1) // 2, (x0 + x1) // 2
                half = min(w, 90) // 3
                light[y - 2:y + 3, x - half:x + half], height[y - 4:y + 5, x - half - 3:x + half + 3] = 1, 0.3
            else:  # Rivets.
                for y, x in ((y0 + 7, x0 + 7), (y0 + 7, x1 - 6), (y1 - 6, x0 + 7), (y1 - 6, x1 - 6)):
                    height[y - 1:y + 1, x - 1:x + 1], shade[y - 1:y + 1, x - 1:x + 1] = 0.4, 0.5

    plate(0, 0, size, size, 0)
    dirt = noise((size, size), 1.5, seed + 1)
    streaks = np.repeat(noise((size, 16), 0.7, seed + 2), size // 16, 1)
    shade *= 0.8 + 0.2 * smooth(0.2, 0.7, dirt)
    shade *= 0.93 + 0.07 * streaks
    # Bare metal shows where paint has chipped along the seams.
    seams = np.maximum.reduce([np.roll(1 - np.minimum(height, 1), s, a) for s in (-3, 3) for a in (0, 1)])
    chips = seams * smooth(0.66, 0.78, noise((size, size), 0.8, seed + 3))
    shade = shade * (1 - 0.35 * chips)
    save(prefix + "_Colour.png", np.repeat(shade[..., None], 3, -1))
    save(prefix + "_Normal.png", normals(height + 0.12 * dirt, 1.1))
    glow = light.copy()
    for step in (1, 2, 3, 5):
        glow = np.maximum(glow, 0.45 / step * np.maximum.reduce([np.roll(light, s * step, a) for s in (-1, 1) for a in (0, 1)]))
    save(prefix + "_Lights.png", glow[..., None] * np.array(light_colour))


def armour(prefix, seed, size, count, light_colour):
    """Irregular overlapping plates, as on the battleship reference: colour, bumps, and light in some of the gaps."""
    rng = np.random.default_rng(seed)
    points, stretch = rng.random((count, 2)), np.array([1.0, 1.9])  # Long plates that run along the hull.
    axis = (np.arange(size) + 0.5) / size
    wobble = (noise((size, size), 1.7, seed + 5) - 0.5) * 0.016
    first, second = np.full((size, size), 9.0), np.full((size, size), 9.0)
    owner = np.zeros((size, size), int)
    for index, (px, py) in enumerate(points):
        dx, dy = np.abs(axis - px), np.abs(axis - py)
        dx, dy = np.minimum(dx, 1 - dx) * stretch[0], np.minimum(dy, 1 - dy) * stretch[1]
        # Mixing two distance rules gives straight, angular edges.
        gap = 0.55 * (dx[None, :] + dy[:, None]) + 0.45 * np.maximum(dx[None, :], dy[:, None] * 1.1) + wobble
        closer = gap < first
        second = np.where(closer, first, np.minimum(second, gap))
        first, owner = np.where(closer, gap, first), np.where(closer, index, owner)
    edge = second - first
    seam = 1 - smooth(0.0016, 0.0052, edge)
    bevel = smooth(0.003, 0.022, edge)
    dirt, scratch = noise((size, size), 1.5, seed + 1), noise((size, size), 0.7, seed + 2)
    shade = rng.uniform(0.74, 1.0, count)[owner] * (0.84 + 0.16 * bevel)
    shade *= 0.74 + 0.26 * smooth(0.2, 0.75, dirt)
    shade += 0.14 * smooth(0.8, 0.98, scratch) * smooth(0.004, 0.012, edge) * (1 - smooth(0.012, 0.03, edge))  # Worn edges.
    shade *= 1 - 0.62 * seam
    save(prefix + "_Colour.png", np.repeat(shade[..., None], 3, -1))
    save(prefix + "_Normal.png", normals(bevel * 3 + rng.uniform(0, 1.5, count)[owner] + dirt * 0.8, 0.6))
    lit = (rng.random(count) < 0.10)[owner] * smooth(0.5, 0.62, noise((size, size), 1.4, seed + 3))
    core = 1 - smooth(0.0012, 0.0034, edge)
    halo = np.exp(-edge / 0.006) * 0.3
    save(prefix + "_Lights.png", ((core + halo) * lit)[..., None] * np.array(light_colour))


def earth():
    """The home planet, seen from the hangar window and in the first mission."""
    shape = (1024, 2048)
    land = noise(shape, 1.85, 41) * 0.75 + noise(shape, 1.3, 42) * 0.25
    ground, dry = smooth(0.52, 0.56, land), noise(shape, 1.5, 43)
    latitude = np.abs(np.linspace(-1, 1, shape[0]))[:, None]
    sea = np.array([0.02, 0.10, 0.28]) + smooth(0.40, 0.53, land)[..., None] * np.array([0.02, 0.13, 0.17])
    soil = np.array([0.10, 0.19, 0.09]) * (1 - dry[..., None]) + np.array([0.38, 0.30, 0.18]) * dry[..., None]
    image = sea * (1 - ground[..., None]) + soil * ground[..., None]
    ice = smooth(0.80, 0.88, latitude + (land - 0.5) * 0.2)[..., None]
    image = image * (1 - ice) + 0.86 * ice
    swirl = noise(shape, 1.55, 44) * 0.6 + noise(shape, 1.15, 45) * 0.4
    cloud = (smooth(0.50, 0.74, swirl) * 0.92)[..., None]
    save("Earth.png", image * (1 - cloud) + np.array([0.90, 0.94, 1.0]) * cloud)


def world(name, seed, deep, middle, bright, dust, clouds):
    """A dry or frozen world: bands and basins, long scratches of wind, and old craters."""
    shape = (1024, 2048)
    broad, fine, wind = noise(shape, 1.9, seed), noise(shape, 1.05, seed + 1), noise(shape, 1.5, seed + 2)
    streak = noise((1024, 2048), 1.35, seed + 3)
    streak = sum(np.roll(streak, k * 5, 1) for k in range(24)) / 24
    height = 0.55 * broad + 0.20 * fine + 0.25 * streak
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:shape[0], 0:shape[1]]
    for _ in range(70):
        cy, cx, r = rng.uniform(140, 880), rng.uniform(0, 2048), rng.pareto(2.2) * 7 + 4
        r = min(r, 60)
        stretch = max(0.25, np.sin(cy / 1024 * np.pi))  # Round on the ball, so wide on the flat map near the poles.
        top, end = int(max(0, cy - 2 * r)), int(min(1023, cy + 2 * r))
        d = np.hypot((np.abs(x[top:end] - cx + 1024) % 2048 - 1024) * stretch, y[top:end] - cy) / r
        height[top:end] += 0.12 * np.exp(-((d - 1) / 0.18) ** 2) - 0.10 * (d < 1) * (1 - d ** 2)
    colour = np.array(deep) + smooth(0.22, 0.58, height)[..., None] * (np.array(middle) - np.array(deep)) + smooth(0.55, 0.92, height)[..., None] * (np.array(bright) - np.array(middle))
    slope = (np.roll(height, -2, 1) - np.roll(height, 2, 1)) * 2.6 + (np.roll(height, -2, 0) - np.roll(height, 2, 0)) * 1.6
    colour = colour * (1 + np.clip(slope, -0.35, 0.35))[..., None]
    veil = (smooth(0.52, 0.80, wind * 0.6 + streak * 0.4) * clouds)[..., None]
    save(name, colour * (1 - veil) + np.array(dust) * veil)


def red():
    world("PlanetRed.png", 601, (0.30, 0.12, 0.07), (0.66, 0.31, 0.17), (0.86, 0.55, 0.36), (0.88, 0.66, 0.50), 0.45)


def teal():
    world("PlanetTeal.png", 701, (0.10, 0.22, 0.24), (0.34, 0.56, 0.55), (0.70, 0.82, 0.76), (0.80, 0.90, 0.90), 0.60)


# One sky for each mission: empty space, main cloud, its bright parts, second cloud, its bright parts, cover, seed.
SKIES = {
    1: ([0.020, 0.043, 0.102], [0.165, 0.090, 0.275], [0.42, 0.12, 0.30], [0.02, 0.13, 0.20], [0.10, 0.46, 0.48], 0.38, 1),
    2: ([0.040, 0.012, 0.020], [0.185, 0.036, 0.040], [0.36, 0.13, 0.05], [0.10, 0.02, 0.05], [0.34, 0.18, 0.09], 0.42, 101),
    3: ([0.012, 0.022, 0.065], [0.045, 0.060, 0.215], [0.14, 0.12, 0.34], [0.01, 0.12, 0.24], [0.08, 0.46, 0.60], 0.38, 201),
    4: ([0.022, 0.028, 0.038], [0.085, 0.095, 0.120], [0.38, 0.19, 0.07], [0.05, 0.06, 0.08], [0.24, 0.24, 0.26], 0.44, 301),
    5: ([0.009, 0.010, 0.024], [0.070, 0.028, 0.125], [0.18, 0.06, 0.30], [0.01, 0.11, 0.08], [0.10, 0.52, 0.36], 0.45, 401),
    6: ([0.006, 0.006, 0.014], [0.080, 0.062, 0.140], [0.34, 0.30, 0.44], [0.03, 0.03, 0.06], [0.30, 0.30, 0.42], 0.47, 501),
}


def sky(number):
    """The space around one mission, as a full 360 degree picture."""
    base, main, main_bright, other, other_bright, cover, seed = SKIES[number]
    shape = (1024, 2048)
    big, mid, fine = noise(shape, 2.0, seed), noise(shape, 1.75, seed + 1), noise(shape, 1.45, seed + 2)
    cloud = smooth(cover, cover + 0.47, big * 0.6 + mid * 0.28 + fine * 0.12)
    second = smooth(0.46, 0.86, noise(shape, 1.95, seed + 6) * 0.6 + noise(shape, 1.6, seed + 7) * 0.4)
    dark = smooth(0.45, 0.8, noise(shape, 1.75, seed + 8))
    image = np.ones(shape + (3,)) * np.array(base)
    image += cloud[..., None] * np.array(main)
    image += (cloud ** 3)[..., None] * np.array(main_bright)
    image += second[..., None] * np.array(other)
    image += (second ** 4 * fine)[..., None] * np.array(other_bright)
    image *= (1 - 0.62 * dark)[..., None]
    rng = np.random.default_rng(seed + 4)
    for count, low, high, size in ((6500, 0.12, 0.5, 0), (420, 0.6, 1.0, 0), (45, 0.8, 1.1, 1)):
        for y, x, level, tint in zip(rng.integers(8, shape[0] - 8, count), rng.integers(0, shape[1], count),
                                     rng.uniform(low, high, count), rng.integers(0, 3, count)):
            colour = np.array([[1, 1, 1], [0.7, 0.85, 1], [1, 0.8, 0.95]][tint]) * level
            image[y, x] += colour
            for reach in range(1, size + 1):
                for dy, dx in ((0, reach), (0, -reach), (reach, 0), (-reach, 0)):
                    image[y + dy, (x + dx) % shape[1]] += colour * 0.4 / reach
    save(f"Sky{number}.png", image)


def fire():
    """An explosion as 16 frames in a 4 x 4 grid. Frame order is left to right, then down."""
    cell = 256
    sheet = np.zeros((cell * 4, cell * 4, 3))
    axis = (np.arange(cell) + 0.5) / cell * 2 - 1
    x, y = np.meshgrid(axis, axis)
    radius, angle = np.hypot(x, y), np.arctan2(y, x)
    lumps, detail = noise((cell, cell), 1.7, 21), noise((cell, cell), 1.2, 22)
    spokes = noise((4, 512), 0.5, 23)[0]
    ray = spokes[((angle / (2 * np.pi) + 0.5) * 511).astype(int)]
    for frame in range(16):
        t = (frame + 0.5) / 16
        size = 0.30 + 0.52 * t ** 0.45
        body = 1 - smooth(size * 0.35, size, radius + (lumps - 0.5) * 0.55 * (0.4 + t) + (detail - 0.5) * 0.2)
        heat = np.clip(body * (1.5 - 1.55 * t) + (detail - 0.55) * 0.9 * t * body, 0, 1.4)
        flash = np.exp(-(radius / 0.20) ** 2) * max(0, 1 - t * 2.6) * 1.6
        streak = np.exp(-((radius - 0.2 - t * 0.75) / 0.13) ** 2) * smooth(0.72, 0.95, ray) * max(0, 1 - t * 1.25)
        colour = np.stack([heat * 1.35 + streak + flash, heat ** 1.7 * 0.78 + streak * 0.62 + flash * 0.95,
                           heat ** 3.4 * 0.5 + streak * 0.25 + flash * 0.8], -1)
        colour *= (1 - smooth(0.86, 0.98, radius))[..., None]
        row, column = divmod(frame, 4)
        sheet[row * cell:(row + 1) * cell, column * cell:(column + 1) * cell] = colour
    save("Fire.png", sheet)


def flare():
    axis = (np.arange(256) + 0.5) / 128 - 1
    x, y = np.meshgrid(axis, axis)
    radius = np.hypot(x, y)
    glow = np.exp(-(radius / 0.10) ** 2) + 0.42 * np.exp(-(radius / 0.30) ** 2)
    glow += 0.55 * np.exp(-np.abs(y) / 0.012) * np.exp(-np.abs(x) / 0.26) + 0.3 * np.exp(-np.abs(x) / 0.012) * np.exp(-np.abs(y) / 0.18)
    save("Flare.png", np.repeat((glow * (1 - smooth(0.7, 1, radius)))[..., None], 3, -1))


def energy():
    """Lightning veins for shield bubbles."""
    size = (512, 512)
    vein = np.zeros(size)
    for seed, width in ((31, 0.030), (32, 0.018)):
        vein = np.maximum(vein, np.exp(-np.abs(noise(size, 1.8, seed) - 0.5) / width))
    save("Energy.png", np.repeat((vein * (0.35 + 0.65 * noise(size, 1.6, 33)))[..., None], 3, -1))


def land():
    """Weathered rock and dust for the ground. Middle grey is neutral."""
    size = (1024, 1024)
    dust, grain = noise(size, 1.5, 41), noise(size, 0.7, 42)
    ledges = np.abs(noise(size, 2.0, 43) * 9 % 1 - 0.5) * 2  # Thin layers of rock, as in a canyon wall.
    cracks = np.exp(-np.abs(noise(size, 1.45, 44) - 0.5) / 0.012)
    shade = 0.5 + (dust - 0.5) * 0.38 + (grain - 0.5) * 0.30 + (ledges - 0.5) * 0.13 - cracks * 0.16
    save("Land.png", np.repeat(shade[..., None], 3, -1))


def hull():
    panels("Hull", 4, 1024, 74, (0.35, 0.9, 1.0), 0.0)


def alien():
    armour("Alien", 11, 1024, 130, (1.0, 0.42, 0.12))


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    jobs = {job.__name__: job for job in (hull, alien, earth, fire, flare, energy, land, red, teal)}
    jobs.update({f"sky{number}": partial(sky, number) for number in SKIES})
    chosen = [jobs[name] for name in sys.argv[1:]] or list(jobs.values())
    with ProcessPoolExecutor() as pool:
        for done in [pool.submit(job) for job in chosen]:
            done.result()
