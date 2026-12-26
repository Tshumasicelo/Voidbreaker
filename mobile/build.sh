#!/usr/bin/env bash
# Builds the phone app's web part into mobile/www. Needs Emscripten, Node, Python with Pillow, and ffmpeg.
set -euo pipefail
cd "$(dirname "$0")"
out=www
rm -rf "$out"; mkdir -p "$out/Data" "$out/Art/UI" "$out/Art/People" "$out/Art/Fonts" "$out/Audio"

# The rules, models and film, from the same C++ as the Unreal project.
em++ -std=c++20 -O2 -fno-exceptions -fno-rtti -Wall -Wextra -Wno-unused-command-line-argument bridge.cpp ../Source/Voidbreaker/Core/*.cpp -o "$out/rules.js" \
	-s MODULARIZE=1 -s EXPORT_NAME=VoidRules -s ENVIRONMENT=web -s ALLOW_MEMORY_GROWTH=1 -s INITIAL_MEMORY=33554432 -s FILESYSTEM=0 \
	-s EXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAPF32,UTF8ToString

# The names of the models, from the same list.
python3 - > src/names.js <<'P'
import re
text = open("../Source/Voidbreaker/Core/VBMeshes.h").read()
body = re.sub(r"//[^\n]*", "", text[text.index("enum class EModel") + 20:])
names = [n.strip() for n in body[:body.index("}")].replace("{", "").split(",") if n.strip()][:-1]
print("// Made by build.sh from VBMeshes.h.\nexport const M = {" + ", ".join(f"{n}: {i}" for i, n in enumerate(names)) + "};")
P
npx esbuild src/main.js --bundle --minify --target=chrome80 --outfile="$out/app.js" --log-level=warning
cp src/index.html src/style.css "$out/"
cp ../Content/Data/*.json "$out/Data/"
cp ../Content/Art/Fonts/*.ttf "$out/Art/Fonts/"
python3 shrink_art.py "$out"

# Music and effects, compressed.
for file in ../Content/Audio/*.wav; do
	name="$(basename "$file" .wav)"
	quality=3; [[ "$name" == Music_* ]] && quality=2
	ffmpeg -v error -y -i "$file" -c:a libvorbis -q:a "$quality" "$out/Audio/$name.ogg" &
	while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n; done
done
wait
du -sh "$out"
