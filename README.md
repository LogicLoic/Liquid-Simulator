# Liquid Simulator

Full project documentation is available in [doc/README.md](doc/README.md).

## Build and performance

Run `build.bat` to build with `-O3` and OpenMP enabled. It compiles source files
in parallel and reuses object files, so subsequent builds only recompile changed
files and relink when needed. On Windows, the app compiles its simulation
kernel with the installed CUDA Toolkit at runtime and loads it on the NVIDIA
GPU; the build packages the kernel source beside the executable. No CUDA host
compiler or MSVC build tools are needed. The window title shows whether
simulation updates are running on CUDA or using the CPU fallback. Without a
usable NVIDIA driver or CUDA Toolkit, updates continue on the CPU with OpenMP.
The simulation state remains resident on the GPU between frames and is uploaded
again only after edits; multiple steps in one frame are batched before results
are transferred back. Pixel conversion uses multiple CPU threads, while the
frame is uploaded and drawn as a single texture instead of hundreds of
thousands of individual points.

```mermaid
---
title: Liquid Simulator
---
classDiagram
    direction TB

    class Main {
        -map: Map
        -texture: sf::Texture
        -sprite: sf::Sprite
        -framePixels: vector<uint8_t>
        -panel: Panel
        -brush: Brush
        -emitters: vector<Emitter>
        -pendingEmitterPlacement: bool
        -pendingEmitterPosition: sf::Vector2i
        -frameNumber: uint64_t
        +Main(width: unsigned int, height: unsigned int, fullscreen: bool)
        +~Main()
        +NextFrame(window: sf::RenderWindow): void
        +Event(window: sf::RenderWindow, isDragging: bool&): void
        +Loop(window: sf::RenderWindow, width: unsigned int, height: unsigned int): void
        -ApplyEmitter(emitter: const Emitter&, amount: double, width: unsigned int, height: unsigned int): void
        -UpdateEmitters(deltaTime: double, width: unsigned int, height: unsigned int): void
        -ClearRequestedPixels(): void
        -SaveMap(window: sf::RenderWindow): void
        -LoadMap(window: sf::RenderWindow): void
        -ImportImage(window: sf::RenderWindow): void
    }

    class Map {
        -width: int
        -height: int
        -pixels: vector<vector<Pixel>>
        -pixels_next: vector<vector<Pixel>>
        -units: vector<Unit>
        +Map(width: int, height: int)
        +~Map()
        +GetWidth(): int
        +GetHeight(): int
        +Update(): void
        +GetTotalAmount(): double
        +GetPixels(): vector<vector<Pixel>>&
    }

    class Pixel {
        -amount: double
        -direction: double
        -color: sf::Color
        -expandAmounts: array<double, 9>
        -neighborCount: int
        -Wall: bool
        +Pixel()
        +~Pixel()
        +GetAmount(): double
        +SetAmount(amount: double): void
        +GetColor(): sf::Color
        +SetColor(color: sf::Color): void
        +Expand(): const array<double, 9>&
        +SetNeighborCount(count: int): void
        +ExpandCalculate(): void
        +ExpandCalculate(neighborWeights: array<double, 9>): void
        +isWall(): bool
        +SetWall(isWall: bool): void
    }

    class Unit {
        -x: int
        -y: int
        +Unit(x: int, y: int)
        +~Unit()
        +GetCoords(): vector<int>
        +GetX(): int
        +GetY(): int
        +SetCoords(x: int, y: int): void
    }

    class Emitter {
        -amount: double
        -interval: double
        -elapsed: double
        -additional: bool
        -color: sf::Color
        +Emitter(x: int, y: int, color: sf::Color, amount: double, interval: double, additional: bool, elapsed: double = 0.0)
        +Emit(deltaTime: double): double
        +GetAmount(): double
        +GetInterval(): double
        +GetElapsed(): double
        +GetColor(): sf::Color
        +GetAdditional(): bool
    }

    class Brush {
        -amount: double
        -color: sf::Color
        -type: BrushType
        -size: int
        -shape: BrushShape
        +Brush()
        +~Brush()
        +GetAmount(): double
        +GetColor(): sf::Color
        +GetType(): BrushType
        +GetShape(): BrushShape
        +GetSize(): int
        +RefreshInfos(amount: double, color: sf::Color, type: BrushType, size: int, shape: BrushShape): void
        +Apply(map: Map, centerX: int, centerY: int): void
    }

    class BrushType {
        <<enumeration>>
        Liquid
        Erase
        Wall
        Emitter
    }

    class BrushShape {
        <<enumeration>>
        Circle
        Square
    }

    class LiquidDefinition {
        <<struct>>
        +name: string
        +color: sf::Color
    }

    class Panel {
        -font: sf::Font
        -background: sf::RectangleShape
        -width: float
        -height: float
        -xOffset: float
        -scrollOffset: float
        -contentHeight: float
        -zoomPreviewPosition: sf::Vector2f
        -zoomPreviewSize: sf::Vector2f
        -playing: bool
        -clearAllRequested: bool
        -clearSelectedRequested: bool
        -clearEmittersRequested: bool
        -frameAdvanceRequested: bool
        -saveRequested: bool
        -loadRequested: bool
        -imageLoadRequested: bool
        -liquids: vector<LiquidDefinition>
        +Panel()
        +~Panel()
        +UpdateLayout(window: sf::RenderWindow): void
        +Draw(window: sf::RenderWindow, mapTexture: const sf::Texture&, previewCenter: sf::Vector2i): void
        +HandleEvent(event: sf::Event, mousePosition: sf::Vector2i): bool
        +IsInside(x: int): bool
        +GetToolMode(): BrushType
        +GetSelectedLiquidColor(): sf::Color
        +GetLiquids(): vector<LiquidDefinition>
        +GetSelectedLiquidIndex(): size_t
        +SetLiquids(liquids: vector<LiquidDefinition>, selectedIndex: size_t): void
        +GetBrushAmount(): double
        +GetBrushSize(): int
        +GetBrushShape(): BrushShape
        +GetSpeedMultiplier(): int
        +IsPlaying(): bool
        +SetPlaying(playing: bool): void
        +GetMaxRenderingAmount(): double
        +GetImageColorLimit(): int
        +GetEmitterAmount(): double
        +GetEmitterInterval(): double
        +IsEmitterAdditional(): bool
        +ConsumeClearAll(): bool
        +ConsumeClearSelected(): bool
        +ConsumeClearEmitters(): bool
        +ConsumeFrameAdvance(): bool
        +ConsumeSaveRequest(): bool
        +ConsumeLoadRequest(): bool
        +ConsumeImageLoadRequest(): bool
        +SetPixelAmount(amount: double, isWall: bool, color: sf::Color): void
        +SetLiquidTotals(definitions: vector<LiquidDefinition>, totals: vector<double>): void
        -LayoutControls(): void
        -DrawZoomPreview(window: sf::RenderWindow, mapTexture: const sf::Texture&, previewCenter: sf::Vector2i): void
        -GetControls(): vector<GUIObject*>
        -AddLiquidFromInput(): void
        -RemoveSelectedLiquid(): void
        -UpdateValidationStatus(): void
        -ShowColorPrompt(color: sf::Color&): bool
        -ParsePositiveNumber(value: string, result: double): bool
    }

    class GUIObject {
        <<abstract>>
        #position: sf::Vector2f
        #size: sf::Vector2f
        +~GUIObject()
        +SetPosition(position: sf::Vector2f): void
        +SetSize(size: sf::Vector2f): void
        +Draw(target: sf::RenderTarget, font: sf::Font): void
        +HandleEvent(event: sf::Event, mousePosition: sf::Vector2f): bool
        #Contains(point: sf::Vector2f): bool
    }

    class Button {
        -text: string
        +Button(text: string)
        +SetText(text: string): void
    }

    class CheckBox {
        -label: string
        -checked: bool
        +CheckBox(label: string, checked: bool)
        +IsChecked(): bool
    }

    class ComboBox {
        -label: string
        -options: vector<string>
        -selectedIndex: size_t
        -expanded: bool
        +ComboBox(label: string, options: vector<string>)
        +SetOptions(options: vector<string>): void
        +GetSelectedIndex(): size_t
        +SetSelectedIndex(index: size_t): void
    }

    class Label {
        -text: string
        -color: sf::Color
        +Label(text: string)
        +SetText(text: string): void
        +SetColor(color: sf::Color): void
    }

    class RadioButtonGroup {
        -options: vector<string>
        -selectedIndex: size_t
        +RadioButtonGroup(options: vector<string>, selectedIndex: size_t)
        +GetSelectedIndex(): size_t
    }

    class Slider {
        -label: string
        -value: int
        -minimum: int
        -maximum: int
        -dragging: bool
        +Slider(label: string, value: int, minimum: int, maximum: int)
        +GetValue(): int
        -SetValueFromPosition(x: float): void
    }

    class SpinBox {
        -label: string
        -value: int
        -minimum: int
        -maximum: int
        +SpinBox(label: string, value: int, minimum: int, maximum: int)
        +GetValue(): int
    }

    class TextBox {
        -label: string
        -value: string
        -focused: bool
        +TextBox(label: string, value: string)
        +SetValue(value: string): void
        +GetValue(): string
        +LoseFocus(): void
    }

    Main *-- Map : simulation state
    Main *-- Panel : user interface
    Main *-- Brush : painting
    Main "1" *-- "0..*" Emitter : active emitters
    Map "1" *-- "0..*" Pixel : current and next grids
    Map "1" *-- "0..*" Unit : units
    Emitter --|> Unit
    Brush --> Map : applies edits to
    Brush --> BrushType : selected operation
    Brush --> BrushShape : selected shape
    Panel "1" *-- "0..*" LiquidDefinition : liquid definitions
    Panel "1" *-- "12" Button : commands
    Panel "1" *-- "1" CheckBox : emitter options
    Panel "1" *-- "2" ComboBox : selectors
    Panel "1" *-- "5..*" Label : status and totals
    Panel "1" *-- "2" RadioButtonGroup : tool and speed choices
    Panel "1" *-- "1" Slider : preview zoom
    Panel "1" *-- "2" SpinBox : numeric controls
    Panel "1" *-- "3" TextBox : numeric inputs
    Panel --> BrushType
    Panel --> BrushShape
    Button --|> GUIObject
    CheckBox --|> GUIObject
    ComboBox --|> GUIObject
    Label --|> GUIObject
    RadioButtonGroup --|> GUIObject
    Slider --|> GUIObject
    SpinBox --|> GUIObject
    TextBox --|> GUIObject

    class ColorHistogramBin {
        <<struct>>
        +weight: uint64_t
        +red: uint64_t
        +green: uint64_t
        +blue: uint64_t
    }

    class QuantizationSample {
        <<struct>>
        +color: sf::Color
        +weight: uint64_t
    }

    class ColorBox {
        <<struct>>
        +samples: vector<QuantizationSample>
        +weight: uint64_t
    }

    Main ..> ColorHistogramBin : image histogram
    Main ..> ColorBox : palette reduction
    Main ..> QuantizationSample : weighted colors
    ColorBox "1" *-- "0..*" QuantizationSample

```

## TODO List :
- [x] Init project
- [x] Code pixel
- [x] Can draw on window
- [x] Display map
- [x] Binding mouse
- [x] Animation
- [x] Expansion calculations
- [x] Brush & Global Panels
- [x] Multiple liquids management
- [x] Creating Units
- [x] Save/Load


## Panel Content :
- Combobox to choose the current type of liquid
- Buttons to add and remove types of liquid
- Button to choose a liquid color
- Spinbox to choose the image color limit from 1 to 16
- Button to import an image centered with aspect ratio preserved; brightness and transparency are encoded as liquid amounts to retain gradients
- RadioButtons for :
    - Create liquid
    - Remove liquid
    - Create wall
    - Create emitter
- Textbox for liquid amount
- Spinbox for brush size
- Combobox for brush shape
- Radiobuttons for speed
- Play / Stop buttons
- Simple text to show the current amount on the pixel under the cursor
- Zoomed cursor preview with a slider to adjust magnification
- Simple text to show the total amount of each liquid
- Clearing buttons
- Save and load buttons for the complete simulation state (`.lsim` files)
- Textbox for max threshold for rendering
- Emitter options :
    - Amount (Textbox)
    - Interval (Textbox)
    - Additional (Checkbox)
