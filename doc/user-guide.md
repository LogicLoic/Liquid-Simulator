# User Guide

[Documentation index](README.md)

## Main layout

On startup, choose the window mode. In **Windowed** mode, set the simulation
grid width and height (defaults: 1100 x 800); the window is sized to fit the
grid and its side panel. In **Full screen** mode, the grid is set automatically
to the desktop resolution, less the panel's 20% width. Grid dimensions are
limited to 8192 per side; windowed grids are also limited to 2,097,152 cells.
Canceling the prompt exits without creating the simulation.

The window can be resized. The simulation map keeps its starting resolution and
scales proportionally to fit the left 80% of the window; unused space is
letterboxed when the window's aspect ratio differs. The right panel occupies
the remaining 20% and can be scrolled with the mouse wheel.

## Liquid types

The **Liquid** combo box selects the color applied by the liquid tool.

| Action | Result |
|---|---|
| Add type | Creates a new named liquid using the current chosen color |
| Remove type | Removes the selected liquid; one liquid must remain |
| Choose color | Opens text and Windows palette color input |

Accepted color formats are:

- `R,G,B`, with each channel from 0 to 255
- `#RRGGBB`
- `0xRRGGBB`

The **Clear selected** button sets the selected liquid to zero without
removing its definition. It does not affect walls or emitters.

**Liquid totals** reports total amounts grouped by the exact liquid color.
Each entry is summed from the map and displayed to one decimal place.

## Tools

| Tool | Left-drag behavior |
|---|---|
| Create liquid | Sets a pixel to the selected amount and liquid color |
| Remove liquid | Clears the amount and wall state |
| Create wall | Blocks flow and renders the pixel gray |
| Create emitter | Places an emitter at the first clicked map position |

Right-drag behavior in the custom-brush editor is erase, not a general map
operation.

## Brush settings

**Amount** accepts a finite positive decimal value. Invalid values fall back to
`100`.

**Brush size** ranges from 1 to 50.

Available shapes:

- Circle
- Square
- Triangle
- Diamond
- Cross
- Custom

The custom shape is a 16 x 16 grid. Open **Draw custom brush**, left-drag to
enable cells, right-drag to erase cells, then choose **Use brush**.

## Playback speed

| Option | Update multiplier |
|---|---:|
| Extremely slow | 1/16 |
| Slow | 1/4 |
| Normal | 1 |
| Fast | 4 |
| Extremely fast | 16 |

At values above 1, the main loop performs additional map updates. At 1/16 or
1/4, updates run only when the fractional accumulator reaches 1.

**Step** advances exactly one update while stopped.

## Flow blend

The **Flow blend** slider controls directional expansion immediately:

- `0%` reproduces the original direction-neutral diffusion.
- `100%` uses the current direction-biased expansion.
- Intermediate values linearly blend between the two.
- Newly painted liquid begins without a preferred direction, so the first
  expansion stays centered rather than favoring an arbitrary axis.

The setting is applied on the next simulation update. When stopped, use **Step**
to see its effect.

## Pixel inspection and zoom

**Pixel under cursor** shows the current amount or `wall`.

The zoom preview tracks the cursor. The **Zoom** slider ranges from 2x to 16x
and is independent from the simulation update.

## Rendering threshold

**Max threshold** controls rendered alpha intensity:

```text
alpha = amount / max threshold
```

Values are clamped to 0--1 and converted to 8-bit alpha. The threshold does not
change the physical amount stored in the map. Invalid values fall back to
`1000`.

Walls render with fixed gray RGB and full alpha.

## Emitters

An emitter is placed by selecting **Create emitter** and left-clicking once in
the map.

| Setting | Meaning |
|---|---|
| Emitter amount | Amount delivered per emission or per emitted interval |
| Emitter interval (s) | Real-time seconds between emissions |
| Additional | Add emitted amount to the destination pixel instead of replacing it |

With **Additional** unchecked, each emission sets the destination to exactly the
emitter amount. With it checked, emission amount is added to the existing
pixel amount.

Emitters use elapsed real frame time, preserve elapsed fractional interval
state, and emit their amount once for each interval reached. **Clear emitters**
removes every emitter.

## Clearing

| Button | Effect |
|---|---|
| Clear all | Replaces every pixel with an empty pixel |
| Clear selected | Clears amounts matching the selected liquid |
| Clear emitters | Removes all emitters |

Clear operations are applied at the beginning of the next main-loop turn.

## Image import

Choose **Load image** and select PNG, JPEG, BMP, TGA, or another format supported
by the linked SFML build.

Processing:

1. Preserve image aspect ratio and center it on the map.
2. Normalize brightness to improve color quantization.
3. Use an 32 x 32 x 32 weighted RGB histogram.
4. Reduce colors to the **Image colors** setting (1--16).
5. Replace the map with generated liquid pixels.
6. Clear existing emitters.

Brightness and alpha contribute to liquid amount:

```text
amount = maximum brightness / 255 * alpha / 255 * max threshold
```

Transparent pixels remain empty.

