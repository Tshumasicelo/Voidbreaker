# Phase 2: Game design

All numbers live in `Content/Data/`. This page explains the choices. Run `python3 tools/check_design.py` after changing any value.

## Story

Six commanders are moving toward human space. Captain Aspect and Michelle go out to meet them in one ship. Each commander carries one sixth of a code, and each knows a little more than the last.

| Mission | Commander | What the player learns |
|---|---|---|
| 1 The Outer Frontier | Varkon the Ravager | His orders came from outside the galaxy |
| 2 The Crimson Sector | Drak'thul the Destroyer | The commanders carry parts of one code |
| 3 The Forgotten Nebula | Nyxara the Void Witch | They were sent to measure the captain |
| 4 The Iron Dominion | Kraevon the Iron Tyrant | The factories build gates, not ships |
| 5 The Abyssal Front | Zerath the Consumer | The code is an invitation |
| 6 The Void Throne | Xerathion, the Eternal Sovereign | The gates open. The campaign was only "the doorbell" |

Michelle reports that the radar is clear after every mission except the last. That broken pattern delivers the final twist.

## Mission structure

Briefing, 6 to 8 waves, mini-boss (missions 2 to 6), boss introduction, boss fight, dialogue, rewards, then hangar or next mission. Each mission adds one hazard and at least one new enemy or idea.

| Mission | New enemies | Hazard | Mini-boss |
|---|---|---|---|
| 1 | Scout, Fighter, Bulwark | None | None |
| 2 | Attack Drone, Interceptor | Asteroids | Cinder Warden |
| 3 | Cyber Trooper | Radar blackouts | Echo Shade |
| 4 | Alien Sentinel | Moving machinery | Foundry Colossus |
| 5 | Praetorian | Growths that shoot back | Maw Herald |
| 6 | All of the above | Folding field edges | The Hollow Captain, a dark copy of the player's ship |

Attack patterns, phases and defeat animations are in `Content/Data/bosses.json`. Two rules apply to every attack: it shows a warning before it can hurt, and it always leaves a safe gap.

## Ships

| Ship | Hull | Shield | Speed | Damage per second | Special | Price | Unlocks after |
|---|---|---|---|---|---|---|---|
| Vanguard | 100 | 40 | 270 | 50 | Barrage | Free | Start |
| Phantom | 90 | 55 | 340 | 66 | Cloak | 8,000 | Mission 1 |
| Nova | 140 | 90 | 285 | 90 | Siege Beam | 20,000 | Mission 2 |
| Eclipse | 130 | 120 | 350 | 120 | Phase Shift | 40,000 | Mission 4 |
| Aetherion | 170 | 160 | 370 | 169 | Void Storm | 75,000 | Mission 5 |

Specials charge from kills and boss hits:

| Special | Effect |
|---|---|
| Barrage | Three wide waves of laser fire |
| Cloak | 4.5 s in which enemies cannot aim, and shots hit twice as hard |
| Siege Beam | 2.6 s of a heavy beam that burns through everything ahead |
| Phase Shift | 3.2 s of extra speed while nothing can touch the ship |
| Void Storm | Clears enemy fire and strikes everything in view |

## Points and upgrades

- **Points** are the only currency. **Score** is separate: it uses the combo multiplier (up to x5) and only counts for Mission Records.
- A mission pays kill points, up to 25% extra for good play, and a clear bonus. Replays pay 40% of the clear bonus.
- **Hangar upgrades are permanent and apply to every ship**, so buying a new ship never wastes earlier spending.
- **Mission pickups are temporary.** They use round icons with a countdown ring and never appear in the hangar.

Simulated average player (60% of shots hit, no replays, spends sensibly):

| Mission | Ship owned | Boss fight | Points earned |
|---|---|---|---|
| 1 | Vanguard | 80 s | 6,950 |
| 2 | Vanguard | 76 s | 12,001 |
| 3 | Phantom | 85 s | 16,697 |
| 4 | Nova | 101 s | 24,976 |
| 5 | Nova | 110 s | 33,648 |
| 6 | Eclipse | 146 s | 50,553 |

Aetherion takes about one extra replay after the campaign. Buying everything costs 277,000 points. These figures come from a model and need real playtests.

Two kinds of test player also play the whole game, from an empty save to the final boss (`tests/run.sh`). Both react about as fast as a person, buy ships and upgrades with what they earn, and retry after a defeat. The careful one dodges well. The casual one makes more mistakes. Ten campaigns each, all finished:

| Mission | Careful: tries, length | Casual: tries, length | Boss fight |
|---|---|---|---|
| 1 | 1.0, 1:52 | 1.0, 1:51 | 52 to 53 s |
| 2 | 1.0, 3:03 | 1.2, 3:06 | 75 s |
| 3 | 1.0, 4:24 | 1.7, 4:47 | 106 to 131 s |
| 4 | 1.0, 3:45 | 2.0, 3:59 | 79 to 84 s |
| 5 | 1.0, 3:56 | 1.6, 3:27 | 62 to 86 s |
| 6 | 1.0, 4:48 | 1.9, 3:55 | 72 to 80 s |

A player who never dodges won mission 1 in none of 200 games. Test players are not people, so difficulty still needs real playtests.

## Failure

The mission restarts from its beginning. The player **keeps 50% of the kill points** from the attempt and loses the clear bonus. Ships, upgrades and unlocked missions are never lost. The defeat screen states both amounts.

## Camera

Low, behind and above the ship, matching the combat reference. The ship stays large in the lower half of the screen, enemies dive in from the far side, and the boss fills the top. Everything is modelled in 3D. Movement is on one plane, so shots always line up with targets.

## Controls

Landscape. Joystick on the left. On the right: Fire (hold, or auto-fire in Settings), Missiles, Shield, Special and Roll. The target button in image 4 is replaced by light aim assist.

**Barrel roll:** the ship slips about 230 units to the side the stick points to, and nothing can touch it for 0.45 seconds. With the stick at rest it rolls toward the middle. It can be used again after 3.5 seconds. Left-handed layout and button size are in Settings.

## Dialogue

100 lines in 37 scenes, in `Content/Data/dialogue.json`. No line is over 110 characters and no scene is over 6 lines. The owner's example exchange is used at the end of mission 4, where Sector Four is secured. Combat lines appear in a small corner panel and never pause the game.

## Opening

31 seconds, timed in `Core/VBOpening.h`: dark space and six radio pings, each with a red signal. The commanders' ships pass in the dark. Captain Aspect and Mrs. Michelle speak on the bridge (four lines). The Vanguard launches, then the title and "POWERED BY ASPECT STUDIOS". On the first launch it can be skipped after 3 seconds, and after that at once.

## Sound

Each region has its own track, and there are tracks for the opening, the hangar, the commanders and the final boss. Music and effects have separate switches in Settings. Everything is made in code, so there are no licences to pay for. Voices are not included.
