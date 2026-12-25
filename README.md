# Void Breaker

A 3D top-down space shooter for Android by Aspect Studios, built in Unreal Engine 5.8.

**Status:** Mission 1 is written. Its rules are tested, but the Unreal project has not been compiled yet. Start with `docs/04-first-run.md`.

| Path | Contents |
|---|---|
| `docs/` | Inspection, game design, architecture, first run |
| `Content/Data/` | Balance values and all dialogue |
| `Content/Art/` | Textures, painted by `tools/make_textures.py` |
| `Content/Python/` | Builds the Unreal materials when the project first opens |
| `Source/Voidbreaker/Core/` | Game rules, camera and 3D models, with no Unreal code |
| `Source/Voidbreaker/` | Unreal layer: input, drawing, HUD |
| `tests/run.sh` | Tests the rules and data. Needs a C++ compiler, not Unreal |
| `legacy/` | The original HTML game, kept unchanged |
