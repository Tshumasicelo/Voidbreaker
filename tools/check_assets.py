#!/usr/bin/env python3
"""Checks that every picture, sound, texture and material named in the Unreal code really exists and is loaded.

Run: python3 tools/check_assets.py
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CODE = {path.name: path.read_text(encoding="utf-8") for path in (ROOT / "Source" / "Voidbreaker").glob("*.cpp")}
SCRIPT = (ROOT / "Content" / "Python" / "init_unreal.py").read_text(encoding="utf-8")


def texts(code):
    return set(re.findall(r'TEXT\("([^"\n]*)"\)', code))


def main():
    errors = []
    art = ROOT / "Content" / "Art"
    files = {path.stem for folder in ("UI", "People") for path in (art / folder).iterdir() if path.suffix in (".png", ".jpg")}
    style = CODE["VBStyle.cpp"]
    loaded = texts(style[style.index("void LoadPictures("):style.index("Pictures().Reset()")]) - {"UI", "People"}
    used = set()
    for name, code in CODE.items():
        used |= {text for text in texts(code.replace(style[style.index("void LoadPictures("):style.index("Pictures().Reset()")], "")) if text in files}
        used |= {text for text in texts(code) if re.fullmatch(r"(Icon|Portrait|Banner|Round)\w*", text)}
    errors += [f"picture {name} is loaded but there is no such file" for name in sorted(loaded - files)]
    errors += [f"picture {name} is used but not in LoadPictures" for name in sorted(used - loaded)]

    sounds = {path.stem for path in (ROOT / "Content" / "Audio").glob("*.wav")}
    played = {name for code in CODE.values() for name in re.findall(r'\bPlay\(TEXT\("(\w+)"\)', code)}
    played |= {"Loop_" + name for code in CODE.values() for name in re.findall(r'\bHum\(TEXT\("(\w+)"\)', code)}
    played |= {"Music_" + name for name in ("Opening", "Hangar", "Boss", "FinalBoss", *(f"Region{n}" for n in range(1, 7)))}
    errors += [f"sound {name} is played but there is no such file" for name in sorted(played - sounds)]
    unused = sounds - played - {"Tap", "Buy", "Deny", "Talk"}  # Those four are played through SoundHook.
    errors += [f"sound {name} is never played" for name in sorted(unused)]

    made = set(re.findall(r'"(M_\w+)": build_', SCRIPT))
    wanted = {text for code in CODE.values() for text in texts(code) if text.startswith("M_")}
    errors += [f"material {name} is used but never built" for name in sorted(wanted - made)]
    listed = set(re.findall(r'"(\w+)": \((?:True|False), (?:True|False)\)', SCRIPT)) | {f"Sky{n}" for n in range(1, 7)}
    errors += [f"texture {name} is listed but there is no such file" for name in sorted(listed - {p.stem for p in art.glob("*.png")})]
    errors += [f"texture {p.stem} is never imported" for p in sorted(art.glob("*.png")) if p.stem not in listed]
    fonts = set(re.findall(r'TEXT\("([A-Z]\w+-\w+)"\)', style))
    errors += [f"font {name} is missing" for name in sorted(fonts) if not (art / "Fonts" / (name + ".ttf")).exists()]

    for error in errors:
        print("ERROR:", error)
    print(f"{len(used)} pictures, {len(played)} sounds, {len(wanted)} materials and {len(fonts)} fonts checked" + ("" if errors else ". All are in place"))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
