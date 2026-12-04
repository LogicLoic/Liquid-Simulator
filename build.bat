
@echo off
setlocal EnableExtensions
cd /d "%~dp0"

echo ========================================
echo       LIQUID SIMULATOR - BUILD
echo ========================================

where g++ >nul 2>&1 || (
    echo ERREUR : g++ introuvable.
    pause
    exit /b 1
)

where mingw32-make >nul 2>&1 || (
    echo ERREUR : mingw32-make introuvable.
    pause
    exit /b 1
)

where ntldd >nul 2>&1 || (
    echo ERREUR : ntldd introuvable.
    echo Installez mingw-w64-ucrt-x86_64-ntldd.
    pause
    exit /b 1
)

if not exist "build" mkdir "build"

set "AS_PATH="
for /f "delims=" %%A in ('g++ -print-prog-name^=as') do set "AS_PATH=%%A"

if not defined AS_PATH (
    echo ERREUR : assembleur introuvable.
    pause
    exit /b 1
)

set "AS_PATH=%AS_PATH:/=\%"
set "TOOL_DIR=%AS_PATH:~0,-7%"

if not defined NUMBER_OF_PROCESSORS set NUMBER_OF_PROCESSORS=1
set "BUILD_JOBS=%NUMBER_OF_PROCESSORS%"
if %BUILD_JOBS% GTR 4 set "BUILD_JOBS=4"

echo.
echo [1/3] Compilation...

mingw32-make -j%BUILD_JOBS% TOOL_DIR="%TOOL_DIR%"
if errorlevel 1 (
    echo ERREUR : compilation echouee.
    pause
    exit /b 1
)

if not exist "LiquidSimulator.exe" (
    echo ERREUR : LiquidSimulator.exe introuvable.
    pause
    exit /b 1
)

echo.
echo [2/3] Preparation du dossier release...

if exist "release" rmdir /s /q "release"
mkdir "release"

copy /y "LiquidSimulator.exe" "release\LiquidSimulator.exe" >nul
copy /y "class\MapCuda.cu" "release\MapCuda.cu" >nul


echo.
echo [3/3] Collecte des DLL...

ntldd -R "LiquidSimulator.exe" > "build\dependencies.txt"

if errorlevel 1 (
    echo ERREUR : impossible d'analyser les dependances.
    pause
    exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -Command "$dest = Join-Path (Get-Location) 'release'; $lines = Get-Content 'build\dependencies.txt'; foreach ($line in $lines) { if ($line -match '^\s*(\S+\.dll)\s*=>\s*(\S+)') { $name = $Matches[1]; $source = $Matches[2]; if ($source -match 'not found') { Write-Host ('DLL introuvable : ' + $name); exit 1 }; if ($source -match '^[A-Za-z]:\\' -and (Test-Path $source)) { if ($source -notmatch '\\Windows\\System32\\' -and $source -notmatch '\\Windows\\SysWOW64\\') { Copy-Item $source (Join-Path $dest $name) -Force } } } }"

if errorlevel 1 (
    echo ERREUR : collecte des DLL echouee.
    pause
    exit /b 1
)


echo.
echo Creation de l'archive ZIP...

if exist "Liquid-Simulator-Windows-x64.zip" del /q "Liquid-Simulator-Windows-x64.zip"

powershell -NoProfile -Command ^
"Compress-Archive -Path 'release\*' -DestinationPath 'Liquid-Simulator-Windows-x64.zip' -Force"

if errorlevel 1 (
    echo ERREUR : creation du ZIP echouee.
    pause
    exit /b 1
)

echo.
echo ========================================
echo BUILD ET PACKAGING TERMINES !
echo.
echo Dossier : release\
echo Archive : Liquid-Simulator-Windows-x64.zip
echo ========================================
pause
