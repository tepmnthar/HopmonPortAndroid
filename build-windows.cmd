@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "TEMP=%CD%\build"
set "TMP=%TEMP%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
set "VSLANG=1033"
if defined VSROOT goto init
if defined VSCMD_VER if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto configure
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" goto missing
for /f "usebackq tokens=*" %%v in (`"%FINDER%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
if not defined VSROOT goto missing
:init
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
:configure
cd /d "%~dp0"
set "VSCMAKE=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake"
if exist "%VSCMAKE%\CMake\bin\cmake.exe" set "PATH=%VSCMAKE%\CMake\bin;%VSCMAKE%\Ninja;%PATH%"
cmake -S . -B build\windows -G Ninja -DCMAKE_BUILD_TYPE=Release %*
if errorlevel 1 exit /b 1
if not defined CMAKE_BUILD_PARALLEL_LEVEL set "CMAKE_BUILD_PARALLEL_LEVEL=6"
cmake --build build\windows
if errorlevel 1 exit /b 1
for %%f in (Hopmon-SDL3.exe SDL3.dll) do (
    copy /y build\windows\bin\%%f build\ >nul
    if errorlevel 1 exit /b 1
)
if exist build\windows\bin\HopmonCheck.exe copy /y build\windows\bin\HopmonCheck.exe build\ >nul
exit /b %errorlevel%
:missing
echo Install MSVC x64 and CMake tools or use an x64 Developer Command Prompt. 1>&2
exit /b 1
