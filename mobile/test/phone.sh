#!/usr/bin/env bash
# Installs the app on a connected phone or a virtual one, plays into the first fight, and fails if that does not work.
set -uo pipefail
out=mobile/test/phone; mkdir -p "$out"
id=com.aspectstudios.voidbreaker.test
log() { adb logcat -d -s VoidBreaker AndroidRuntime; }
snap() { adb exec-out screencap -p > "$out/$1.png"; }
# reach <name> <command>: repeats the command until the game says that it is there. A virtual phone is slow.
reach() {
	local name=$1; shift
	for _ in $(seq 25); do
		log | grep -q "ready: $name" && return 0
		"$@"
		for _ in 1 2 3; do sleep 2; log | grep -q "ready: $name" && return 0; done
	done
	snap "failed_$name"; log | tail -40
	echo "The game did not reach the $name. This was on the screen:"
	python3 -c "import base64,io,sys; from PIL import Image; b=io.BytesIO(); Image.open(sys.argv[1]).convert('RGB').resize((800,360)).save(b,'JPEG',quality=50); print('PICTURE '+base64.b64encode(b.getvalue()).decode())" "$out/failed_$name.png"
	exit 1
}
adb install -r mobile/VoidBreaker.apk || exit 1
adb shell settings put secure immersive_mode_confirmations confirmed   # Android's note about full screen covers the buttons.
adb logcat -c
adb shell am start -W -n $id/com.aspectstudios.voidbreaker.MainActivity
reach film true
sleep 5; snap 1_intro
reach hangar adb shell input keyevent 4                                 # Back skips the film.
adb shell am start -n $id/com.aspectstudios.voidbreaker.MainActivity    # In case one Back was too many.
sleep 4; snap 2_hangar
size=$(adb shell wm size | tr -d '\r' | sed 's/.*: //' | tail -1); w=${size%x*}; h=${size#*x}; [ "$w" -lt "$h" ] && { t=$w; w=$h; h=$t; }
echo "screen $w x $h"
reach mission adb shell input tap $((w - h * 150 / 720)) $((h * 654 / 720))   # Play.
sleep 3; snap 3_briefing
reach fight adb shell input tap $((w - h * 88 / 720)) $((h * 45 / 720))       # Skip the talk.
sleep 10; snap 4_fight
log > "$out/log.txt"; tail -20 "$out/log.txt"
if grep -qE "FATAL|COULD NOT START|Uncaught|stopped by the phone" "$out/log.txt"; then echo "The game had an error"; exit 1; fi
echo "The game ran on the virtual phone"
