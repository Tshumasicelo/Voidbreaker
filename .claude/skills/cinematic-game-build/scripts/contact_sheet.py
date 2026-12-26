#!/usr/bin/env python3
"""Puts screenshots on one sheet, and warns about frames that are blown out or nearly black. Needs Pillow and numpy.

python3 contact_sheet.py sheet.png shot1.png shot2.png ... [--columns 3] [--width 520]
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sheet")
    parser.add_argument("shots", nargs="+")
    parser.add_argument("--columns", type=int, default=3)
    parser.add_argument("--width", type=int, default=520, help="width of each picture on the sheet")
    a = parser.parse_args()

    tiles = []
    for path in a.shots:
        image = Image.open(path).convert("RGB")
        values = np.asarray(image, float) / 255
        light = values @ [0.2126, 0.7152, 0.0722]
        # A wash is bright in every channel, or one bright haze over most of the frame.
        blown, dark = (values.min(-1) > 0.92).mean(), (light < 0.02).mean()
        warnings = [text for text, bad in (("BLOWN OUT", blown > 0.06 or light.mean() > 0.6), ("NEARLY BLACK", dark > 0.9)) if bad]
        print(f"{Path(path).name}: average light {light.mean():.2f}, pure white {blown:.1%}, black {dark:.1%} {' '.join(warnings)}")
        tile = image.resize((a.width, round(image.height * a.width / image.width)), Image.LANCZOS)
        draw = ImageDraw.Draw(tile)
        draw.rectangle((0, 0, 8 + 7 * len(Path(path).stem + " ".join(warnings)), 16), fill=(170, 20, 20) if warnings else (0, 0, 0))
        draw.text((4, 3), f"{Path(path).stem} {' '.join(warnings)}", fill=(255, 255, 255))
        tiles.append(tile)

    height = max(tile.height for tile in tiles)
    rows = -(-len(tiles) // a.columns)
    sheet = Image.new("RGB", (a.columns * (a.width + 4), rows * (height + 4)))
    for i, tile in enumerate(tiles):
        sheet.paste(tile, (i % a.columns * (a.width + 4), i // a.columns * (height + 4)))
    sheet.save(a.sheet)
    print("wrote", a.sheet)


if __name__ == "__main__":
    main()
