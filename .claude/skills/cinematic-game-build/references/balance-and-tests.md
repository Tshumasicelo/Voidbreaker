# Balance and tests

## A bot that plays like a person

- It decides about five times a second and acts on what it saw one decision ago, so it reacts in 0.2 to 0.4 seconds.
- For each of about 15 possible moves it imagines the next second and adds up danger from shots, enemies and marked zones. It picks the safest move that also lines up a target.
- **Careful player:** sees everything. **Casual player:** reacts more slowly, only watches the space nearby and uses abilities late.
- It must follow the player's rules, including cooldowns and button presses.

Test one mission 200 times, and whole campaigns 10 times in one save: play, earn, buy, retry after losing.

## What to read from the results

| Number | Healthy | If not |
|---|---|---|
| Careful player, tries per level | Close to 1 | An attack has no safe answer |
| Casual player, tries per level | 1 to 3, rising gently | A spike is where people quit. Find what kills them before changing health |
| Player who never dodges | Almost always loses | Dodging does not matter yet |
| Boss fight | 45 to 120 seconds | Longer feels like a chore. Cut health before cutting attacks |
| Level length | Fits the device. 2 to 5 minutes on a phone | |

Small samples are noisy, and two compilers can give slightly different runs. If a limit is only just met, change the game and not the limit.

Bots do not get bored, surprised or tired. Real people still have to play.

## Tests that catch real mistakes

- Every level starts, every attack and hazard appears at least once, and every special does something.
- The same seed gives the same game at 30, 60 and 120 frames per second.
- Saving and loading after every step gives the same save. A broken save falls back to its backup.
- Models: triangles face outward, triangle count under a limit, normals agree with their faces, repeating land joins without a seam.
- Nothing can hurt the player during dialogue, and no lasting effect stays switched on into it.
- Data: every name in one file exists in the others, text fits its box, prices can be earned.

Run compilers with all warnings as errors, and once with the address and undefined-behaviour checkers. Run slow tests side by side.
