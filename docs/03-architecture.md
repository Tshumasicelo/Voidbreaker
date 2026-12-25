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
| Player ship, weapons, enemy AI, boss AI, mission manager, dialogue flow | `Core/VBMission` | Built for mission 1 |
| Data loading | `Core/VBData`, `Core/VBJson` | Built |
| Camera | `Core/VBCamera`, `AVBWorldView` | Built |
| Models: five ships, three enemies, the boss, the hangar | `Core/VBShips`, `Core/VBHangar` | Built in code, about 1,700 to 19,000 triangles each |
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
| Audio | Not started | Phase 6 |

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
| Lights | One directional light and one sky light captured from the nebula |

## Android

- Google Play requires new apps to target Android 16 (API 36) since 31 August 2026. A directly installed APK does not go through that check.
- Epic's documentation recommends SDK 35 for Unreal 5.8. Confirm API 36 support before planning a Play release.

## Assets still needed

3D ships, bosses and enemies, music, sound effects, and optionally voices. Placeholders will be labelled as placeholders in every phase report.

## Phases and how each one is accepted

| Phase | Done when |
|---|---|
| 4 Core gameplay | **In progress.** Mission 1 is playable from briefing to Varkon's defeat, then missions 2 to 6 |
| 5 Progression | **Written, not yet tried in Unreal.** Purchases and upgrades survive a restart, and no purchase is possible without enough points |
| 6 Cinematics | Opening and every dialogue scene play, skip and auto-advance |
| 7 Mobile | Holds the frame rate on a real phone, and the APK installs |
| 8 Testing | All six missions completed in one save, with the brief's checklist recorded |
