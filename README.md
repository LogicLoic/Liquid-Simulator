# Liquid Simulator

## Build and performance

Run `build.bat` to build with `-O3` and OpenMP enabled. It compiles source files
in parallel and reuses object files, so subsequent builds only recompile changed
files and relink when needed. The simulation update and pixel conversion use
multiple CPU threads, while the frame is uploaded and drawn as a single texture
instead of hundreds of thousands of individual points.

```mermaid
---
title: Liquid Simulator
---
classDiagram
    class Main{
        -map : Map
        -brush : Brush
        -panel : Panel

        +Main(width : unsigned int, height : unsigned int)
        ~Main()
        +NextFrame(window : sf::RenderWindow) void
        +Event(window : sf::RenderWindow, isDragging : bool)
        +Loop(window : sf::RenderWindow, width : unsigned int, height : unsigned int)
    }

    class Map{
        -width : int
        -height : int
        -pixels : vector< vector< Pixel>>
        -units : vector< Unit>
        
        +Map(width : int, height : int)
        ~Map()
        +Update() void
        +GetTotalAmount() double
        +GetPixels() vector< vector< Pixel>>
    }

    class Pixel{
        -amount : double
        -direction : double
        -color : sf::Color
        -Wall : bool

        +Pixel()
        ~Pixel()
        +GetAmount() double
        +SetAmount(amount : double) void
        +GetColor() sf::Color
        +SetColor(color : sf::Color, transparency : double) void
        +Expand() vector<double>
        +ExpandCalculate() void
        +IsWall() bool
    }

    class Unit{
        -x : int
        -y : int

        +Unit()
        ~Unit()
        +GetCoords() vector<int>
    }

    class Emitter{
        -amount : double
        -interval : double
        -additional : bool
        -color : sf::Color

        +Emitter()
        ~Emitter()
        +Emit() void
        +GetAdditional() bool
    }

    class Brush{
        -amount : double
        -color : sf::Color
        -type : BrushType

        +Brush()
        ~Brush()
        +RefreshInfos(amount : double, color : sf::Color, type : BrushType) void
        +GetAmount() double
        +GetColor() sf::Color
        +GetType() BrushType
    } 

    class BrushType{
        <<enumeration>>
        Liquid,
        Wall,
        Erase,
        Emitter
    }

    class Panel{
        -background : sf::RectangleShape
        -width : float
        -float : xOffset

        +Panel()
        ~Panel()
        +UpdateLayout(window : sf::RenderWindow) void
        +Draw(window : sf::RenderWindow) void
        +IsInside(x : int) bool
    }

    Main *-- Map
    Map *-- Unit
    Main *-- Brush
    Map *-- Pixel
    Main *-- Panel
    Brush --> BrushType
    Emitter --|> Unit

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
