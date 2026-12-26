# The phone app

A version of VOID BREAKER that GitHub builds by itself. Nothing has to be installed on a PC.

## Install it

1. On the phone, open the [Releases](https://github.com/Tshumasicelo/Voidbreaker/releases) page and download `VoidBreaker.apk` from the newest one.
2. Open the file. Android asks whether this browser may install apps. Allow it, go back and choose **Install**.
3. Play Protect may say that it does not know the developer. That is normal for an app from outside the Play Store.

It needs Android 8 or newer, no permissions and no internet. A newer build installs over the old one and keeps the saved game.

## What it is

| | Unreal project | Phone app |
|---|---|---|
| Rules, missions, bosses, prices, dialogue | `Source/Voidbreaker/Core` and `Content/Data` | The same files |
| Models, pictures, music, opening film | The same | The same, with smaller pictures |
| Drawing | Unreal Engine | three.js, in `mobile/src` |
| Saved game | On that device | On that device. The two do not share it |

A change to a rule or a number changes both. A change to how something looks has to be made in each.

## How a build happens

A push that touches the game starts `.github/workflows/android.yml`. It tests the rules, builds the app, starts it on a virtual phone, goes through the film and the hangar into the first fight, once in Normal and once in Ultra, and publishes the APK only if that worked. The pictures from the virtual phone are attached to the release.

## Work on it

| Command, in `mobile/` | Does |
|---|---|
| `npm ci` | Fetches the two libraries, once |
| `bash build.sh` | Builds the game into `mobile/www`. Needs Emscripten, ffmpeg and Pillow |
| `bash test/build.sh` | Builds the rules with a computer player, for the two tests below |
| `node test/look.js <folder> hangar mission:3:boss` | Takes pictures of any screen, mission or boss. Needs Playwright |
| `node test/touch.js <folder>` | Plays with finger touches on a phone and a tablet shape |
| `node test/restart.js` | Restarts and leaves a mission at every kind of moment, and checks that the controls or the talk are there |
| `node test/glare.js 1 2 3 4 5 6` | Plays each mission in Ultra and fails if white light hides the picture |

## Speed

Settings has three choices under **Graphics**:

| | For | What it does |
|---|---|---|
| Smooth | Older or hot phones | A softer picture with less scenery |
| Normal | Most phones. A new game starts here | Up to 1000 lines |
| Ultra | Strong phones | The screen's full sharpness, up to 1440 lines, with smooth edges, shadows, sparks and debris, explosions that light up ships, a lens flare and dust rushing past |

In each one, the app lowers its sharpness when pictures take too long and raises it again when there is room. If Ultra is still too slow at 720 lines, it also gives up the smooth edges. Settings and the pause screen show what is being drawn and how many pictures a second.

The owner's Samsung S23 runs Normal smoothly, and the owner likes the look of Ultra on it. Its speed in Ultra has not been noted yet. A virtual phone has no graphics chip, so speed can only be judged on a real one.

## Before the Play Store

`mobile/android/test.keystore` is a public key for test builds. Anyone can sign with it, so never use it for the store. The finished game needs its own private key, kept outside this repository, and its own package name without `.test`.
