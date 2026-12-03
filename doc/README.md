# Liquid Simulator Documentation

Liquid Simulator is a desktop liquid-and-wall sandbox for Windows. It renders a
1100 x 800 simulation grid, provides a scrollable control panel, and supports
multiple liquid types, emitters, image imports, and binary save/load.

## Documentation

| Guide | Covers |
|---|---|
| [Getting started](getting-started.md) | Installation, launch, first simulation |
| [User guide](user-guide.md) | Panel controls, tools, emitters, custom brushes, images |
| [Save format](save-format.md) | `.lsim` binary format and compatibility rules |
| [Architecture](architecture.md) | Classes, frame loop, update model, rendering |
| [Build guide](build-guide.md) | Windows dependencies, build, release packaging |
| [Source reference](source-reference.md) | Files, public types, and implementation entry points |

## Quick start

1. Use `release\LiquidSimulator.exe` from the packaged release.
2. Select **Create liquid**, choose a brush shape and size, then drag in the
   simulation area.
3. Press **Stop** to pause and **Step** to advance one simulation update.
4. Use **Save** or **Load** to store or restore the complete map.

## Runtime overview

- Main window: 1100 x 800 map area.
- Control panel: 20% of the combined window width.
- Default liquid: cyan, amount `100`.
- Default brush: circle, size `5`.
- Default speed: Normal.
- Default rendering threshold: `1000`.
- Supported image formats follow SFML image loading support, including PNG,
  JPEG, BMP, and TGA.

