# Phase 1: Inspection

Sources: the original game (`legacy/space_game_v2.0.html`, titled "ASTRONOMER - Space Explorer") and four reference images. The game was read in full and run in a browser. Items marked **measured** were confirmed by running it.

The full reference images are not in this repository. The two portraits and the bridge scene, cropped from image 1, are in `Content/Art/People`, added with the owner's approval.

## 1. How the original game plays

Speeds were written per frame and are converted here for 60 frames per second.

| System | Original behaviour | In Void Breaker |
|---|---|---|
| Field | 800 x 600, enemies come from the top | Kept as the scale: 1 design unit = 1 original pixel. Wider 16:9 view |
| Movement | 270 units/s, keys or tap-to-move | Kept as Vanguard's speed. Virtual joystick |
| Shooting | 5 shots/s, straight up, 480 units/s, 1 damage | Kept as Vanguard's gun (1 damage becomes 10) |
| Spread shot | 3 shots at about 12.5 degrees for 10 s | Kept: permanent Spread Cannon, and as the Laser Overcharge pickup |
| Scout / fighter / heavy | 1 / 2 / 3 hits, 138 / 108 / 54 units/s | Kept as Scout, Fighter and Bulwark |
| Enemy fire | A 35% chance to fire every 1 to 2.3 s | Kept as average intervals, now per enemy type |
| Waves | Wave number x 4 enemies, random positions | Replaced by designed formations |
| Boss | 20 hits, moves side to side, 3-way shot each second | Becomes Varkon, the first boss |
| Damage taken | 8 per shot, 18 per collision, 100 health | Kept as the base, with a shield on top |
| Score | 50 / 100 / 150, boss 1500 | Kept as base points |
| Pickups | 18% drop chance: spread or +25 health | Kept, with four more types |
| Missions, saving, menus | None | New |
| Sound | Points to four `.wav` files that were not supplied | 27 effects, 2 engine loops and 10 music tracks, made by `tools/make_audio.py` |
| Art | Shapes drawn in code, no image files | 44 models built in code |

## 2. Bugs not to carry over

| Bug | Evidence |
|---|---|
| Dying shows "MISSION COMPLETE!" | Measured |
| Two waves spawn at the start, and the counter shows wave 3 after 1.5 s | Measured |
| After 1500 points a new boss appears as soon as one dies, because `level` never increases | Measured |
| On phones with a pixel ratio of 3, only the top-left two-thirds of the screen is used | Measured: 257 of 386 points wide |
| One hit can delete a second, unrelated bullet when a boss overlaps an enemy | Measured |
| Health pickups go past 100 (up to 999) | Measured: 200 |
| Speed depends on screen refresh rate, so a 120 Hz phone plays twice as fast | From the code: movement is per frame |
| Pickups are drawn away from the area that collects them | From the code |

## 3. What the reference images establish

| Image | Establishes |
|---|---|
| 1. Bridge, "Mission Accomplished" | Captain Aspect: short fade, goatee, black flight suit, harness, ear mic. Michelle: braided updo, headset, black flight suit. Painted portraits in square frames, slanted name tabs, dark angled dialogue panels, comic-burst title, Tap to Continue / Skip / Auto |
| 2. Fleet hangar | Five ships on lit pads: white jet, dark blue stealth, orange-trimmed gunship, violet claw-shaped alien craft, shattered black craft with a glowing core |
| 3. Main menu | Logo, large ship on a pad, stat card on the left, currency bar on top, gold-edged Play button |
| 4. Boss combat | HUD: segmented boss bar, score and multiplier, shield and hull bars, joystick on the left, fire cluster on the right |

Colours sampled from the images: panels `#12181e` `#1a242e` `#294557`, interface cyan `#45b9ce` `#5cc3e4`, title gold `#ffe56a` `#fab148`, boss red `#e73a39` `#f55641`, space violet `#231e35` `#41314d`. Friendly fire is cyan and enemy fire is violet or red, so players can always tell them apart.

## 4. Conflicts between the images and the brief

| # | Conflict | Working decision |
|---|---|---|
| 1 | The brief wants 3D top-down and no behind-the-ship view. Image 4 looks from behind and above | **Decided by the owner: match image 4.** The camera is low, behind and above the ship, and follows it |
| 2 | **Michelle** is an "AI Assistant" in the brief, but a human co-pilot in image 1 | **Decided by the owner:** she is Mrs. Michelle, as pictured. She is the co-pilot who runs the radar and tactical systems |
| 3 | Ship names differ: Pure Apex, Stealth Striker, Heavy Assault, Alien Hybrid, Voidbreaker Exotic | Brief's names, on the image designs in the same order |
| 4 | Image 3 calls a grey gunship "VB-04 APEX". In image 2, Apex is the white ship 01 and 04 is the alien ship | Image 2 is the authority for ship designs |
| 5 | Image 4 is "Stage 04 - Deep Void" with the Abyssal Dreadnought. The brief's mission 4 is the Iron Dominion under Kraevon | The battleship from image 4 is Varkon's flagship in mission 1, so the first mission matches the picture. Zerath fights in a larger living version of it in mission 5 |
| 6 | Image 3 has gems, coins, energy and a Store. The brief has one points currency | One currency, no Store, no energy limit |
| 7 | Image 3 shows a pilot level (LVL 24). The brief has none | Left out |
| 8 | Title is one word in the images and two in the brief | "VOID BREAKER", as the brief states |
| 9 | Name plate says "Mrs. Michelle". The brief says "Michelle" | "MRS. MICHELLE" on screen. The Captain calls her Michelle |
| 10 | Stat bars in image 3 do not match their numbers | Bars are drawn from the real values |
