#!/usr/bin/env python3
"""Prepares the owner's logo picture for the game. Needs numpy and Pillow.

Run: python3 tools/make_logo.py picture.jpg

    Content/Art/UI/Logo.png            the whole logo on a clear background, for the hangar and the corner of the screen
    Content/Art/UI/LogoScene.jpg       the whole picture, fading to black at its sides, for the opening film
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ART = Path(__file__).resolve().parent.parent / "Content" / "Art"


def smooth(low, high, value):
    t = np.clip((value - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


def grow(mask, size):
    return np.asarray(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(size)), float) / 255


def shrink(mask, size):
    return np.asarray(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MinFilter(size)), float) / 255


def save(picture, alpha, box, size, name):
    out = Image.fromarray((np.clip(np.dstack([picture, alpha]), 0, 1) * 255 + 0.5).astype(np.uint8)).crop(box)
    out.resize(size, Image.LANCZOS).save(ART / "UI" / name, optimize=True)


def main():
    picture = np.asarray(Image.open(sys.argv[1]).convert("RGB").resize((2000, 1125), Image.LANCZOS), float) / 255
    bright, dull = picture.max(-1), picture.min(-1)
    y, x = np.mgrid[0:1125, 0:2000]

    # Light becomes see-through in step with how dim it is, and the dark sky disappears.
    light = smooth(0.10, 0.34, bright) * np.clip(bright * 1.15, 0, 1)
    colour = picture / np.maximum(bright, 0.02)[..., None] * np.clip(bright / np.maximum(light, 0.02), 0, 1)[..., None]
    # Metal letters stay solid. They are grey: bright, with little difference between their colours.
    band = (y > 488) & (y < 640) & (x > 222) & (x < 1776)
    metal = band & (bright > 0.27) & (bright - dull < 0.30 * bright + 0.05)
    solid = shrink(grow(metal.astype(float), 7), 5) * band
    solid = np.asarray(Image.fromarray((solid * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8)), float) / 255
    alpha = np.maximum(light, solid)
    colour = colour * (1 - solid[..., None]) + picture * solid[..., None]
    # Fade the rays out before the edge of the cut picture.
    edge = smooth(0, 90, x - 190) * smooth(0, 90, 1810 - x) * smooth(0, 70, y - 215) * smooth(0, 70, 910 - y)
    edge = np.maximum(edge, solid)
    save(colour, alpha * edge, (190, 215, 1810, 910), (1080, 463), "Logo.png")

    side = smooth(0, 260, x) * smooth(0, 260, 1999 - x) * smooth(0, 70, y) * smooth(0, 70, 1124 - y)
    scene = np.clip((picture - 0.03) * 1.03, 0, 1) * side[..., None]
    Image.fromarray((scene * 255 + 0.5).astype(np.uint8)).save(ART / "UI" / "LogoScene.jpg", quality=92)


if __name__ == "__main__":
    main()
