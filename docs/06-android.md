# Putting the Unreal version on an Android phone

For the quick way, without a PC, see `07-phone-app.md`. This page is only for the Unreal project.

Do this after the game runs on the PC (`04-first-run.md`), which it did on 26 December 2026. On the owner's PC, step 1 stopped because Android Studio was not found, so the steps after it have not been tried. The version numbers come from Epic's requirements page for Unreal 5.8, linked at the end. If the editor asks for something different, follow the editor.

## Before you start

- A phone with Android 8 or later and a 64-bit processor. Most phones since about 2018 qualify.
- A USB cable that carries data. Some only charge.
- About 20 GB of free space on the PC.

## 1. Install the Android tools (once)

1. Close other programs and open the project in Unreal.
2. In the menu bar, choose **Platforms > SDK Management > Android > Install SDK**. Unreal's installer (Turnkey) fetches Android Studio if it is missing, then the SDK, NDK and Java versions it needs. Accept each licence.
3. Restart the PC, so that Unreal can find the new tools.

If Unreal says that Android Studio is not found, install it from developer.android.com, open it once so that it downloads its SDK, and try again.

What Unreal 5.8 asks for. The first list on Epic's page is older than its own set-up script, which uses SDK platform 36, build tools 36.0.0 and NDK 27.2:

| Tool | Version |
|---|---|
| Android Studio | Koala 2024.1.2 Patch 1 or newer |
| Android SDK | 36, with build tools 36.0.0 |
| NDK | 27.2.12479018 |
| Java (OpenJDK) | 21.0.3 |

## 2. Prepare the project (once)

1. Open **Edit > Project Settings > Platforms > Android**.
2. If a message says that the project is not configured for Android, choose **Configure Now**.
3. If **Accept SDK License** can be pressed, press it.

The package name, landscape mode, 64-bit build and single-file APK are already set in `Config/DefaultEngine.ini`. The app icon and the start-up picture are in `Build/Android/res`, made by `tools/make_app_art.py`.

## 3. Prepare the phone (once)

1. Open **Settings > About phone** and tap **Build number** seven times. On Samsung phones it is under **Software information**.
2. Go back, open **Developer options** (sometimes under **System**) and turn on **USB debugging**.
3. Connect the cable. The phone asks whether to trust this computer. Tick **Always allow** and accept.

## 4. Play it straight from the editor

In the menu bar, open **Platforms** and choose the phone from the list of devices. The first time takes long, often more than half an hour, because every material is prepared for the phone. Later runs are much faster.

## 5. Make an APK file to keep

1. In **Platforms > Android**, choose **Development** as the build type, then **Package Project**, and pick a folder outside the project.
2. The folder then holds an `.apk` file and a `.bat` file whose name starts with `Install_`.
3. With the phone connected, double-click the `.bat` file. Or copy the `.apk` to the phone, open it there, and allow installing from that source.

## 6. Check on the phone

| Check | If it is wrong |
|---|---|
| Moving with the left thumb and firing with the right works at the same time | `SVBTouchArea` |
| Nothing is hidden by the camera hole or round corners | `SSafeZone` in `VBHudWidget.cpp` |
| Music and effects play, and stop when the switches in Settings are off | `VBSounds.cpp` |
| Close the game and open it again: points and ships are still there | `SaveProfile` in `VBGameMode.cpp` |
| The numbers at the top right stay near 30 or above in a busy fight. The first is pictures a second | Settings, Smooth Mode. It is already on for a new game on a phone |
| The phone does not get hot in ten minutes | The same |

The frame rate is the most likely problem. Ships are made of many parts, which costs draw calls. If it is slow, send a photo of the numbers, and the parts can be merged.

## Google Play, later

Play needs a signing key, a Shipping build in the `.aab` format and Android 16 (API 36) as the target. Epic's page recommends API 35 for Unreal 5.8, so check for an update first. **Keep the signing key and its password safe and never put them in this repository.**

## Sources

- [Android development requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/android-development-requirements-for-unreal-engine)
- [Android Quick Start](https://dev.epicgames.com/documentation/unreal-engine/android-quick-start)
- [Android project settings](https://dev.epicgames.com/documentation/en-us/unreal-engine/android-settings-in-the-unreal-engine-project-settings)
