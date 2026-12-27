# Hopmon

An unofficial port of Saito Games' Hopmon 2.0 for Android and Windows, built with SDL3 and OpenGL.

## Getting started

**Game files are not included.** On first launch, select your original
`Hopmon_v2.0_Win_Preinstalled_EN.zip` without unpacking it. You only need the ZIP for import or repair.

### [Android](ANDROID.md)

Requires Android 8.0 or later, ARM64 and OpenGL ES 3.0.

Use a gamepad or enable **Touch Controls → Virtual controller** before starting.
Import the archive under **Game Files → Choose ZIP**.
Long-press the app icon to reopen **Settings**.

### [Windows x64](WINDOWS.txt)

Extract the portable build to a writable folder and run `Hopmon-SDL3.exe`.
Click **Browse** to select the archive, choose a resolution and display mode, then click **Play**.
Use a keyboard or gamepad.

## Build

[SDL3 and miniz](third_party/README.md) are included. Both platforms build without game files.

- **Android** — Open `android/` in Android Studio or follow the [command-line build guide](ANDROID.md#local-build).
- **Windows** — Install Visual Studio Build Tools with MSVC x64, the Windows SDK, CMake 3.22+ and Ninja.
  Run `.\build-windows.cmd` from the repository root. The executable and SDL3 DLL are in `build/`.
  To create the portable ZIP, run `python -B tools/package.py` with Python 3.10+.
