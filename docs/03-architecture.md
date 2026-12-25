# Phase 3: Architecture

## The limitation

The cloud environment used for development has no Unreal Editor. It can write Unreal C++ there, but it cannot compile it, make Blueprints, levels or materials, or package an Android build. No Unreal gameplay or APK exists yet.

## Two ways to build it

| | A. Unreal Engine 5 | B. 3D web game packaged for Android |
|---|---|---|
| Technology | C++, Blueprints, UMG, Niagara | TypeScript, Three.js, Capacitor |
| Built and tested | On the owner's PC | In the cloud, on every change |
| First playable | After Unreal and the Android tools are installed on a PC | From the first gameplay phase, on a phone through a link |
| Graphics ceiling | Highest | Good stylised 3D, below Unreal |
| APK size | Large | Small, mostly art and audio |
| Main risk | Code is untested until the owner compiles it | Older phones may need lower effects settings |

**Recommendation: B for this chapter.** The brief puts responsive controls, enjoyable combat and reliable saving above visual effects, and those need constant testing. The design data, story, balance and art carry over if the game later moves to Unreal.

Choose A if a Windows PC with Unreal Engine 5.8 is available and top-end graphics matter most.

## Systems

The same split works for both options. Systems communicate through events and never read each other's internals.

| System | Responsibility | Unreal class | Web module |
|---|---|---|---|
| Player ship | Movement, hull, shield | `AVBPlayerShip` | `player` |
| Camera | Tilted top-down view, shake | `AVBCameraRig` | `camera` |
| Weapons | Firing, projectile pool | `UVBWeaponComponent` | `weapons` |
| Enemy AI | Behaviours, formations | `AVBEnemy` + StateTree | `enemies` |
| Boss AI | Phases, attack patterns | `AVBBoss` + StateTree | `bosses` |
| Mission manager | Runs the mission steps | `AVBMissionGameMode` | `missions` |
| Dialogue | Panels, tap, skip, auto | `UVBDialogueSubsystem` | `dialogue` |
| Economy | Payouts, purchases | `UVBEconomySubsystem` | `economy` |
| Hangar | Ship selection, stats | `UVBHangarWidget` | `hangar` |
| Upgrades | Applies permanent bonuses | `UVBUpgradeSubsystem` | `upgrades` |
| Save | Load, save, migrate | `UVBSaveSubsystem` | `save` |
| Audio | Music, effects, voices | `UVBAudioSubsystem` | `audio` |
| UI | HUD, menus | `UVBUIManager` | `ui` |

## Data

`data/*.json` is the single source for balance and text. Every row has a unique `Name`, the layout Unreal Data Tables import. The web version reads the files directly. Gameplay code must not contain prices, health values or dialogue.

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
| Projectiles | Pooled and drawn in one batch, 300 at most |
| Lights | One directional light. Glow is faked with textures |

## Android

- Google Play requires new apps to target Android 16 (API 36) since 31 August 2026. A directly installed APK does not go through that check.
- Epic's documentation recommends SDK 35 for Unreal 5.8. With option A, confirm API 36 support before planning a Play release.
- Option B needs `dl.google.com` allowed in the cloud environment to download the Android SDK.

## Assets still needed

3D ships, bosses and enemies, portraits cut from the owner's artwork, music, sound effects, and optionally voices. Placeholders will be labelled as placeholders in every phase report.

## Phases and how each one is accepted

| Phase | Done when |
|---|---|
| 4 Core gameplay | Mission 1 is playable from briefing to Varkon's defeat, then missions 2 to 6 |
| 5 Progression | Purchases and upgrades survive a restart, and no purchase is possible without enough points |
| 6 Cinematics | Opening and every dialogue scene play, skip and auto-advance |
| 7 Mobile | Holds the frame rate on a real phone, and the APK installs |
| 8 Testing | All six missions completed in one save, with the brief's checklist recorded |
