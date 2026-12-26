# Techniques by name

## From a feeling to a technique

| The user says | They probably want | Techniques |
|---|---|---|
| Epic, godlike, spiritual | Light with a direction | Crepuscular rays, rim light |
| Huge, vast | Scale and depth | Aerial haze, parallax layers, something enormous partly out of frame |
| Realistic land | Shapes made by nature | Hydraulic erosion, slope-based colour |
| Alive, lived in | Signs of people | Interior mapping, lights that differ from window to window |
| Fast, powerful | The air reacting | Shockwave, speed streaks, wider view, camera lag |
| Impact, heavy | Consequence | Camera shake that fades, a flash, a ring, a short pause |
| Slick, skilful | Clean motion | Quaternion rotation, eased movement, a dodge with a clear start and end |
| Flat, 2D, boring | Usually the camera | Lower the camera behind the player, light from one side, then the rest |

Contents: Crepuscular rays, Hydraulic erosion, Interior mapping, Shockwave, Quaternion rotation, Aerial haze, Rim light, Camera feel, Colour and light rules.

## Crepuscular rays (god rays)

**What:** shafts of light spreading from a sun that something partly hides.
**Recipe:** build a flat fan of 15 to 20 soft wedges of uneven width and length. Turn it to face the camera and put it just behind the scenery, centred on the sun. Add two fans turning slowly in opposite directions, so the shafts shimmer. Put a soft flare at the centre.
**Get right:**
- The source needs a reason: the edge of a planet, a ridge, a gap between buildings. Rays from empty sky look like a mistake.
- Fade the wedges out near the centre. Otherwise they crowd into a dark or flickering star.
- Fade across each wedge with sin², not a hard edge.
- Keep strength around 0.2 to 0.35 with additive blending. More hides the game.
**Phone cost:** few triangles, but it covers much of the screen. Drop the second fan first. Screen-space light shafts are often missing or slow on phones, so do not rely on them.

## Hydraulic erosion

**What:** simulated raindrops run downhill, pick up soil where they are fast and drop it where they slow down. Plastic cones become ridges, gullies and fans of sediment.
**Recipe:** start from ridged noise, then run 20,000 or more drops of about 40 steps. `scripts/erode.py` does this and writes a height map and a model.
**Get right:**
- Erode on a grid about twice as fine as the mesh, then sample it.
- Spread each bite over neighbouring points. Single-point bites cut needles.
- For endless flight, make the land repeat in the flying direction: wrap both the noise and the drops. Check that both ends match exactly.
- Carve a clear valley where the action is, and put the peaks at the sides.
- Colour by slope: dust where flat, dark rock where steep. A photo-like rock texture matters more than extra triangles. A texture with straight lines reads as paving.
- Fix the random seed, so every player and every test gets the same land.
**Phone cost:** one tile of 10,000 to 15,000 triangles, three or four tiles, hidden by haze at the end. Erode once while loading.

## Interior mapping

**What:** a window shader works out what the eye would see in a room behind the glass. No rooms exist, yet they shift correctly as the camera passes.
**Recipe:** `references/shaders.md`. One unit of texture coordinate is one room. Vary light colour and unlit rooms by a random number per room. A desk or person as a flat shape part of the way in sells the depth.
**Get right:** about half of the windows dark, warm and cool lamps mixed, dim enough not to compete with enemies. Window walls need exact tangents. Wrong tangents make rooms slide the wrong way. Check that the windows face outward.
**Phone cost:** low, one draw call per building.

## Shockwave (vapour cone)

**What:** the cloud that snaps around a jet near the speed of sound. Without air, use a wave of energy.
**Recipe:** an open cone, narrow at the front, brightest at its front lip and fading backward, additive, drawn from both sides. Show it for the fast moment only and rise and fall with sin.
**Get right:** faint, about 0.4 strength. If the ship's nose disappears, it is too strong. Pair it with one ring and one sound at the start.
**Phone cost:** very low.

## Quaternion rotation

**What:** a way to store rotation that cannot lock up or flip, which separate yaw, pitch and roll angles can.
**Recipe:** build each turn separately and multiply: heading, then bank, then roll. Ease the roll with t²(3-2t), and fade the bank out while rolling. Blend between two rotations with slerp.
**A roll as a game move:** a short sideways slip in which nothing can touch the player, about 0.45 s, with a cooldown of 3 to 4 s. With no direction held, roll toward the open side. Holding the button gives one roll only. Give the button a symbol and a countdown.
**Get right:** check frames from the whole roll. If a later line sets the rotation again, the ship only leans.

## Aerial haze

Blend distant ground into the colour of the sky behind it, by distance. It gives scale and hides where the land ends. Without it the player sees the edge of the world.

## Rim light

A weaker light from behind and to the side, in a contrasting colour, separates a dark ship from a dark background. Often better than making everything brighter.

## Camera feel

- Follow slightly late, so quick moves can be felt.
- Keep the player in the lower half with the danger ahead.
- Shake by a value that fades out, squared, so small hits stay small.
- Ease off and centre when a boss is introduced, and bring the boss into view while it speaks.
- Check wide phones (20:9) and tablets (4:3).

## Colour and light rules

- One strong light with a direction, one weak contrasting fill. Flat light makes models look like plastic.
- Fix the exposure in games with black skies. Automatic exposure turns space grey and lights white.
- Only things that glow may be brighter than white. Paint stays under it.
- Reserve colours for meaning: for example cyan for the player's shots, violet for enemy shots, red and amber for danger. Never use a reserved colour in scenery.
- One look per level: its own sky, light colour and one kind of large scenery.
