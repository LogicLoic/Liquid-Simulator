@echo off
setlocal
cd /d "%~dp0"

g++ --version >nul 2>&1
if errorlevel 1 (
    echo g++ introuvable ! Ajoutez MinGW dans votre PATH.
    pause
    exit /b 1
)

mingw32-make --version >nul 2>&1
if errorlevel 1 (
    echo mingw32-make introuvable ! Ajoutez MinGW dans votre PATH.
    pause
    exit /b 1
)

if not exist "build" mkdir "build"
set "AS_PATH="
g++ -print-prog-name=as > "build\as-path.tmp"
if errorlevel 1 (
    echo Impossible de localiser l'assembleur MinGW !
    pause
    exit /b 1
)
set /p AS_PATH=<"build\as-path.tmp"
del "build\as-path.tmp"
set "AS_PATH=%AS_PATH:/=\%"
if not defined AS_PATH (
    echo Impossible de localiser l'assembleur MinGW !
    pause
    exit /b 1
)
set "TOOL_DIR=%AS_PATH:~0,-7%"

if not defined NUMBER_OF_PROCESSORS set NUMBER_OF_PROCESSORS=1
set "BUILD_JOBS=%NUMBER_OF_PROCESSORS%"
if %BUILD_JOBS% GTR 4 set BUILD_JOBS=4
if not exist "build\obj\class\GUI" mkdir "build\obj\class\GUI"
if errorlevel 1 (
    echo Impossible de creer le dossier de compilation !
    pause
    exit /b 1
)

mingw32-make -j%BUILD_JOBS% TOOL_DIR="%TOOL_DIR%"
if errorlevel 1 (
    echo Erreur de compilation !
    pause
    exit /b 1
)

echo Compilation terminée avec succès !
pause