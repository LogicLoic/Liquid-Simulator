# Getting Started

[Documentation index](README.md)

## Requirements

### Prebuilt package

The application requires a Windows 64-bit environment and the DLL files from
`release\` beside `LiquidSimulator.exe`. Keep the package together; do not
launch the executable from the repository root unless the required DLLs are
present.

The release package is also available as
`Liquid-Simulator-Windows-x64.zip`.

### Building from source

Building requires:

- Windows
- MinGW-w64 GCC/G++
- `mingw32-make`
- OpenMP support
- SFML 3
- `ntldd` for DLL collection

See [Build guide](build-guide.md).

## Launch

Run:

```text
release\LiquidSimulator.exe
```

The window opens with the map on the left and controls on the right.

## Create a first simulation

1. Verify that **Create liquid** is selected.
2. Select a liquid in the **Liquid** combo box.
3. Set **Amount** to `100`.
4. Set **Brush size** to a visible size, such as `10`.
5. Drag the left mouse button through the map.

The liquid begins flowing immediately while the simulation is in Play mode.

## Pause and step

- **Play** resumes continuous updates.
- **Stop** pauses the simulation.
- **Step** executes one update. It is useful while paused for inspecting flow.

## Add a wall

1. Select **Create wall**.
2. Drag over the map.
3. Select **Create liquid** to resume adding liquid.

Walls remain gray and do not receive liquid.

## Save and restore

- **Save** writes a `.lsim` file.
- **Load** replaces the current map, liquids, playback state, frame number,
  and emitters with the selected save.

Save files are valid only for the fixed 1100 x 800 map dimensions.

