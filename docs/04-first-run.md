# Opening the game for the first time

The hangar and Mission 1 are written but **has not been compiled in Unreal yet**. Expect the first build to need a few fixes.

## You need

- A Windows PC with Unreal Engine 5.8
- Visual Studio 2022 with the "Game development with C++" workload
- This repository, on the `claude/sweet-darwin-92ua9y` branch

## Steps

1. Open `Voidbreaker.uproject`.
2. Unreal says that the `Voidbreaker` module is missing and offers to rebuild it. Choose **Yes**. The first build takes several minutes.
3. Wait for `Void Breaker: textures and materials are ready` in the Output Log (Window > Output Log). The first time, the editor imports the textures and builds the materials, then compiles their shaders.
4. Press **Play**. The game opens in the hangar. There is no level to open.

For Captain Aspect's and Mrs. Michelle's pictures, see `Content/Art/People/README.txt`.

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
| Ships have metal panels, not flat colours | A material failed to build. Look for `Void Breaker` errors in the Output Log, and fix `Content/Python/init_unreal.py` |
| Engines and lasers glow | Bloom settings in `VBWorldView.cpp` |
| Panel lines look pressed in, not raised | Flip the green channel in the two `_Normal` textures |
| Brightness looks right in space and in the hangar | `LightIntensity` and `HangarLightIntensity` in `VBWorldView.h` |
| Panels, icons and fonts appear | Look for import errors in the Output Log, and check that `Content/Generated/UI` exists |
| Buy an upgrade, stop, press Play again: it is still there | `SaveProfile` in `VBGameMode.cpp`. The file is `Saved/SaveGames/Profile.sav` |
| Models are solid, not inside out | Triangle direction in `VBMeshes.cpp` |
| The ship is large in the lower half, with enemies ahead | `Core/VBCamera.h` |
| Text and buttons are a good size | Sizes in `VBHudWidget.cpp` |
| On a phone: moving and firing work together | `SVBTouchArea` in `VBHudWidget.cpp` |

## Not in this version

- Missions 2 to 6
- Sound and music
- The opening cinematic
- Final ship models. The current ones are built in code to follow the combat reference. Models made by an artist or an image-to-3D tool can replace them
