# Void Breaker

A 3D top-down space shooter for Android by Aspect Studios, built in Unreal Engine 5.8.

**Status:** The hangar, upgrades, saving and Mission 1 are written. Its rules are tested, but the Unreal project has not been compiled yet. Start with `docs/04-first-run.md`.

| Path | Contents |
|---|---|
| `docs/` | Inspection, game design, architecture, first run, art direction |
| `Content/Data/` | Balance values and all dialogue |
| `Content/Art/` | Textures from `tools/make_textures.py`, icons and frames from `tools/make_ui.js`, fonts |
| `Content/Python/` | Builds the Unreal materials when the project first opens |
| `Source/Voidbreaker/Core/` | Game rules, progress, camera and 3D models, with no Unreal code |
| `Source/Voidbreaker/` | Unreal layer: input, drawing, screens, saving |
| `tests/run.sh` | Tests the rules and data. Needs a C++ compiler, not Unreal |
| `legacy/` | The original HTML game, kept unchanged |
