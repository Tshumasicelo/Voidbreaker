#!/usr/bin/env bash
# Installs the app on a connected phone or a virtual one, starts it, and fails if the game does not come up.
set -uo pipefail
out=mobile/test/phone; mkdir -p "$out"
id=com.aspectstudios.voidbreaker.test
adb install -r mobile/VoidBreaker.apk || exit 1
adb logcat -c
adb shell am start -W -n $id/com.aspectstudios.voidbreaker.MainActivity
snap() { adb exec-out screencap -p > "$out/$1.png"; }
tap() { adb shell input tap "$1" "$2"; }
for i in $(seq 40); do sleep 3; adb logcat -d -s VoidBreaker | grep -q "ready: film" && break; done
sleep 6; snap 1_intro
# Back skips the film, once it has run for three seconds. A virtual phone is slow, so try again until it works.
for i in $(seq 50); do adb logcat -d -s VoidBreaker | grep -q "ready: hangar" && break; adb shell input keyevent 4; sleep 4; done
adb shell am start -n $id/com.aspectstudios.voidbreaker.MainActivity
sleep 4; snap 2_hangar
size=$(adb shell wm size | tr -d '\r' | sed 's/.*: //'); w=${size%x*}; h=${size#*x}; [ "$w" -lt "$h" ] && { t=$w; w=$h; h=$t; }
echo "screen $w x $h"
tap $((w - h * 150 / 720)) $((h * 654 / 720))   # Play.
for i in $(seq 40); do sleep 3; adb logcat -d -s VoidBreaker | grep -q "ready: mission" && break; done
sleep 3; snap 3_briefing
tap $((w - h * 88 / 720)) $((h * 45 / 720))     # Skip the talk.
sleep 12; snap 4_fight
adb logcat -d -s VoidBreaker AndroidRuntime | tee "$out/log.txt" | tail -40
if grep -qE "FATAL|COULD NOT START|Uncaught|stopped by the phone" "$out/log.txt"; then echo "The game had an error"; exit 1; fi
grep -q "ready: mission" "$out/log.txt" || { echo "The game did not reach a mission"; exit 1; }
echo "The game ran on the virtual phone"
