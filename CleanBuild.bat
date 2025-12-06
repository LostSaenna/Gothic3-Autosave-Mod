@echo off
setlocal enabledelayedexpansion

echo ==========================================
echo      Gothic 3 Autosave - Clean Build
echo ==========================================

:: 1. Visual Studio Umgebung suchen
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "!VSWHERE!" (
    echo [FEHLER] vswhere.exe nicht gefunden.
    pause
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VS_PATH=%%i"
)

if "!VS_PATH!"=="" (
    echo [FEHLER] Visual Studio Installation nicht gefunden!
    pause
    exit /b 1
)

echo [INFO] Visual Studio gefunden in: !VS_PATH!

:: 2. x86 Native Tools Umgebung laden
call "!VS_PATH!\VC\Auxiliary\Build\vcvarsall.bat" x86
if errorlevel 1 (
    echo [FEHLER] Konnte x86 Umgebung nicht laden.
    pause
    exit /b 1
)

echo.
echo ==========================================
echo 3. Alte Ordner loeschen (Aufraeumen)
echo ==========================================

if exist "build" rmdir /S /Q build
if exist "thirdparty\gothic3sdk" rmdir /S /Q "thirdparty\gothic3sdk"

:: Sicherheits-Cleanup, falls mal was im Hauptordner landete
if exist "CMakeCache.txt" del /Q CMakeCache.txt
if exist "CMakeFiles" rmdir /S /Q CMakeFiles

echo.
echo ==========================================
echo 4. CMake Konfiguration (Download und Patch)
echo ==========================================
echo.

:: Die Korrektur: Alles in einer Zeile
cmake -S . -B build -A Win32
if errorlevel 1 (
    echo.
    echo [FEHLER] CMake Konfiguration fehlgeschlagen!
    pause
    exit /b 1
)

echo.
echo ==========================================
echo 5. Kompilieren (Release mit Debug Infos)
echo ==========================================
echo.

cmake --build build --config RelWithDebInfo
if errorlevel 1 (
    echo.
    echo [FEHLER] Build fehlgeschlagen!
    pause
    exit /b 1
)

echo.
echo ==========================================
echo      FERTIG! Alles erfolgreich gebaut.
echo ==========================================
pause