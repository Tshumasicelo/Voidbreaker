#!/usr/bin/env python3
"""Turns pictures of the boss models into comic-style portraits for the dialogue screens.

Run: python3 tools/make_portraits.py FOLDER   where FOLDER holds one picture per name below (needs Pillow and numpy).
The pictures are not in the repository. Each needs a transparent background.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

OUT = Path(__file__).resolve().parent.parent / "Content" / "Art" / "UI"
# The backdrop colours behind each speaker, from top to bottom.
SPEAKERS = {
    "Varkon": ("#3a1f66", "#c060d8"), "Drakthul": ("#4a0a10", "#f0503a"), "Nyxara": ("#241a66", "#5cc0ff"), "Kraevon": ("#23262e", "#f0903a"),
    "Zerath": ("#08281f", "#3fe0a0"), "Xerathion": ("#141020", "#c8b8ff"), "FoundryColossus": ("#2a2a30", "#e8a83a"), "MawHerald": ("#0c2a26", "#5cf0b0"),
    "EchoShade": ("#24104a", "#a060ff"), "HollowCaptain": ("#1a0a0e", "#e03a4a"),
}


def colour(text):
    return np.array([int(text[i:i + 2], 16) for i in (1, 3, 5)]) / 255


def portrait(path, top, bottom, tint=None):
    size = 512
    image = Image.open(path).convert("RGBA")
    side = min(image.size)
    left, upper = (image.width - side) // 2, (image.height - side) // 2
    image = image.crop((left, upper, left + side, upper + side)).resize((size, size), Image.LANCZOS)
    shape = np.asarray(image, float)[..., 3] / 255
    pixels = np.asarray(image, float)[..., :3] / 255
    light = pixels @ np.array([0.3, 0.59, 0.11])
    if tint is not None:
        pixels = light[..., None] ** 0.8 * colour(tint) * 1.7

    # Flat steps of light, as in inked comics.
    steps = np.floor(np.clip(light * 1.25, 0, 0.999) * 5) / 4
    flat = pixels / np.maximum(light, 0.04)[..., None] * (steps * 0.92 + 0.06)[..., None]
    flat = np.clip(flat * 0.85 + flat.mean(-1, keepdims=True) * 0.15, 0, 1)

    # Backdrop: a gradient with halftone dots that grow toward the bottom.
    y, x = np.mgrid[0:size, 0:size]
    down = (y / size)[..., None]
    back = colour(top) * (1 - down) + colour(bottom) * down
    cell = 11
    dots = np.hypot((x + (y // cell % 2) * cell / 2) % cell - cell / 2, y % cell - cell / 2) < 1.2 + 3.0 * (y / size)
    back = back * (1 - 0.30 * dots[..., None])
    out = back * (1 - shape[..., None]) + flat * shape[..., None]

    # Ink lines around the shape and along strong edges.
    soft = np.asarray(Image.fromarray((np.clip(steps, 0, 1) * 255).astype("uint8")).filter(ImageFilter.GaussianBlur(1)), float) / 255
    edges = np.hypot(np.gradient(soft, axis=0), np.gradient(soft, axis=1)) * shape
    rim = np.hypot(np.gradient(shape, axis=0), np.gradient(shape, axis=1))
    ink = np.clip(edges * 3.2 + rim * 6, 0, 1)
    out = out * (1 - 0.92 * ink[..., None])
    return Image.fromarray((np.clip(out, 0, 1) * 255).astype("uint8"))


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    for name, (top, bottom) in SPEAKERS.items():
        source = folder / f"{name}.png"
        if source.exists():
            tint = {"EchoShade": "#b080ff", "HollowCaptain": "#ff5060"}.get(name)
            portrait(source, top, bottom, tint).save(OUT / f"Portrait_{name}.png", optimize=True)
            print(name)
