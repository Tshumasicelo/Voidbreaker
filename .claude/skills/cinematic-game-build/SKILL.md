---
name: cinematic-game-build
description: Build or upgrade a game so it looks cinematic, plays fairly and is honestly tested. Turns vague asks ("make it cinematic", "make it look like this picture", "it looks flat/2D/boring") into named techniques with working recipes - god rays, eroded mountains, lit rooms behind windows, shockwaves, barrel rolls, haze - and gives the full build loop - separate tested rules, preview, look at real frames, fix, balance with bot players, sound, then PC and Android. Use it whenever the user starts a game, asks for better graphics, effects, terrain, bosses, levels, camera feel, difficulty or an opening film, shares reference images or a reel to copy the feel of, or wants a game on their phone, in Unreal, three.js or any other engine, even if they never say "cinematic". Not for editing videos or for websites.
---

# Cinematic game build

"Make it cinematic" gives nobody anything to build. A named technique does. This skill turns a feeling into named techniques, builds them, and checks them by looking at real frames.

## 1. Find out what "good" means here

- Look at every reference the user gives and write down what is actually in it: camera height and distance, where the light comes from, how big the player is on screen, colours, what moves. The camera is the most common miss. A near top-down camera makes finished 3D models look like a 2D game.
- Ask only what the user alone can decide (engine, target device, whose faces may be used). Decide the rest and say what you decided.
- If the user keeps a design brief or an older version of the game, read all of it and list its conflicts with the pictures before building.
- Real people's faces: use only the pictures the user supplied, cropped. Do not redraw or alter them.

## 2. Separate the rules from the picture

Put movement, damage, enemies, waves, scoring and saving in plain code with no engine calls, stepped at a fixed 60 times a second, with all numbers and text in data files. Let the engine layer read that state and draw it.

This pays off three ways: the rules can be tested in seconds without opening an engine, the game runs at the same speed on a 60 Hz and a 120 Hz phone, and a preview can replay the same rules in a browser.

## 3. Pick techniques by name

Read `references/techniques.md`. It maps feelings ("epic", "fast", "alive", "huge") to techniques, each with a recipe, the mistakes to avoid and the cost on a phone. Shader code for the harder ones is in `references/shaders.md`.

Choose three to five that suit the game, and give each one place to shine. The same effect everywhere stops being special. Adapt the idea to the setting: a vapour cone needs air, so in space it becomes an energy shockwave.

Say so when a technique does not fit, and say what you would do in its place.

## 4. Build, look, fix

Effects are judged by eye, so look at frames. Code that compiles tells you nothing about a washed-out screen.

1. Make the game drawable at any moment: expose `window.ready` and `window.frame(n)` in a browser build, or take screenshots in the engine.
2. Capture moments that matter: a busy wave, a boss, each new effect at its strongest, and a special move step by step. `scripts/capture.js` does this for a browser build.
3. Put them on one sheet with `scripts/contact_sheet.py`. It also warns about frames that are blown out or nearly black.
4. Look at the sheet and ask, for each frame:
   - Can I find the player, the enemies and the danger within a second? Backgrounds must stay darker and duller than anything that can hurt.
   - Is anything washed out? Bright things add up. Three beams at once can turn the whole screen white even if one looks fine.
   - Does the effect do what its name says? A "barrel roll" that only leans is a bug that no test will report.
   - Does each level look different from the others in one glance?
   - Does interface text cover anything important?
5. Fix, capture again, compare.

If the real engine is not available, a browser preview made from the same rules and models is still worth having. Label it as a preview, in the picture itself, so nobody mistakes it for the finished game.

## 5. Make it fair

Read `references/balance-and-tests.md`. In short: write a bot that plays like a person (sees with a delay, dodges, buys upgrades), let a careful one and a casual one play the whole game many times, and look at tries per level. A level that takes twice as many tries as its neighbours is a wall where people quit. Every new ability, such as a dodge, changes the balance, so run the bots again after adding one.

## 6. Sound, opening and finish

Read `references/film-and-sound.md` before making music, effects or an opening film, or when the user shares a clip or a song to follow.

- Give each area its own music and each important event its own sound. Limit how often the same sound can repeat, and vary its pitch slightly. Provide separate switches for music and effects.
- An opening film should be skippable: after a few seconds the first time, at once after that. Keep its timing in one table that both picture and sound read.
- Every button must do something. Every special move needs its name and effect explained where the player chooses it.

## 7. Put it on the PC and the phone

For Unreal and Android read `references/unreal-android.md`: first build, common failures, phone setup and APK.

Test on a real phone before adding more effects. Try the build that already exists first, so a new problem can be traced to a new change.

## 8. Report honestly

Say separately what was tested, what was only checked by reading, and what has never been run. "Written but not yet built in the engine" is useful to the user. "Done" would cost them an evening. Do not claim how something sounds or feels if you could not hear or play it. Ask the user to judge that part.
