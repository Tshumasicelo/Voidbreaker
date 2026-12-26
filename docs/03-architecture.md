# Phase 3: Architecture

## Engine

Void Breaker is built in **Unreal Engine 5.8**, as chosen by the owner. A web version was considered and declined.

The cloud environment used for development has no Unreal Editor, so it cannot compile the Unreal code or package an APK. The code is split to limit that risk:

| Part | Location | Tested in the cloud |
|---|---|---|
| Game rules: movement, weapons, enemies, bosses, scoring, dialogue flow | `Source/Voidbreaker/Core` | Yes. Plain C++ with no Unreal code |
| Models and camera maths | `Source/Voidbreaker/Core` | Yes |
| Unreal layer: input, drawing, HUD | `Source/Voidbreaker` | No. It has to be compiled and tested on a PC |

The rules advance in fixed steps of 1/60 second. The Unreal layer passes input in, draws the result and makes no gameplay decisions.

## Systems

| System | Location | State |
|---|---|---|
| Mission manager, dialogue flow | `Core/VBMission` | Built and tested |
| Player ship, weapons, specials, damage | `Core/VBCombat` | Built and tested |
| Enemy AI, boss AI, hazards | `Core/VBFoes` | Built and tested, for all 8 enemies and 11 bosses |
| Opening film | `Core/VBOpening`, `AVBWorldView`, `UVBHudWidget` | Built |
| Data loading | `Core/VBData`, `Core/VBJson` | Built |
| Camera | `Core/VBCamera`, `AVBWorldView` | Built |
| Models: ships, enemies, bosses, scenery, the hangar | `Core/VBShips`, `Core/VBFleet`, `Core/VBHangar`, and `Core/VBTerrain` for the canyon | Built in code, about 1,700 to 19,000 triangles each |
| Textures | `tools/make_textures.py`, `Content/Art` | Built in code |
| Materials | `Content/Python/init_unreal.py` | Built by the editor when the project first opens |
| Drawing and effects | `AVBWorldView` | Built |
| Mission start, restart, pause | `AVBGameMode` | Built |
| Touch and keyboard input | `AVBPlayerController`, `UVBHudWidget` | Built |
| HUD, dialogue, pause, results | `UVBHudWidget` | Built |
| Economy, purchases, upgrades, settings, save format | `Core/VBProfile` | Built and tested |
| Save files, with a check and a backup | `AVBGameMode` | Built |
| Hangar, weapons, upgrades, missions, settings screens | `VBMenu` | Built |
| Colours, fonts, icons, frames | `VBStyle`, `tools/make_ui.js` | Built |
| Audio | `UVBSounds`, `tools/make_audio.py`, `Content/Audio` | Built |
| Boss portraits | `tools/make_portraits.py` | Built from pictures of the game's own models |

Enemy and boss behaviour is in the tested rules, so Unreal's StateTree is not used for it.

## Data

`Content/Data/*.json` is the single source for balance and text. The game reads the files when it starts, and `Config/DefaultGame.ini` packs them into the Android build. Gameplay code must not contain prices, health values or dialogue.

## Saving

Saved: version, points, owned ships, selected ship, upgrade levels, owned weapons, cleared missions, best scores, settings.

- Save after every purchase, mission result and settings change.
- Write a new copy, check it, then replace the old one, and keep one backup. A crash while saving must not lose progress.
- The version number lets later updates convert old saves.

## Fixes for the original's bugs

- Fixed 60 Hz simulation, separate from the screen refresh rate.
- One size for the field, separate from screen pixels.
- Objects are marked for removal and cleared at the end of each step.
- Victory and defeat are separate mission states.

## Performance targets

Starting budgets for a mid-range phone, to be adjusted after testing on real devices.

| Item | Budget |
|---|---|
| Frame rate | 60, with a 30 battery-saver option |
| Draw calls | Under 120 |
| Triangles on screen | Under 150,000 |
| Player ship / enemy / boss | 8,000 / 1,500 / 25,000 triangles |
| Textures | 1024 px, 2048 px for bosses, compressed |
| Projectiles | Pooled, 300 at most. Mission 1 peaks at about 70 |
| Known gap | Ships use 7 to 13 draw calls each, so busy waves are over the budget. To be measured on a phone and merged in phase 7 |
| Lights | One directional light and one sky light captured from the sky |

## Cinematic techniques

| Technique | Where it is seen | How it works | Cost on a phone |
|---|---|---|---|
| Crepuscular rays | Missions 1, 2, 4, 5, 6 and the opening | `Rays` model and `M_Ray`: two fans of soft light that turn in opposite directions behind the scenery | Low, but they cover much of the screen |
| Hydraulic erosion | The canyon in mission 2 | `VBTerrain` drops 26,000 raindrops on a hill map, and they carve it. Done once, when the mission starts | About 51,000 triangles in view |
| Interior mapping | The stations in mission 4 | `M_Room` works out what the eye would see in the room behind each window. No rooms are built | Low: one draw call per station |
| Shockwave (vapour cone) | Barrel rolls, Phase Shift, the speed pickup, ramming interceptors, the opening | `Shock` model and `M_Ray` | Very low |
| Quaternion rotation | Barrel rolls and the light fans | Bank and roll are joined as quaternions in `DrawShips`, so they cannot lock up | None |

If a phone is too slow, turn on Smooth Mode in Settings. It draws 62% of the picture size, one light fan and a shorter canyon.

## Android

- Google Play requires new apps to target Android 16 (API 36) since 31 August 2026. A directly installed APK does not go through that check.
- Epic's documentation recommends SDK 35 for Unreal 5.8. Confirm API 36 support before planning a Play release.

## Assets still needed

None are missing. An artist's models, a composer's music and recorded voices would each raise the quality, and can replace the built ones without changing the rules.

## Phases and how each one is accepted

| Phase | Done when |
|---|---|
| 4 Core gameplay | **Built in Unreal, not yet played through.** Missions 1 to 6 are playable from briefing to boss defeat |
| 5 Progression | **Written, not yet tried in Unreal.** Purchases and upgrades survive a restart, and no purchase is possible without enough points |
| 6 Cinematics | **Written, not yet tried in Unreal.** Opening and every dialogue scene play, skip and auto-advance |
| 7 Mobile | **Next.** See `06-android.md`. Holds the frame rate on a real phone, and the APK installs |
| 8 Testing | All six missions completed in one save, with the brief's checklist recorded |
