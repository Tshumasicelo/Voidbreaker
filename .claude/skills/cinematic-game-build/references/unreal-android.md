# Unreal and Android

Versions change. Look up Epic's "Android Development Requirements" page for the engine version in use, and follow the editor if it disagrees with these notes.

## A project that others can open

- Put game rules in plain C++ files without engine headers, and set `bUseUnity = false` if they have private helpers with the same names.
- Data read at run time from `Content/Data` must be added to the staged directories, or the phone build cannot find it.
- Assets that are only loaded by name are left out of a package. List their folder under "Additional Asset Directories to Cook".
- Generated assets can be built by `Content/Python/init_unreal.py` when the editor starts. Skip that in unattended runs. Report each failure and carry on, so that one bad file cannot stop the rest.
- Ignore `Binaries`, `Intermediate`, `Saved`, `DerivedDataCache` and generated content in git.

## When Unreal is not available to you

Check scripts and code against stand-ins if you like, but say clearly that this is not a build. Tell the user to expect a few errors and to paste them.

## First build on the PC

1. Open the `.uproject` file and choose **Yes** when Unreal offers to rebuild.
2. If it fails, right-click the `.uproject`, choose **Generate Visual Studio project files**, open the `.sln` and build there to see the errors.
3. Wait for imports and shaders, then press **Play**.

## Phone, once the PC version runs

1. **Tools:** Platforms > SDK Management > Android > Install SDK. Accept the licences and restart the PC.
2. **Project:** Project Settings > Platforms > Android. Press **Configure Now** and **Accept SDK License** if they are shown.
3. **Phone:** tap Build number seven times in About phone, then turn on USB debugging in Developer options.
4. **Play:** connect the cable and pick the phone in the Platforms menu. The first time is slow.
5. **APK:** Platforms > Android > Package Project. Install it with the `Install_` file that is made beside the APK.

## Keep a phone fast

- Draw calls matter most. Models with many materials are expensive. Merge parts and share materials.
- Large see-through surfaces cost more than many triangles.
- One moving light and one captured sky are enough. Avoid shadows except for one hero object.
- Pool shots and effects. Do not create and destroy them during play.
- Measure with `stat unit` in a busy fight. 16.7 ms is 60 frames per second.
- Give the player's thumbs room: buttons of at least 80 units on a 720-high layout, inside the safe zone, with a left-handed option.

Never put signing keys or passwords in the repository.
