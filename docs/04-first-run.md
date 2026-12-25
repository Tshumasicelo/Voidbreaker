# Opening the game for the first time

Mission 1 is written but **has not been compiled in Unreal yet**. Expect the first build to need a few fixes.

## You need

- A Windows PC with Unreal Engine 5.8
- Visual Studio 2022 with the "Game development with C++" workload
- This repository, on the `claude/sweet-darwin-92ua9y` branch

## Steps

1. Open `Voidbreaker.uproject`.
2. Unreal says that the `Voidbreaker` module is missing and offers to rebuild it. Choose **Yes**. The first build takes several minutes.
3. Press **Play**. The game starts on its own. There is no level to open.

If the build fails, Unreal only shows a short message. To see the errors, right-click `Voidbreaker.uproject`, choose **Generate Visual Studio project files**, open the `.sln` file and build from there.

**Faster:** open Claude Code in the project folder on the PC. It can run the build, read the errors and fix them directly.

## Controls

| Action | Phone | Keyboard |
|---|---|---|
| Move | Left stick | WASD or arrows |
| Fire | Hold FIRE | Hold Space |
| Missile | MISSILE | E |
| Shield | SHIELD | Q |
| Barrage, when charged | BARRAGE | F |
| Next line | Tap | Space or Enter |
| Pause | PAUSE | P |

## Check on the first run

| Check | If it is wrong |
|---|---|
| Ships are coloured, not grey | `BasicShapeMaterial` may not have a `Color` setting in this engine version |
| Brightness looks right | Change `LightIntensity` in `VBWorldView.h` |
| Models are solid, not inside out | Triangle direction in `VBMeshes.cpp` |
| The whole field fits, with the ship near the bottom | `UpdateCamera` in `VBWorldView.cpp` |
| Text and buttons are a good size | Sizes in `VBHudWidget.cpp` |
| On a phone: moving and firing work together | `SVBTouchArea` in `VBHudWidget.cpp` |

## Not in this version

- Missions 2 to 6
- Hangar, purchases, upgrades and saving, so points are shown but not kept
- Sound and music
- Character portraits and the opening cinematic
- Final ship models. These are generated stand-ins based on the hangar art
