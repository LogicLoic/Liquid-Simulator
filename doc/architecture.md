# Architecture

[Documentation index](README.md)

## Runtime structure

```text
main.cpp
  Main
    Map
      Pixel[1100][800]
    Brush
    Panel
      GUI controls
    Emitter[]
    SFML texture/sprite
```

## Main loop

`main.cpp` constructs `Main(1100, 800)`. `Main` owns the SFML window and enters
`Loop`.

Each loop iteration:

1. Poll window events and update control state.
2. Consume save, load, image, and clear requests.
3. Add pending emitter placements.
4. Update hovered-pixel information.
5. Advance the map according to Play/Step state.
6. Advance emitters.
7. Apply drag brush operations.
8. Convert the map to RGBA frame pixels.
9. Upload the texture and draw the panel.

## `Main`

`Main` coordinates all systems:

- Owns `Map`, `Panel`, `Brush`, and emitters.
- Creates the SFML window and texture.
- Handles native Windows file dialogs.
- Serializes and validates `.lsim` files.
- Quantizes and imports images.
- Maintains frame count and simulation accumulation.

## `Map`

`Map` owns current and next grids. `Update` parallelizes over rows with OpenMP.

For every non-wall destination pixel:

1. Count each non-wall neighbor that can be reached in the 3 x 3 neighborhood.
   Diagonal movement is blocked when either adjoining cardinal cell is a wall.
2. `Pixel::ExpandCalculate` divides the source amount among itself and its
   reachable neighbors. The **Flow blend** setting weights those shares by
   `1 + strength * cos(angle difference)`, with strength scaled from 0 to 0.75.
   At 0, all reachable cells receive equal shares. Angles are in radians,
   measured from +X toward +Y.
3. Group received amounts by exact SFML color and accumulate their incoming
   direction vectors.
4. Total opposing liquid colors, retain the strongest liquid, and update the
   pixel angle from the winning liquid's weighted incoming flow. If the
   resultant is balanced, leave the pixel directionless so initial liquid
   expands symmetrically instead of inheriting an arbitrary default heading.
5. Write the target amount, color, and direction to `pixels_next`.

The two grids swap after the complete pass. Walls are copied as fixed gray
pixels and never receive liquid.

This is a coarse cellular-fluid approximation, not a Navier-Stokes solver.

## `Pixel`

A pixel stores:

- Liquid amount
- SFML color
- Wall state
- Optional direction angle derived from incoming flow

New liquid starts directionless; flow becomes directional only after incoming
movement establishes a net heading. Setting a pixel as a wall automatically
sets amount to zero and clears its direction.

`ExpandCalculate` builds the per-pixel expansion shares used by `Map::Update`.

## `Brush`

`Brush` applies a selected tool inside a 1--50 pixel bounding size.

Shape matching:

- Circle: Euclidean radius
- Square: Full bounding area
- Triangle: Widening row width
- Diamond: Manhattan radius
- Cross: Center row or column
- Custom: Mask from the 16 x 16 pattern

Tools set, clear, wall, or ignore pixels.

## `Emitter`

`Emitter` derives from `Unit` and stores amount, interval, elapsed time,
additional mode, and color.

`Emit(deltaTime)`:

1. Adds elapsed real time.
2. Determines the number of reached intervals.
3. Preserves the remaining fractional interval.
4. Returns the per-emission amount or multiplied amount according to mode.

`Main` applies the result to the destination pixel.

## `Panel`

`Panel` owns controls and exposes requested operations through consume methods.
This keeps event handling separate from simulation mutation.

Controls communicate with a single `GetControls` control list. Combo boxes,
liquid totals, and layout positions are recalculated as state changes.

## Rendering

`NextFrame` uses OpenMP to:

- Convert each pixel to RGBA.
- Apply the rendering threshold to alpha.
- Sum liquid amounts for totals.

The full frame is uploaded through one `sf::Texture` and rendered by one
`sf::Sprite`, instead of creating one drawable per pixel.

## Threading

OpenMP is enabled with `-fopenmp`. It is used for:

- Parallel map update rows
- Parallel frame RGBA conversion and liquid totals

The GUI and frame loop remain on the main thread.

