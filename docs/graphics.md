# Renderer regression checks

The Windows developer target `HopmonCheck` runs a deterministic stage-one replay, exercises 45 stages and captures selected frames. The player distribution omits these checks. The portable `viewport` CTest covers the real viewport math and HUD draw commands without SDL or a graphics driver.

## Desktop OpenGL

Build from the project root with a Visual Studio x64 toolchain, CMake and Ninja. In PowerShell, replace the paths below with local paths.

```powershell
$zip = "$env:USERPROFILE\Downloads\Hopmon_v2.0_Win_Preinstalled_EN.zip"
.\build-windows.cmd
python -B tools/test_display.py --data $zip
```

The test defaults to `build/HopmonCheck.exe`. Pass `--exe` to select a different developer build. Keep SDL3.dll next to each executable. The test stages a temporary installation below `build`, checks the ZIP using the game importer and removes the staged files when finished. Omit `--data` to use a copy of an existing `build/HopmonData` directory.

Geometry checks cover the viewport, centering, black bars, resize and restore, the original 640x480 render target and nearest-neighbor scaling. The test compares the centers of fixed and expanded views and checks invalid arguments. Use normal Python settings so assertions are enabled.

## OpenGL ES 3.0 through ANGLE

From a Visual Studio x64 developer PowerShell, use the bundled SDL3 sources and Khronos headers. Set ANGLE_ROOT to a matching x64 ANGLE installation with lib and bin directories. Put `libEGL.dll` and `libGLESv2.dll` beside the test executable or on the process PATH. Keep these dependencies outside the player distribution.

```powershell
$angle = $env:ANGLE_ROOT
$env:PATH = "$angle\bin;$env:PATH"
cmake -S . -B build/windows-es -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DHOPMON_GLES=ON "-DGLES_LIBRARY=$angle\lib\libGLESv2.lib"
cmake --build build/windows-es --target HopmonCheck
python -B tools/test_display.py --gles --exe build/windows-es/bin/HopmonCheck.exe --data $zip
```

The `--gles` flag sets `SDL_OPENGL_ES_DRIVER=1` in the test process. Set it manually for direct ES executable invocations to ensure SDL creates the context with the same provider as the linked GLES calls.

## Compare an earlier build

Pass `--reference-exe` with an earlier port executable that supports `--check`, `--replay` and `--import-only`. Keep the earlier executables under build/baselines/gl and build/baselines/es. Use a trusted build on the same machine and keep the backend, driver and SDL version consistent.

```powershell
python -B tools/test_display.py --reference-exe build\baselines\gl\HopmonCheck.exe --data $zip
python -B tools/test_display.py --gles --exe build/windows-es/bin/HopmonCheck.exe --reference-exe build\baselines\es\HopmonCheck.exe --data $zip
```

Each pair runs the same input tape at 1200x720 in Adaptive, Original, 4:3, 16:9 and 1:1. Each mode produces 22 BMPs including a HUD case with a partially charged weapon and multi-digit counters. The comparison checks the entire file, including alpha and headers, and reports differing names. This checks 110 frame pairs per backend, or 105 when the earlier executable predates the extra HUD frame. Pixel equality establishes consistency with the chosen port baseline. Matching the original game logic and validating Android device behavior require separate tests.
