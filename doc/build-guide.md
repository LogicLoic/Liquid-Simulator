# Build Guide

[Documentation index](README.md)

## Automated Windows build

From the repository root, run:

```bat
build.bat
```

The script:

1. Checks `g++`, `mingw32-make`, and `ntldd`.
2. Finds the assembler/tool directory.
3. Runs MinGW Make with OpenMP.
4. Copies `LiquidSimulator.exe` to `release\`.
5. Copies runtime DLL dependencies into `release\`.
6. Creates `Liquid-Simulator-Windows-x64.zip`.

The build limit is capped at four parallel jobs.

## Manual build

```bat
mingw32-make -j4
```

The executable is linked from object files under `build\obj\`.

## Build flags

The Makefile uses:

```text
-O3
-fopenmp
-MMD -MP
```

Libraries:

- SFML Graphics
- SFML Window
- SFML System
- `user32`
- `comdlg32`

## Source discovery

The Makefile automatically includes:

```text
main.cpp
class/*.cpp
class/GUI/*.cpp
```

Header dependencies are stored in `.d` files, allowing incremental recompilation.

## Clean rebuild

Use a targeted clean of generated build output before rebuilding if object state
is stale:

```bat
del /s /q build\obj\*.o build\obj\*.d
mingw32-make -j4
```

Do not delete source files. Then regenerate the release package with
`build.bat`.

## Release contents

A complete release directory contains `LiquidSimulator.exe` and its runtime
DLLs. `Liquid-Simulator-Windows-x64.zip` distributes the release directory.

