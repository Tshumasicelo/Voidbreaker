#!/usr/bin/env python3
"""Makes the Android app icon and the picture shown while the game starts. Needs numpy and Pillow.

Run: python3 tools/make_app_art.py ship.png

ship.png is a view of the Vanguard on a clear background. The ring and its light are taken from the logo.
Output goes to Build/Android/res, where Unreal's Android packaging looks for it.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
RES = ROOT / "Build" / "Android" / "res"


def ring(size):
    """The logo's ring, made whole again: its colours along one clean spoke, swept all the way round."""
    scene = np.asarray(Image.open(ROOT / "Content" / "Art" / "UI" / "LogoScene.jpg").convert("RGB"), float) / 255
    angles = np.radians(np.linspace(238, 262, 60))  # A stretch at the top left with no lightning in front.
    reach = np.arange(0, 420)
    spoke = np.median([scene[np.clip((562 + reach * np.sin(a)).astype(int), 0, 1124), (1000 + reach * np.cos(a)).astype(int)] for a in angles], 0)
    y, x = np.mgrid[0:size, 0:size]
    distance = np.hypot(x - size / 2 + 0.5, y - size / 2 + 0.5) / (size / 2) * 372
    return np.stack([np.interp(distance, reach, spoke[:, c]) for c in range(3)], -1), distance / 372, x / size - 0.5, y / size - 0.5


def icon(ship):
    size = 1024
    circle, out, x, y = ring(size)
    space = np.array([0.02, 0.05, 0.13]) * (1.5 - out)[..., None] + np.array([0.16, 0.10, 0.36]) * np.exp(-((x + 0.1) ** 2 + (y - 0.15) ** 2) / 0.07)[..., None] * 0.7
    # The streak of light that cuts the ring.
    along, across = (x - y) / np.sqrt(2), (x + y) / np.sqrt(2)
    width = 0.030 * np.clip(1 - np.abs(along) / 0.68, 0, 1)
    streak = np.exp(-(across / (width + 0.002)) ** 2)[..., None] * np.array([0.80, 0.95, 1.0]) + np.exp(-(across / (width * 3.4 + 0.004)) ** 2)[..., None] * np.array([0.10, 0.35, 0.95]) * 0.8
    picture = np.clip(1 - (1 - space) * (1 - circle * 1.15) * (1 - np.clip(streak, 0, 1)), 0, 1)
    base = Image.fromarray((picture * 255).astype(np.uint8)).convert("RGBA")
    ship = ship.crop(ship.getchannel("A").getbbox())
    scale = 800 / max(ship.size)
    ship = ship.resize((round(ship.width * scale), round(ship.height * scale)), Image.LANCZOS)
    at = ((size - ship.width) // 2, (size - ship.height) // 2 + 20)
    shade = Image.new("RGBA", ship.size, (2, 6, 20, 255))
    shade.putalpha(ship.getchannel("A").point(lambda v: int(v * 0.85)))
    dark = Image.new("RGBA", base.size)
    dark.paste(shade, (at[0], at[1] + 10))
    base.alpha_composite(dark.filter(ImageFilter.GaussianBlur(22)))
    base.alpha_composite(ship, at)
    return base.convert("RGB")


def main():
    picture = icon(Image.open(sys.argv[1]).convert("RGBA"))
    for folder, size in (("drawable", 192), ("drawable-ldpi", 36), ("drawable-mdpi", 48), ("drawable-hdpi", 72), ("drawable-xhdpi", 96), ("drawable-xxhdpi", 144), ("drawable-xxxhdpi", 192)):
        (RES / folder).mkdir(parents=True, exist_ok=True)
        picture.resize((size, size), Image.LANCZOS).save(RES / folder / "icon.png", optimize=True)
    # The phone app in mobile/. Newer phones cut the icon into a circle or a rounded square, so the picture sits inside a wider field.
    app = ROOT / "mobile" / "android" / "app" / "src" / "main" / "res"
    wide = Image.new("RGB", (432, 432), picture.resize((1, 1)).getpixel((0, 0)))
    wide.paste(picture.resize((316, 316), Image.LANCZOS), (58, 58))
    for folder, image in (("mipmap-xxxhdpi", picture.resize((192, 192), Image.LANCZOS)), ("drawable-xxxhdpi", wide)):
        (app / folder).mkdir(parents=True, exist_ok=True)
        image.save(app / folder / ("icon.png" if folder.startswith("mipmap") else "icon_wide.png"), optimize=True)
    scene = Image.open(ROOT / "Content" / "Art" / "UI" / "LogoScene.jpg").convert("RGB")
    scene.resize((1280, 720), Image.LANCZOS).save(RES / "drawable" / "splashscreen_landscape.png", optimize=True)
    tall = Image.new("RGB", (720, 1280))
    tall.paste(scene.resize((720, 405), Image.LANCZOS), (0, 437))
    tall.save(RES / "drawable" / "splashscreen_portrait.png", optimize=True)


if __name__ == "__main__":
    main()
