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

46 seconds, written shot by shot in `Core/VBOpening.cpp` and tested. The style is black space, giant worlds, a tiny ship and thin letters that passing light crosses.

| Time | Shot |
|---|---|
| 0 to 8 s | The Vanguard climbs away from home while a red giant sinks into view. "ASPECT STUDIOS PRESENTS" |
| 8 to 13 s | Varkon's flagship slides past, too big for the frame, with a cold world setting behind it |
| 13 to 18 s | A mountain of rock turns in the dark. Six red signals wake, each with a radio ping |
| 18 to 28 s | Captain Aspect and Mrs. Michelle on the bridge, four lines |
| 28 to 36 s | "VOID BREAKER" in thin letters. Copper light crosses, only their edges are left, then cold light answers |
| 36 to 40 s | A gate turns to face us |
| 40 to 46 s | A flash, and the gate is the ring of the logo. "POWERED BY ASPECT STUDIOS" |

On the first launch it can be skipped after 3 seconds, and after that at once.

## Sound

All music and effects are original and made by `tools/make_audio.py`, so nobody else's rights are involved. The owner's references set the direction, and no recording or melody from them is used.

| Part | Direction |
|---|---|
| Opening and hangar | A climbing organ, a lonely piano, warm synth, a far voice and deep bass in a very large space |
| Regions and bosses | A track for each region, one for commanders and one for the last fight, in the same space |
| Laser | A crack, a whistle that dives from about 7,000 to 2,000 Hz, and a punch near 60 Hz |
| Engine | A low rumble that grows louder and higher with speed. The hangar and the bridge have a quieter hum |

The opening is written at one beat a second, so its changes fall on the film's cuts. If the film's times change, change `opening()` too.

To use a licensed song instead, save it as a `.wav` over the file in `Content/Audio`, such as `Music_Opening.wav`. The editor brings it in at the next start. Do not use a commercial song without a licence.

Music and effects have separate switches in Settings. Voices are not included.
