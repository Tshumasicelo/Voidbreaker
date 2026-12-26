# Opening films and sound

## Studying a reference

Do not guess from the title of a clip. Take it apart:

- **Video:** make a sheet with a few frames a second (`ffmpeg -vf "fps=4,scale=240:-1,tile=8x5"`). Write down each shot: what is in it, how large, which way it moves, where the light comes from, how long it lasts. Look at lettering at a higher frame rate, because its effect is usually in the light and spacing.
- **Sound:** measure it. Loudness second by second shows the shape. Energy per band shows the character. A spectrogram of one shot or note shows how it is built.

Then build something new in that style. Commercial songs, recorded effects and film footage belong to somebody. Use their mood, structure and measurements, not their recordings or melodies, and tell the user plainly why. Say where a licensed file would go if they buy one.

## A film in the "giant and silent" style

- Black, almost empty space. A few faint stars. One light from the side, very little fill.
- One huge thing and one tiny thing in each shot. The huge one never quite fits the frame.
- A long lens (about 30 degrees up and down), a camera that does not move, and slow drift with soft starts and stops.
- Four to eight seconds a shot, with a breath of black between them.
- Lettering: thin geometric capitals with wide spaces, small on the screen. The spaces grow by 2 to 4 percent a second. Light crosses the letters: warm first, then only faint edges, then cold light that stays.
- End on a match: something round, turning in the last shot, becomes the round part of the logo at the same place and size, hidden by one short flash. One flash only. Repeated flashes can harm people.
- Describe every shot as data (object, place, turn, size, light at a time) and let the game and the preview draw the same data. Test it: nothing jumps between frames, the small thing never leaves the frame, no words cross a cut, every letter is lit at some moment.
- Place things in half screen heights from the centre, so that wide phones and tablets show the same composition.

## Sound that feels large

- **Space:** long echoes (3 to 6 seconds) where low sounds ring longest, different in each ear. Send pads, voices and piano into it, and keep bass and drums dry.
- **Awe:** an organ that climbs in groups of three against a four-beat bar, over chords that change slowly.
- **Loneliness:** a soft piano with few notes and long gaps.
- **Weight:** bass under 60 Hz, with a quiet octave above it, because phone speakers cannot play the lowest notes.
- **Timing:** choose a speed that puts bars on the film's cuts. One beat a second makes this easy.
- **Shape:** the climax should be at least twice as loud as the opening. If every bar measures the same, nothing will feel big.
- **A blaster:** a crack of noise under 30 ms, a whistle that dives fast and then flattens, a punch near 60 Hz with a knock near 200 Hz, and a little echo. Keep the whistle's tail short when it fires many times a second.
- **An engine:** bands of slow noise near 50, 100, 200 and 350 Hz in a loop without a seam. Raise loudness and pitch with speed, gradually.
- Loops must wrap: let echoes and long notes from the end fall on the start, then compare the last and first samples.

If you cannot hear, say so. Report what was measured, and ask the user to judge how it feels.
