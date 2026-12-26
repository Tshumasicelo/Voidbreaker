# Opening the game for the first time

The whole game is written. It was built and started on the owner's PC on 26 December 2026, with Unreal 5.8 and Visual Studio 2022. The opening film has been seen running there. The missions still have to be played through.

## You need

- A Windows PC with Unreal Engine 5.8
- Visual Studio 2022 Community with the workloads ".NET desktop development", "Desktop development with C++" and "Game development with C++". Do not use Visual Studio 2026: Epic does not support its newer compiler for Unreal 5.8
- This repository, on the `claude/sweet-darwin-92ua9y` branch

## Steps

1. Open `Voidbreaker.uproject`.
2. Unreal says that the `Voidbreaker` module is missing and offers to rebuild it. Choose **Yes**. The first build takes several minutes.
3. Wait for `Void Breaker: textures and materials are ready` in the Output Log (Window > Output Log). The first time, the editor imports the textures and sounds and builds the materials, then compiles their shaders.
4. Press **Play**. The opening film plays, then the hangar opens. There is no level to open.

**If an earlier version is already on the PC:** close Unreal, pull the new files, then start again at step 1. The editor notices which pictures, sounds and materials have changed and rebuilds only those.

If the build fails, Unreal only shows a short message. To see the errors, right-click `Voidbreaker.uproject`, choose **Generate Visual Studio project files**, open the `.sln` file and build from there.

**Faster:** open Claude Code in the project folder on the PC. It can run the build, read the errors and fix them directly.

## Controls

| Action | Phone | Keyboard |
|---|---|---|
| Move | Left stick | WASD or arrows |
| Fire | Hold FIRE | Hold Space |
| Missile | MISSILE | E |
| Shield | SHIELD | Q |
| The ship's special, when charged | Button with the star | F |
| Barrel roll | ROLL (two turning arrows) | Left Shift or R |
| Skip the opening film | SKIP | Space or Enter |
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
| The opening film plays with sound, then the hangar music starts | Look for `Void Breaker` errors in the Output Log, and check that `Content/Generated/Audio` has 39 sounds |
| The letters of the opening film are thin and lit from the side, and the gate lines up with the ring of the logo | `BuildWords` and `BuildOpening` in `VBHudWidget.cpp`, and `Core/VBOpening.cpp` |
| The engine grows louder as the ship speeds up | `Follow` in `VBSounds.cpp` |
| Each mission has its own sky, light and music | `SetRegion` in `VBWorldView.cpp`, `Follow` in `VBSounds.cpp` |
| Beams, shields, black holes and closing walls are visible | `DrawThings` in `VBWorldView.cpp`, and the materials `M_Lane` and `M_Ghost` |
| Mission 1 has light rays from behind the planet | The material `M_Ray` failed to build. Without it the game leaves the rays out |
| Mission 2 flies over a red canyon that fades into the distance | `M_Land`, `Core/VBTerrain.cpp` |
| Mission 4 stations have lit rooms that shift as you pass | `M_Room`. If the rooms look mirrored or slide the wrong way, change the sign of `Eye.x` or `Eye.y` in `init_unreal.py` |
| Models are solid, not inside out | Triangle direction in `VBMeshes.cpp` |
| The ship is large in the lower half, with enemies ahead | `Core/VBCamera.h` |
| Text and buttons are a good size | Sizes in `VBHudWidget.cpp` |
| On a phone: moving and firing work together | `SVBTouchArea` in `VBHudWidget.cpp` |

## If it runs slowly

1. Wait until Unreal has finished preparing shaders. A counter at the bottom right shows how many are left.
2. Plug a laptop in, and close other programs.
3. In the hangar, open Settings and turn on **Smooth Mode**. It draws a softer picture and less scenery.
4. Click the game, press the key left of 1 (`` ` ``), type `stat unit` and press Enter. **Draw** and **GPU** show what is slow. 33 ms is 30 frames a second, and 16.7 ms is 60.

## Known limits

- Models, music and effects are made in code. An artist's or composer's work can replace them.
- There are no recorded voices.
- Speed on a phone has not been measured. See `06-android.md`.
