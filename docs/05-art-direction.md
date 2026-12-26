# Art direction

One look for every screen: a ship's command system. The owner's reference pictures are the benchmark.

## Colours

| Use | Colours |
|---|---|
| Backgrounds | Navy `#050B1A`, midnight `#0A1428` |
| Space | Purple `#542D82`, magenta `#B43E91`, with hints of teal |
| Interface lines, active items | Cyan `#36E5F2`, teal `#38CFC1` |
| Speed and engines | Blue `#438CFF` |
| Impacts, warnings, main actions, currency | Orange `#FF8A36`, gold `#FFC45C` |
| Metal and text | Silver `#B9C7D6`, white `#E6EEF6` |

Red and amber mean danger: bosses, beams and machinery. Player shots are cyan and enemy shots are violet, so they can always be told apart.

The code holds these in `VBStyle::Palette()`. Do not type colours anywhere else.

## Icons

21 icons, drawn by `tools/make_ui.js` on one 128 x 128 grid. Each is built from the same four parts: dark armour plate, metal outline, cyan energy, and orange for weapons and warnings. To add one, use the same helper functions.

Hangar, Weapons, Missions, Store, Upgrade, Settings, Radar, Target, Shield, Missile, Laser, Special, Speed, Health, Armour, Energy, Currency, Navigation, Roll, Pause, Lock.

Store and Health are drawn but not used yet.

## Frames and buttons

Panels have cut corners at the top left and bottom right, a thin lit border and bright corner accents. States:

| State | Frame |
|---|---|
| Normal | `Panel`, `PanelSoft`, `Button`, `Tab` |
| Active | `PanelSelected`, `TabOn`, `RoundOn` |
| Main action (Play, Buy, Resume) | `ButtonMain`, the only button with a gold border |
| Not available | `ButtonOff` |

## Type

| Font | Use |
|---|---|
| Orbitron | Titles, ship and mission names |
| Rajdhani | All information, numbers and dialogue |
| Exo 2 Black Italic | Speaker names and comic banners |

| Jost | The opening film: thin, wide-spaced capitals |

All of them use the SIL Open Font License. The licences are in `Content/Art/Fonts`.

## Logo

The owner's own picture. `tools/make_logo.py` cuts it out for the hangar and the corner of the screen, and prepares the full picture for the end of the opening film. The thin lettering in the film is only for the film.

## Ships

| Tier | Ship | Design |
|---|---|---|
| Entry | Vanguard | White jet, swept wings, twin blue engines |
| Entry | Phantom | Faceted stealth fighter with lit blue edges |
| Middle | Nova | Broad gunship, orange trim, nose cannons, missile pods |
| Elite | Eclipse | Grown alien body gripped by curved claws |
| Elite | Aetherion | Black shards held in the air around a burning core |

## Regions

Each mission has its own sky, light and scenery, so a screenshot shows where it was taken.

| Mission | Sky and light | Scenery |
|---|---|---|
| 1 Outer Frontier | Violet nebula, blue-white rays | The planet, with the sun behind its edge |
| 2 Crimson Sector | Dark red, low orange sun | An eroded canyon, asteroids |
| 3 Forgotten Nebula | Deep blue, with radar blackouts | Glowing crystals |
| 4 Iron Dominion | Black and amber, factory light | Stations with lit rooms, gantries, gate parts, moving machinery |
| 5 Abyssal Front | Black and green, cold light | Living spires |
| 6 Void Throne | Pale violet, silver light | Finished gates |

## Characters

Captain Aspect and Mrs. Michelle appear only in the owner's own artwork, cropped and never redrawn. Briefings and debriefings play over the bridge picture. Boss scenes play in space. Boss portraits are comic drawings of the game's own models.

## Limits

- Models are built in code. They are real 3D with metal materials, but an artist's models would carry more detail. A replacement model does not affect the rules.
- Ships have no lower-detail versions yet, and each uses 7 to 13 draw calls. Both belong to phase 7, after measuring on a phone.
- Real-time reflections are too costly for phones. Metal reflects a captured picture of the sky.
