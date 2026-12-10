@echo off
setlocal
echo === GD Replay Studio (Geode Mod) Build Script ===

for /d %%D in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\Kitware.CMake*") do (
    for /d %%B in ("%%D\cmake-*") do (
        if exist "%%B\bin\cmake.exe" set "PATH=%%B\bin;%PATH%"
    )
)
if exist "%LOCALAPPDATA%\Microsoft\WinGet\Links\cmake.exe" (
    set "PATH=%LOCALAPPDATA%\Microsoft\WinGet\Links;%PATH%"
)
if exist "C:\Program Files\CMake\bin\cmake.exe" (
    set "PATH=C:\Program Files\CMake\bin;%PATH%"
)

where cmake

where geode >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Geode CLI is not installed or not in PATH.
    echo Please restart PowerShell or install Geode CLI first.
    pause
    exit /b 1
)

cd /d "%~dp0"
geode build
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed. Check Visual Studio C++ Build Tools and GEODE_SDK.
    pause
    exit /b 1
)

echo.
echo [SUCCESS] Build finished! Check the build folder or your GD geode\mods folder.
pause
