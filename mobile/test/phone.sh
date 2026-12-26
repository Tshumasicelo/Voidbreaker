#!/usr/bin/env bash
# Installs the app on a connected phone or a virtual one, plays into the first fight in Normal and in Ultra, and fails if that does not work.
set -uo pipefail
out=mobile/test/phone; mkdir -p "$out"
id=com.aspectstudios.voidbreaker.test
log() { adb logcat -d -s VoidBreaker AndroidRuntime ActivityManager:E; }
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
	echo "What Android says:"
	adb logcat -d -b crash | tail -60
	adb logcat -d -b main,system,events | grep -iE "voidbreaker|am_kill|am_proc_died|am_crash|lowmemory|chromium|libc +:|DEBUG +:" | grep -v "ViewRootImpl" | tail -90 | cut -c1-260
	adb shell cat /proc/meminfo | head -3
	echo "The game did not reach the $name. This was on the screen:"
	python3 -c "import base64,io,sys; from PIL import Image; b=io.BytesIO(); Image.open(sys.argv[1]).convert('RGB').resize((800,360)).save(b,'JPEG',quality=50); print('PICTURE '+base64.b64encode(b.getvalue()).decode())" "$out/failed_$name.png"
	exit 1
}
# A virtual phone draws without a graphics chip. A quarter of the dots keeps Android itself from freezing.
if [ "$(adb shell getprop ro.kernel.qemu | tr -d '\r')" = 1 ] || adb devices | grep -q '^emulator-'; then
	adb shell wm size 540x1200; adb shell wm density 210
	# Messages about other apps would cover the buttons. Trouble in the game itself is looked for in the log, below.
	adb shell settings put global hide_error_dialogs 1
	sleep 25   # Android is still busy after starting.
fi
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
# Skip the talk. If Android has just built the screen anew, the game is paused and has to go on first.
skip() { adb shell input tap $((w / 2)) $((h * 319 / 720)); sleep 1; adb shell input tap $((w - h * 88 / 720)) $((h * 45 / 720)); }
reach mission adb shell input tap $((w - h * 150 / 720)) $((h * 654 / 720))   # Play.
sleep 3; snap 3_briefing
reach fight skip
sleep 10; snap 4_fight

# The same again in Ultra. The choice is made in Settings, as a player would.
adb shell am force-stop $id
log > "$out/log_normal.txt"; adb logcat -c
adb shell am start -W -n $id/com.aspectstudios.voidbreaker.MainActivity
reach film true
reach hangar adb shell input keyevent 4
adb shell am start -n $id/com.aspectstudios.voidbreaker.MainActivity
sleep 4
ultra() { adb shell input tap $((w - h * 62 / 720)) $((h * 55 / 720)); sleep 3; adb shell input tap $((h * 411 / 720)) $((h * 527 / 720)); }
reach ultra ultra
reach mission adb shell input tap $((w - h * 150 / 720)) $((h * 654 / 720))
reach fight skip
sleep 15; snap 5_ultra

# A new text size makes Android build the screen anew. The mission has to go on, paused, and not start from the film.
adb shell settings put system font_scale 1.15
reach moved sleep 1
sleep 8; snap 6_moved
log > "$out/log_ultra.txt"
[ "$(grep -c 'ready: film' "$out/log_ultra.txt")" = 1 ] || { echo "The game started again when the screen was built anew"; exit 1; }
adb shell settings put system font_scale 1.0

# Close it and open it again a few times: it has to come up every time.
for turn in 1 2 3; do
	adb shell am force-stop $id; adb logcat -c
	adb shell am start -W -n $id/com.aspectstudios.voidbreaker.MainActivity > /dev/null
	reach film true
	sleep 6
	adb shell pidof $id > /dev/null || { echo "The game closed by itself after opening it again ($turn)"; adb logcat -d -b crash | tail -60; exit 1; }
	echo "opened again: $turn"
done
{ cat "$out/log_normal.txt" "$out/log_ultra.txt"; log; } > "$out/log.txt"; tail -30 "$out/log.txt"
if grep -qE "FATAL|COULD NOT START|Uncaught|stopped by the phone" "$out/log.txt"; then echo "The game had an error"; exit 1; fi
if grep -E "ANR in $id|Process $id .*has died" "$out"/log_*.txt; then echo "The game froze or was closed"; exit 1; fi
echo "The game ran on the virtual phone"
