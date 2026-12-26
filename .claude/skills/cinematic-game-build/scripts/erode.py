#!/usr/bin/env python3
"""Makes land carved by simulated rain (hydraulic erosion). Needs numpy and Pillow.

python3 erode.py out/canyon --valley --obj
    out/canyon.png   16-bit height map
    out/canyon.obj   mesh, X along the flight, Y across, Z up (with --obj)

The land repeats along X without a seam, so copies can be placed end to end.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def corner_noise(rng, cells, rows, shape):
    """Smooth noise. Its first axis repeats after `cells` steps."""
    grid = rng.random((cells, rows + 2))
    x = np.arange(shape[0]) / shape[0] * cells
    y = np.arange(shape[1]) / max(1, shape[1] - 1) * rows
    i, j = x.astype(int), y.astype(int)
    u, v = (x - i)[:, None], (y - j)[None, :]
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    at = lambda a, b: grid[np.ix_((i + a) % cells, j + b)]
    return (at(0, 0) * (1 - u) + at(1, 0) * u) * (1 - v) + (at(0, 1) * (1 - u) + at(1, 1) * u) * v


def first_shape(along, across, valley, seed):
    rng = np.random.default_rng(seed)
    land, total = np.zeros((along, across)), 0.0
    for octave in range(5):
        cells = 3 << octave
        size = 0.5 ** octave
        land += (1 - np.abs(2 * corner_noise(rng, cells, max(1, round(cells * across / along)), land.shape) - 1)) * size
        total += size
    land = (land / total) ** 1.7
    if valley:
        side = np.linspace(-1, 1, across)[None, :]
        bend = 0.07 * np.sin(np.arange(along) / along * 2 * np.pi)[:, None]
        wall = np.clip((np.abs(side - bend) - 0.1) / 0.42, 0, 1)
        rise = wall * wall * (3 - 2 * wall)
        land = 0.13 * land + rise * (0.16 + 0.95 * land)
    return land


def rain(land, drops, seed, steps=40, batch=1000):
    along, across = land.shape
    rng = np.random.default_rng(seed + 1)

    def corners(x, y):
        i, j = np.floor(x).astype(int), np.floor(y).astype(int)
        u, v = x - i, y - j
        return i % along, (i + 1) % along, j, j + 1, u, v

    def look(x, y):
        i0, i1, j0, j1, u, v = corners(x, y)
        a, b, c, d = land[i0, j0], land[i1, j0], land[i0, j1], land[i1, j1]
        return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v, (b - a) * (1 - v) + (d - c) * v, (c - a) * (1 - u) + (d - b) * u

    def add(x, y, amount):
        i0, i1, j0, j1, u, v = corners(x, np.clip(y, 0, across - 1.001))
        for i, j, share in ((i0, j0, (1 - u) * (1 - v)), (i1, j0, u * (1 - v)), (i0, j1, (1 - u) * v), (i1, j1, u * v)):
            np.add.at(land, (i, j), amount * share)

    for start in range(0, drops, batch):
        n = min(batch, drops - start)
        x, y = rng.random(n) * along, 1 + rng.random(n) * (across - 3)
        dx, dy, speed, water, soil = np.zeros(n), np.zeros(n), np.ones(n), np.ones(n), np.zeros(n)
        for _ in range(steps):
            height, gx, gy = look(x, y)
            dx, dy = dx * 0.1 - gx * 0.9, dy * 0.1 - gy * 0.9
            length = np.hypot(dx, dy)
            nx, ny = x + dx / np.maximum(length, 1e-9), y + dy / np.maximum(length, 1e-9)
            keep = (length > 1e-7) & (ny > 1) & (ny < across - 2)
            if not keep.any():
                break
            x, y, nx, ny, dx, dy, length, height, speed, water, soil = (a[keep] for a in (x, y, nx, ny, dx, dy, length, height, speed, water, soil))
            dx, dy = dx / length, dy / length
            fall = look(nx, ny)[0] - height  # Negative when running downhill.
            room = np.maximum(-fall, 0.002) * speed * water * 5
            drop = np.where(fall > 0, np.minimum(fall, soil), np.maximum(0, soil - room) * 0.3)
            bite = np.where((fall <= 0) & (soil <= room), np.minimum((room - soil) * 0.3, -fall), 0)
            add(x, y, drop - bite * 0.5)
            add(x - dy, y + dx, -bite * 0.25)  # Spread the bite, so water cuts gullies and not needles.
            add(x + dy, y - dx, -bite * 0.25)
            soil = soil - drop + bite
            speed = np.sqrt(np.maximum(0, speed * speed - fall * 4))
            water = water * 0.985
            x, y = nx, ny
    return land


def write_obj(path, land, length, width, height, every):
    along, across = land.shape
    rows, columns = list(range(0, along, every)) + [along], list(range(0, across, every))
    with open(path, "w") as out:
        for x in rows:
            for y in columns:
                out.write(f"v {(x / along - 0.5) * length:.3f} {(y / (across - 1) - 0.5) * width:.3f} {land[x % along, y] * height:.3f}\n")
                out.write(f"vt {x / along:.4f} {y / (across - 1):.4f}\n")
        n = len(columns)
        for i in range(len(rows) - 1):
            for j in range(n - 1):
                a, b, c, d = i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j + 2, i * n + j + 2
                out.write(f"f {a}/{a} {b}/{b} {c}/{c}\nf {a}/{a} {c}/{c} {d}/{d}\n")
    return (len(rows) - 1) * (n - 1) * 2


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("out", help="path without an extension")
    parser.add_argument("--along", type=int, default=144, help="points along the flight")
    parser.add_argument("--across", type=int, default=177, help="points from side to side")
    parser.add_argument("--drops", type=int, default=26000)
    parser.add_argument("--seed", type=int, default=7)
    parser.add_argument("--valley", action="store_true", help="keep a clear, winding valley in the middle")
    parser.add_argument("--obj", action="store_true", help="also write a mesh")
    parser.add_argument("--length", type=float, default=1920)
    parser.add_argument("--width", type=float, default=6000)
    parser.add_argument("--height", type=float, default=640)
    parser.add_argument("--every", type=int, default=2, help="use every Nth point in the mesh")
    a = parser.parse_args()
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)

    before = first_shape(a.along, a.across, a.valley, a.seed)
    land = rain(before.copy(), a.drops, a.seed)
    print(f"moved by the rain: {np.abs(land - before).mean():.4f} on average, heights {land.min():.3f} to {land.max():.3f}")
    scaled = (land - land.min()) / (land.max() - land.min())
    Image.fromarray((scaled * 65535).astype(np.uint16)).save(a.out + ".png")
    print("wrote", a.out + ".png")
    if a.obj:
        print("wrote", a.out + ".obj,", write_obj(a.out + ".obj", land, a.length, a.width, a.height, a.every), "triangles")


if __name__ == "__main__":
    main()
