# Void Breaker

A 3D space shooter for Android by Aspect Studios, built in Unreal Engine 5.8.

**Status:** All six missions, eleven bosses, the hangar, sound and the opening film are written. The rules are tested, and test players finish the whole campaign. The Unreal project has not been compiled since missions 2 to 6 were added. Start with `docs/04-first-run.md`, then `docs/06-android.md` for the phone.

| Path | Contents |
|---|---|
| `docs/` | Inspection, game design, architecture, first run, art direction, Android |
| `Content/Data/` | Balance values and all dialogue |
| `Content/Art/` | Textures from `tools/make_textures.py`, icons and frames from `tools/make_ui.js`, fonts |
| `Content/Audio/` | Music and effects from `tools/make_audio.py` |
| `Content/Python/` | Builds the Unreal materials and sounds when the project first opens |
| `Source/Voidbreaker/Core/` | Game rules, progress, camera and 3D models, with no Unreal code |
| `Source/Voidbreaker/` | Unreal layer: input, drawing, screens, saving |
| `tests/run.sh` | Tests the rules, data and the names of every picture and sound. Needs a C++ compiler, not Unreal |
| `.claude/skills/cinematic-game-build/` | A Claude skill with the techniques and checks used here, for other games |
| `legacy/` | The original HTML game, kept unchanged |
