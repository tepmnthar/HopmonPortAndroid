# Hopmon for Android 1.0.0

The test build targets ARM64 devices running Android 8.0 or later with OpenGL ES 3.0. It supports either landscape orientation, physical controllers and optional touch controls. The Android interface defaults to English. Select Simplified Chinese in Language to translate Android screens. The original game artwork stays in English.

## Install and import

1. Copy Hopmon-Android-1.0.0-arm64-test.apk and your original Hopmon_v2.0_Win_Preinstalled_EN.zip to the device. Keep the ZIP compressed.
2. Install the APK and open Hopmon Test. Without a physical gamepad, first enable Virtual controller in Touch Controls. Open Game Files, tap Choose ZIP and select the original English archive. The app receives access only to the selected document.
3. After verification the app installs the files in HopmonData inside its sandbox. The ZIP can be moved or stored offline for future repairs.
4. Choose START on the title and stage screens. Collect the crystals, return to the star platform and release the directional controls until the transfer completes.

The original ZIP is 2,650,145 bytes and has SHA-1 be9d5f02c37ff0b245b00041e3f8818902794b2f. The name can change. Repacking the ZIP changes its checksum. The APK excludes the original executable, textures, models, maps and sound. The app verifies 136 installed resources on startup and supports re-import after damage.

The test ID is `org.hopmon.port.test`. Builds 0.2.1 through 1.0.0 use the same local test certificate for upgrades. Versions 0.1.0 and 0.2.0 can coexist with this test app. Separate installs have separate progress, files and preferences. The production ID `org.hopmon.port` matches 0.1.0. Changing the signing certificate prevents a normal in-place upgrade from that build. Keep the older install and progress until migration is planned.

## Touch controls

- Long-press the launcher icon and choose Settings. Go to Touch Controls to enable the virtual controller. The default is off.
- On the title and stage screens, navigate with the D-pad, use the check mark to confirm and the back arrow to cancel. Original menu artwork ignores direct taps. Android settings and the pause menu accept direct taps.
- Slide on the D-pad to change direction. Tap the lower-right crosshair to fire. Hold the camera button and use the D-pad to adjust the view. Tap the upper-right pause icon to pause. The energy meter moves under the stage information while touch controls are enabled. A physical controller can be used at the same time.
- Open the position editor below the button size option. Drag the D-pad as a unit. Fire, camera and pause move independently. Overlapping placements revert on release. Tap empty space to toggle the toolbar. Cancel or Back discards edits. Save commits the current layout, including a reset. Positions stay locked during play.
- All display modes use the same layout. Controls use the available window, density, cutouts and gesture margins. Positions are stored relative to the available area.
- Game Files includes browser links to Old Games Download and Saito Games. The official site's current archive compatibility is unverified. Local import always checks the original ZIP.
- Credits lists the original team, port dependencies, licenses, package ID and version. See the [Play! integration notes](android/PLAY.md) for the touch controller source and modifications.

## Controller and settings

| Action | Control |
| --- | --- |
| Move or navigate | D-pad or left stick |
| Confirm or skip intro | A or Start |
| Back in menus | B, Select or Android Back |
| Fire | A by default, optionally B |
| Camera | Hold the other action button and use the D-pad |
| Pause or resume | Start |
| Open pause menu | Select or Android Back |

Pause offers Resume, Restart, Stage Select and Settings. Restart and Stage Select require confirmation. Disconnecting a controller or switching apps pauses play. Returning from settings leaves the game paused with its current state. After a process restart the game restores the unlocked stages and selected stage. Uninstalling or clearing app data removes files, settings and progress.

The launcher shortcut and pause menu open the same settings screen. Game Files shows status during play. Display offers Adaptive, Original 640x480, 1:1, 4:3, 16:9 and an optional frame-rate counter. The controller setting changes the fire button during play. Menu confirmation stays on A and Back stays on B. Audio has independent MIDI music and sound effect switches.

## Local build

The offline Windows build requires Python 3.10+, a JDK supporting Java 17, Android SDK Platform 36, Build Tools 36.0.0, NDK 28.2.13676358 and the SDK's CMake 3.22.1 package. Set ANDROID_HOME to the SDK directory. Use JAVA_HOME or put the JDK tools on PATH. Both the Java and native SDL sources come from the [bundled archive](third_party/README.md).

From the repository root, run the following commands. The first produces the ARM64 test APK under `build/android`. It creates a local debug key on first use. Keep that key to install updates. Production signing material stays outside this repository.

```powershell
python -B tools/build_android.py
python -B tools/check_android.py
python -B tools/test_touch.py
```

The offline builder keeps its stage, native build, caches and test key in `build/android-work` by default. Set HOPMON_BUILD_ROOT to a persistent writable ASCII path if the checkout contains non-ASCII characters. The checkout and toolchain may be on different drives. HOPMON_JDK overrides JAVA_HOME. Optional machine-specific settings in the ignored `android/local.properties` use forward slashes and paths relative to the android directory or absolute paths.

| Local key | Purpose |
| --- | --- |
| sdk.dir | Android SDK when ANDROID_HOME and ANDROID_SDK_ROOT are unset |
| hopmon.buildRoot | Work directory when HOPMON_BUILD_ROOT is unset |
| hopmon.jdk | JDK for Python scripts when HOPMON_JDK is unset |

For Android Studio, open the android project. The optional Gradle build uses the same bundled SDL and notices. Run `gradlew.bat :app:assembleDebug` there with a compatible JDK and the SDK configured. Gradle may need to download its own distribution and Android Gradle plugin.

## Verification and device checks

- The test package targets API 35 with minimum API 26. Checks cover v2/v3 signatures, ARM64, 16 KB ZIP and ELF segment alignment, launch activity, settings shortcut, JNI exports and bundled files. The manifest requests no extra permissions.
- Host JVM tests exercise pointer dispatch, state and hit testing using simulated Android framework calls. The matrix covers nine window and density combinations, three inset conditions, five display modes and three button sizes. Checks cover all four controls, padding, overlaps, multitouch, dragging, cancellation, reset, persistence and layout consistency across modes.
- Settings tests use a local file adapter for language defaults, touch defaults, size persistence and migration from nine pairs of legacy sizes. The [input](tests/input.cpp) and [viewport](tests/viewport.cpp) CTest targets check input transitions, combinations, release handling and the energy meter.
- Earlier JNI import checks rejected a modified archive, extracted 136 files, decoded all 45 stages and verified repeated import. Desktop OpenGL and ANGLE OpenGL ES 3.0 checks covered all five display modes and a stage one replay. The replay took 6,505 ticks, fired eight shots and delivered all four crystals. Other stages have no full manual playthrough.
- [Renderer regressions](docs/graphics.md) cover desktop OpenGL and the optional ANGLE backend. Check launcher behavior, cutouts, lifecycle, touch input, controller mapping and audio on an Android device.

The original game and assets belong to Saito Games. This is an unofficial port.
