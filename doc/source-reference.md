# Source Reference

[Documentation index](README.md)

## Entry point

| File | Responsibility |
|---|---|
| `main.cpp` | Constructs `Main(1100, 800)` |
| `class/Main.hpp/.cpp` | Window loop, events, save/load, image import, emitters |

## Simulation

| File | Type | Responsibility |
|---|---|---|
| `class/Map.hpp/.cpp` | `Map` | Fixed grid and parallel update |
| `class/Pixel.hpp/.cpp` | `Pixel` | Amount, color, and wall state |
| `class/Unit.hpp/.cpp` | `Unit` | Grid coordinates |
| `class/Emitter.hpp/.cpp` | `Emitter` | Timed liquid emission |
| `class/Brush.hpp/.cpp` | `Brush` | Tool and shape application |

## Interface

| File | Responsibility |
|---|---|
| `class/Panel.hpp/.cpp` | Layout, controls, requests, totals, prompt dialogs |
| `class/GUI/GUIObject.hpp` | Common control interface |
| `class/GUI/ControlDrawing.hpp` | Shared text and background drawing |
| `class/GUI/Button.hpp/.cpp` | Click buttons |
| `class/GUI/CheckBox.hpp/.cpp` | Boolean checkbox |
| `class/GUI/ComboBox.hpp/.cpp` | Collapsible selection list |
| `class/GUI/Label.hpp/.cpp` | Text and status label |
| `class/GUI/RadioButtonGroup.hpp/.cpp` | Mutually exclusive options |
| `class/GUI/Slider.hpp/.cpp` | Drag-based zoom control |
| `class/GUI/SpinBox.hpp/.cpp` | Integer increment/decrement controls |
| `class/GUI/TextBox.hpp/.cpp` | Keyboard text input |

## Public constants

| Constant | Value | Location |
|---|---:|---|
| Map width | 1100 | `Main` construction |
| Map height | 800 | `Main` construction |
| Custom brush size | 16 x 16 | `Brush::CustomPatternSize` |
| Default speed | 1 update | `Panel::GetSpeedMultiplier` |
| Image color range | 1--16 | `imageColorLimit` |
| Brush size range | 1--50 | `Panel::brushSize` |
| Zoom range | 2--16 | `Panel::zoomSlider` |

## Enumerations

### `BrushType`

- `Liquid`
- `Erase`
- `Wall`
- `Emitter`

### `BrushShape`

- `Circle`
- `Square`
- `Triangle`
- `Diamond`
- `Cross`
- `Custom`

## Important entry methods

| Method | Role |
|---|---|
| `Main::Loop` | Runs the application loop |
| `Main::NextFrame` | Builds and uploads the RGBA texture |
| `Main::Event` | Polls SFML events |
| `Main::SaveMap` | Opens save dialog and writes `.lsim` |
| `Main::LoadMap` | Opens load dialog and validates `.lsim` |
| `Main::ImportImage` | Quantizes and imports an image |
| `Map::Update` | Executes one cellular update |
| `Brush::Apply` | Applies the active tool to pixels |
| `Emitter::Emit` | Calculates elapsed emission amount |
| `Panel::HandleEvent` | Routes mouse and keyboard input |

