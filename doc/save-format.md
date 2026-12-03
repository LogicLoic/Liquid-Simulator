# `.lsim` Save Format

[Documentation index](README.md)

The application uses native little-endian binary values. All floating-point
values are IEEE-754 `double` values. Integers use the width declared below.

## Compatibility

- Magic: `LSIMAP01`
- Current version: `3`
- Versions 1 and 2 remain loadable.
- Version 1 pixels start directionless. Version 2 has no direction-validity
  flag, so nonzero angles are restored and zero angles are treated as neutral.
- Map dimensions: exactly 1100 x 800
- Maximum liquid definitions: 4096
- Maximum emitters: 100000
- Maximum liquid name length: 256 bytes
- Liquid names must be non-empty.
- Additional trailing bytes are rejected on load.

Loading validates dimensions and every value before replacing the live state.

## Header

| Field | Type | Description |
|---|---|---|
| magic | 8 bytes | ASCII `LSIMAP01` |
| version | uint32 | Format version |
| width | uint32 | Map width |
| height | uint32 | Map height |
| liquidCount | uint32 | Number of liquid definitions |
| selectedLiquid | uint32 | Selected liquid index |
| isPlaying | uint8 | 1 for Play, 0 for Stop |
| frameNumber | uint64 | Saved frame counter |

`liquidCount` must be greater than zero. `selectedLiquid` must refer to an
existing liquid.

## Liquid definitions

Repeat `liquidCount` times:

| Field | Type | Description |
|---|---|---|
| nameLength | uint32 | Byte length, 1--256 |
| name | bytes | Liquid name |
| red | uint8 | RGB red |
| green | uint8 | RGB green |
| blue | uint8 | RGB blue |
| alpha | uint8 | RGB alpha |

## Pixels

Repeat `width * height` times, in row-major order:

| Field | Type | Description |
|---|---|---|
| amount | double | Pixel amount |
| red | uint8 | Pixel RGB red |
| green | uint8 | Pixel RGB green |
| blue | uint8 | Pixel RGB blue |
| alpha | uint8 | Pixel alpha |
| isWall | uint8 | 0 or 1 |
| direction | double | Wave direction in radians (version 2 and later) |
| hasDirection | uint8 | Whether the angle represents incoming flow (version 3 only) |

Validation requires finite, non-negative amounts. Walls may not store an
amount. Directions must be finite and `hasDirection` must be 0 or 1. Directionless
pixels expand without a preferred angle until incoming flow establishes one.

## Emitters

| Field | Type | Description |
|---|---|---|
| emitterCount | uint32 | Number of emitters |

Repeat `emitterCount` times:

| Field | Type | Description |
|---|---|---|
| x | int32 | Grid X coordinate |
| y | int32 | Grid Y coordinate |
| red | uint8 | Emitter RGB red |
| green | uint8 | Emitter RGB green |
| blue | uint8 | Emitter RGB blue |
| alpha | uint8 | Emitter alpha |
| amount | double | Positive emission amount |
| interval | double | Positive interval in seconds |
| elapsed | double | Non-negative elapsed time |
| additional | uint8 | 0 or 1 |

Emitter coordinates must fall inside the map.

