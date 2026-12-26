#!/usr/bin/env python3
"""Copies the art into the phone app, at sizes a phone needs. Needs Pillow."""
import sys
from pathlib import Path

from PIL import Image

ART = Path(__file__).resolve().parent.parent / "Content" / "Art"
OUT = Path(sys.argv[1]) / "Art"

# Pictures without see-through parts become JPEG, which is far smaller.
for path in sorted(ART.glob("*.png")):
    image = Image.open(path).convert("RGB")
    if path.stem.startswith(("Sky", "Earth", "Planet")):
        image = image.resize((2048, 1024), Image.LANCZOS)
    elif max(image.size) > 1024:
        image.thumbnail((1024, 1024), Image.LANCZOS)
    if path.stem.endswith("_Normal"):
        image.save(OUT / (path.stem + ".jpg"), quality=93, subsampling=0)
    else:
        image.save(OUT / (path.stem + ".jpg"), quality=88)
for folder in ("UI", "People"):
    for path in sorted((ART / folder).iterdir()):
        if path.suffix == ".jpg":
            image = Image.open(path)
            image.thumbnail((1920, 1920), Image.LANCZOS)
            image.save(OUT / folder / path.name, quality=88)
        elif path.suffix == ".png":
            image = Image.open(path)
            if max(image.size) > 512 and path.stem not in ("Logo", "BannerWon", "BannerLost"):
                image.thumbnail((512, 512), Image.LANCZOS)
            image.save(OUT / folder / path.name, optimize=True)
