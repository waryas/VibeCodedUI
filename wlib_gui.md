# D3D11GUI - Immediate Mode GUI Library for D3D11

A high-performance, skinnable immediate-mode GUI library built on top of [WLib](wlib.md). Designed for zero per-frame allocations and single draw call rendering.

## Table of Contents

- [Features](#features)
- [Requirements](#requirements)
- [Quick Start](#quick-start)
- [API Reference](#api-reference)
  - [Initialization](#initialization)
  - [Frame Management](#frame-management)
  - [Windows](#windows)
  - [Basic Widgets](#basic-widgets)
  - [Layout Widgets](#layout-widgets)
  - [Input Widgets](#input-widgets)
  - [Text Editor](#text-editor)
  - [Utility Functions](#utility-functions)
- [Skin System](#skin-system)
  - [Skin Structure](#skin-structure)
  - [Built-in Skins](#built-in-skins)
  - [Creating Custom Skins](#creating-custom-skins)
- [Data Structures](#data-structures)
- [Input Handling](#input-handling)
- [Performance Tips](#performance-tips)

---

## Features

- **Immediate Mode**: No retained widget state to manage - just call functions each frame
- **Single Draw Call**: All GUI elements batched into one draw call per frame (via WLib)
- **Skinnable**: 18 built-in themes with full customization support
- **Zero Per-Frame Allocations**: Pre-allocated buffers for maximum performance
- **Full Widget Set**: Buttons, checkboxes, sliders, combo boxes, color pickers, and more
- **Code Editor**: Multi-language syntax highlighting with Lua, C++, Python, JavaScript, Rust, Go, C#, Java
- **Tab System**: Organize content with tabbed interfaces
- **Nested Layouts**: Child containers, columns, groups, and indentation
- **Window Management**: Draggable, resizable windows with Z-ordering
- **DPI Scaling**: Built-in support for high-DPI displays

---

## Requirements

- Windows OS
- Direct3D 11 capable GPU
- WLib (d3d11wlib.h) - the underlying drawing library
- C++11 or later

---

## Quick Start

```cpp
#include "d3d11gui.h"

// Create contexts
MinimalD3D11::Context draw;
D3D11GUI::Context gui;

// Initialize
draw.Init(device, context, swapChain);
gui.Init(&draw, hwnd);

// Optionally set a theme
gui.SetSkin(D3D11GUI::CreateDraculaSkin());

// Main loop
while (running) {
    draw.BeginFrame();
    gui.BeginFrame();

    // Create a window
    if (gui.BeginWindow("My Window", 100, 100, 400, 300)) {
        gui.Label("Hello, World!");

        static bool enabled = false;
        if (gui.Checkbox("Enable Feature", &enabled)) {
            // Value changed
        }

        static float value = 0.5f;
        gui.SliderFloat("Value", &value, 0.0f, 1.0f);

        if (gui.Button("Click Me")) {
            // Button was clicked
        }

        gui.EndWindow();
    }

    gui.EndFrame();
    draw.Flush();
    swapChain->Present(1, 0);
}
```

---

## API Reference

### Initialization

#### `void Init(MinimalD3D11::Context* draw, HWND hwnd)`

Initializes the GUI context with a WLib drawing context and window handle.

**Parameters:**
- `draw` - Pointer to initialized WLib drawing context
- `hwnd` - Window handle for input processing

**Example:**
```cpp
D3D11GUI::Context gui;
gui.Init(&drawContext, hwnd);
```

---

#### `void SetSkin(const Skin& skin)`

Sets the active skin/theme for all GUI elements.

**Example:**
```cpp
gui.SetSkin(D3D11GUI::CreateDarkSkin());
```

---

#### `const Skin& GetSkin() const`

Returns the currently active skin.

---

### Frame Management

#### `void BeginFrame()`

Starts a new GUI frame. Must be called before any widget functions. Handles input state updates, cursor blinking, and prepares the draw queue.

---

#### `void EndFrame()`

Ends the GUI frame and renders all windows in Z-order. Call after all widget functions.

---

#### `void ProcessMessage(UINT msg, WPARAM wParam, LPARAM lParam)`

Processes Windows messages for input handling. Call from your WndProc.

**Handled Messages:**
- `WM_LBUTTONDOWN/UP` - Left mouse button
- `WM_RBUTTONDOWN/UP` - Right mouse button
- `WM_MBUTTONDOWN/UP` - Middle mouse button
- `WM_MOUSEWHEEL` - Scroll wheel
- `WM_KEYDOWN/UP` - Keyboard input
- `WM_SYSKEYDOWN/UP` - System key input (Alt combinations)
- `WM_CHAR` - Text input

**Example:**
```cpp
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    gui.ProcessMessage(msg, wParam, lParam);
    // ... rest of WndProc
}
```

---

### Windows

#### `bool BeginWindow(const char* title, float defaultX, float defaultY, float defaultW, float defaultH, bool* open = nullptr)`

Creates a draggable, resizable window. Windows remember their position and size across frames.

**Parameters:**
- `title` - Window title (also used as unique ID)
- `defaultX, defaultY` - Initial position (used only on first call)
- `defaultW, defaultH` - Initial size (used only on first call)
- `open` - Optional pointer to a bool to control visibility

**Returns:** `true` if the window is visible and should be drawn

**Example:**
```cpp
static bool showWindow = true;
if (gui.BeginWindow("Settings", 100, 100, 300, 400, &showWindow)) {
    // Window content here
    gui.EndWindow();
}
```

---

#### `void EndWindow()`

Ends the current window. Must be called if `BeginWindow` returned `true`.

---

### Basic Widgets

#### `bool Button(const char* label, float width = 0)`

Draws a clickable button.

**Parameters:**
- `label` - Button text
- `width` - Button width (0 = auto-fit to text)

**Returns:** `true` if clicked this frame

**Example:**
```cpp
if (gui.Button("Save")) {
    SaveDocument();
}

// Fixed width button
if (gui.Button("Cancel", 100)) {
    Cancel();
}
```

---

#### `bool Checkbox(const char* label, bool* value)`

Draws a checkbox with label.

**Parameters:**
- `label` - Checkbox label
- `value` - Pointer to boolean state

**Returns:** `true` if value changed this frame

**Example:**
```cpp
static bool vsync = true;
if (gui.Checkbox("VSync", &vsync)) {
    ApplyVSyncSetting(vsync);
}
```

---

#### `bool Switch(const char* label, bool* value)`

Draws an iOS-style toggle switch.

**Parameters:**
- `label` - Switch label
- `value` - Pointer to boolean state

**Returns:** `true` if value changed this frame

---

#### `bool SliderFloat(const char* label, float* value, float minVal, float maxVal)`

Draws a horizontal slider for float values.

**Parameters:**
- `label` - Slider label
- `value` - Pointer to float value
- `minVal, maxVal` - Value range

**Returns:** `true` if value changed this frame

**Example:**
```cpp
static float volume = 0.8f;
if (gui.SliderFloat("Volume", &volume, 0.0f, 1.0f)) {
    SetVolume(volume);
}
```

---

#### `bool SliderInt(const char* label, int* value, int minVal, int maxVal)`

Draws a horizontal slider for integer values.

**Parameters:**
- `label` - Slider label
- `value` - Pointer to int value
- `minVal, maxVal` - Value range

**Returns:** `true` if value changed this frame

---

#### `void ProgressBar(float fraction, float width = 0, float height = 0, const char* overlay = nullptr)`

Draws a progress bar.

**Parameters:**
- `fraction` - Progress value (0.0 to 1.0)
- `width` - Bar width (0 = use available width)
- `height` - Bar height (0 = use default)
- `overlay` - Optional text to display on bar

**Example:**
```cpp
gui.ProgressBar(0.65f, 200, 0, "65%");
```

---

#### `void Label(const char* text)`

Draws a text label using the primary text color.

---

#### `void LabelColored(const char* text, MinimalD3D11::Color color)`

Draws a text label with a custom color.

**Example:**
```cpp
gui.LabelColored("Error: File not found", MinimalD3D11::Color(255, 100, 100));
```

---

#### `void Separator()`

Draws a horizontal separator line.

---

#### `void Spacing(float height = 0)`

Adds vertical spacing.

**Parameters:**
- `height` - Amount of spacing (0 = use default widget spacing)

---

#### `void SameLine(float spacing = 0)`

Places the next widget on the same line as the previous one.

**Parameters:**
- `spacing` - Horizontal spacing between widgets (0 = use default)

**Example:**
```cpp
gui.Label("Name:");
gui.SameLine();
gui.Button("Edit");
```

---

#### `void SeparatorVertical(float height = 0)`

Draws a vertical separator (for use with `SameLine`).

---

### Layout Widgets

#### `bool BeginPanel(const char* title, bool* expanded = nullptr)`

Creates a collapsible panel/section.

**Parameters:**
- `title` - Panel title
- `expanded` - Optional pointer to control expansion state

**Returns:** `true` if panel is expanded

**Example:**
```cpp
static bool advancedExpanded = false;
if (gui.BeginPanel("Advanced Options", &advancedExpanded)) {
    gui.Checkbox("Debug Mode", &debugMode);
    gui.EndPanel();
}
```

---

#### `void EndPanel()`

Ends the current panel.

---

#### `bool BeginTabBar(const char* id)`

Begins a tab bar container.

**Parameters:**
- `id` - Unique identifier for the tab bar

**Returns:** Always `true`

---

#### `void EndTabBar()`

Ends the current tab bar.

---

#### `bool BeginTabItem(const char* label)`

Creates a tab within a tab bar.

**Parameters:**
- `label` - Tab label

**Returns:** `true` if this tab is currently selected

**Example:**
```cpp
if (gui.BeginTabBar("MainTabs")) {
    if (gui.BeginTabItem("General")) {
        gui.Label("General settings here");
        gui.EndTabItem();
    }
    if (gui.BeginTabItem("Graphics")) {
        gui.Label("Graphics settings here");
        gui.EndTabItem();
    }
    gui.EndTabBar();
}
```

---

#### `void EndTabItem()`

Ends the current tab item.

---

#### `bool BeginChild(const char* id, float width = 0, float height = 0, bool border = true)`

Creates a scrollable child container.

**Parameters:**
- `id` - Unique identifier
- `width` - Container width (0 = use available width)
- `height` - Container height (0 = use available height)
- `border` - Draw border around container

**Returns:** Always `true`

**Example:**
```cpp
if (gui.BeginChild("ScrollArea", 0, 200)) {
    for (int i = 0; i < 100; i++) {
        gui.Label("Item " + std::to_string(i));
    }
    gui.EndChild();
}
```

---

#### `void EndChild()`

Ends the current child container.

---

#### `void BeginColumns(int count, const char* id = nullptr, bool border = false)`

Begins a column layout.

**Parameters:**
- `count` - Number of columns (max 16)
- `id` - Optional unique identifier
- `border` - Draw borders between columns

---

#### `void NextColumn()`

Moves to the next column.

---

#### `void EndColumns()`

Ends the column layout.

---

#### `void SetColumnWidth(int index, float width)`

Sets the width of a specific column.

---

#### `void Indent(float width = 0)`

Increases indentation level.

**Parameters:**
- `width` - Indent amount (0 = use default indent width)

---

#### `void Unindent(float width = 0)`

Decreases indentation level.

---

#### `bool BeginGroup(const char* title)`

Creates a visual group box with a title.

**Returns:** Always `true`

---

#### `void EndGroup()`

Ends the current group.

---

#### `void Dummy(float width, float height)`

Creates an invisible spacer widget.

---

### Input Widgets

#### `bool ComboBox(const char* label, int* selectedIndex, const char* const* items, int itemCount)`

Draws a dropdown combo box.

**Parameters:**
- `label` - Widget label
- `selectedIndex` - Pointer to selected item index
- `items` - Array of item strings
- `itemCount` - Number of items

**Returns:** `true` if selection changed

**Example:**
```cpp
static int resolution = 0;
const char* resolutions[] = { "1920x1080", "2560x1440", "3840x2160" };
if (gui.ComboBox("Resolution", &resolution, resolutions, 3)) {
    ApplyResolution(resolution);
}
```

---

#### `bool ColorPicker(const char* label, float* r, float* g, float* b, float* a = nullptr)`

Draws a color picker with RGBA values as floats (0.0-1.0).

**Parameters:**
- `label` - Widget label
- `r, g, b` - Pointers to color components (0.0 to 1.0)
- `a` - Optional alpha component

**Returns:** `true` if color changed

---

#### `bool ColorPickerU8(const char* label, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* a = nullptr)`

Draws a color picker with RGBA values as bytes (0-255).

---

#### `bool KeyBind(const char* label, int* keyCode)`

Draws a keybind picker that captures keyboard input.

**Parameters:**
- `label` - Widget label
- `keyCode` - Pointer to virtual key code

**Returns:** `true` if key changed

**Example:**
```cpp
static int jumpKey = VK_SPACE;
if (gui.KeyBind("Jump", &jumpKey)) {
    SetJumpKey(jumpKey);
}
```

---

#### `bool FilePicker(const char* label, char* pathBuffer, int bufferSize, const char* filter = nullptr, bool save = false)`

Opens a native file dialog.

**Parameters:**
- `label` - Widget label
- `pathBuffer` - Buffer to store selected path (at least `MAX_PATH`)
- `bufferSize` - Size of path buffer
- `filter` - File filter (format: `"Description\0*.ext\0"`)
- `save` - `true` for save dialog, `false` for open dialog

**Returns:** `true` if file was selected

**Example:**
```cpp
static char filePath[MAX_PATH] = "";
if (gui.FilePicker("Open Script", filePath, MAX_PATH, "Lua Files\0*.lua\0All Files\0*.*\0")) {
    LoadScript(filePath);
}
```

---

#### `bool IsFilePickerBusy() const`

Returns `true` if a file picker dialog is currently open.

---

#### `bool ProcessPicker(const char* label, DWORD* selectedPid, char* processNameBuffer = nullptr, int nameBufferSize = 0)`

Draws a dropdown list of running processes.

**Parameters:**
- `label` - Widget label
- `selectedPid` - Pointer to selected process ID
- `processNameBuffer` - Optional buffer for process name
- `nameBufferSize` - Size of name buffer

**Returns:** `true` if selection changed

---

### Text Editor

#### `bool TextEditor(const char* id, TextBuffer& buffer, float height = 0)`

Draws a full-featured code editor with syntax highlighting.

**Parameters:**
- `id` - Unique identifier
- `buffer` - Reference to TextBuffer containing the text
- `height` - Editor height (0 = use available space)

**Returns:** `true` if text content changed

**Features:**
- Syntax highlighting for multiple languages
- Line numbers
- Selection with mouse and keyboard
- Copy/Paste (Ctrl+C, Ctrl+V)
- Undo/Redo (Ctrl+Z, Ctrl+Y)
- Find (Ctrl+F)
- Auto-indent
- Smooth scrolling

**Example:**
```cpp
static D3D11GUI::TextBuffer codeBuffer;
codeBuffer.language = D3D11GUI::Language::Lua;

if (gui.TextEditor("CodeEditor", codeBuffer, 400)) {
    // Text was modified
}
```

---

### Utility Functions

#### `void SetTooltip(const char* text)`

Sets a tooltip for the previously drawn widget (shown on hover).

**Example:**
```cpp
gui.Checkbox("Enable Logging", &logging);
gui.SetTooltip("Write debug information to log file");
```

---

#### `float GetContentRegionAvailWidth() const`

Returns available width in current layout region.

---

#### `float GetContentRegionAvailHeight() const`

Returns available height in current layout region.

---

#### `float GetCursorPosX() const` / `float GetCursorPosY() const`

Returns current cursor position for custom layouts.

---

#### `void SetCursorPosX(float x)` / `void SetCursorPosY(float y)`

Sets cursor position for custom layouts.

---

#### `const InputState& GetInput() const`

Returns the current input state for custom input handling.

---

## Skin System

### Skin Structure

The `Skin` struct defines all visual properties of the GUI:

```cpp
struct Skin {
    // Window colors
    MinimalD3D11::Color windowBg;
    MinimalD3D11::Color windowBgGradient;
    MinimalD3D11::Color windowBorder;
    MinimalD3D11::Color windowBorderFocused;
    MinimalD3D11::Color titleBarBg;
    MinimalD3D11::Color titleBarBgGradient;
    MinimalD3D11::Color titleText;
    MinimalD3D11::Color titleTextShadow;

    // Scrollbar colors
    MinimalD3D11::Color scrollbarBg;
    MinimalD3D11::Color scrollbarThumb;
    MinimalD3D11::Color scrollbarThumbHover;
    MinimalD3D11::Color scrollbarThumbActive;

    // Text Editor colors
    MinimalD3D11::Color editorBg;
    MinimalD3D11::Color editorText;
    MinimalD3D11::Color editorLineNumbers;
    MinimalD3D11::Color editorLineNumberBg;
    MinimalD3D11::Color editorCursor;
    MinimalD3D11::Color editorSelection;
    MinimalD3D11::Color editorCurrentLine;

    // Syntax highlighting colors
    MinimalD3D11::Color luaKeyword;
    MinimalD3D11::Color luaString;
    MinimalD3D11::Color luaNumber;
    MinimalD3D11::Color luaComment;
    MinimalD3D11::Color luaFunction;
    MinimalD3D11::Color luaOperator;
    MinimalD3D11::Color luaBuiltin;

    // Button colors
    MinimalD3D11::Color buttonBg;
    MinimalD3D11::Color buttonBgHover;
    MinimalD3D11::Color buttonBgActive;
    MinimalD3D11::Color buttonBorder;
    MinimalD3D11::Color buttonText;

    // Checkbox colors
    MinimalD3D11::Color checkboxBg;
    MinimalD3D11::Color checkboxBgHover;
    MinimalD3D11::Color checkboxBorder;
    MinimalD3D11::Color checkboxCheck;
    MinimalD3D11::Color checkboxText;

    // Switch colors
    MinimalD3D11::Color switchTrackOff;
    MinimalD3D11::Color switchTrackOn;
    MinimalD3D11::Color switchThumb;
    MinimalD3D11::Color switchThumbHover;
    MinimalD3D11::Color switchBorder;

    // Slider colors
    MinimalD3D11::Color sliderTrack;
    MinimalD3D11::Color sliderFill;
    MinimalD3D11::Color sliderThumb;
    MinimalD3D11::Color sliderThumbHover;
    MinimalD3D11::Color sliderThumbActive;

    // Progress bar colors
    MinimalD3D11::Color progressBg;
    MinimalD3D11::Color progressFill;
    MinimalD3D11::Color progressBorder;

    // Panel colors
    MinimalD3D11::Color panelBg;
    MinimalD3D11::Color panelBorder;
    MinimalD3D11::Color panelHeader;

    // Separator color
    MinimalD3D11::Color separator;

    // ComboBox colors
    MinimalD3D11::Color comboBg;
    MinimalD3D11::Color comboBgHover;
    MinimalD3D11::Color comboBorder;
    MinimalD3D11::Color comboDropdownBg;
    MinimalD3D11::Color comboItemHover;
    MinimalD3D11::Color comboItemSelected;

    // ColorPicker colors
    MinimalD3D11::Color colorPickerBorder;
    MinimalD3D11::Color colorPickerBg;

    // KeyBind colors
    MinimalD3D11::Color keyBindBg;
    MinimalD3D11::Color keyBindBgHover;
    MinimalD3D11::Color keyBindBgActive;
    MinimalD3D11::Color keyBindBorder;

    // Tab colors
    MinimalD3D11::Color tabBg;
    MinimalD3D11::Color tabBgHover;
    MinimalD3D11::Color tabBgActive;
    MinimalD3D11::Color tabBorder;
    MinimalD3D11::Color tabText;
    MinimalD3D11::Color tabTextActive;
    MinimalD3D11::Color tabUnderline;

    // Child container colors
    MinimalD3D11::Color childBg;
    MinimalD3D11::Color childBorder;

    // Group box colors
    MinimalD3D11::Color groupBg;
    MinimalD3D11::Color groupBorder;
    MinimalD3D11::Color groupTitleBg;

    // Tooltip colors
    MinimalD3D11::Color tooltipBg;
    MinimalD3D11::Color tooltipBorder;
    MinimalD3D11::Color tooltipText;

    // Text colors
    MinimalD3D11::Color textPrimary;
    MinimalD3D11::Color textSecondary;
    MinimalD3D11::Color textDisabled;

    // Metrics
    float titleBarHeight;      // Window title bar height
    float scrollbarWidth;      // Scrollbar width
    float borderRadius;        // Corner radius for rounded elements
    float borderWidth;         // Border thickness
    float lineNumberWidth;     // Editor line number gutter width
    int fontSize;              // Editor font size
    float charWidth;           // Pre-calculated character width
    float lineHeight;          // Editor line height

    // Widget metrics
    float widgetHeight;        // Standard widget height
    float widgetSpacing;       // Vertical spacing between widgets
    float widgetPadding;       // Internal padding
    float checkboxSize;        // Checkbox box size
    float sliderThumbSize;     // Slider thumb diameter
    int widgetFontSize;        // Widget label font size
    int keyBindFontSize;       // KeyBind text font size
    int progressBarFontSize;   // Progress bar text font size
    int titleFontSize;         // Window title font size
    int buttonFontSize;        // Button text font size

    // Tab metrics
    float tabHeight;           // Tab button height
    float tabPadding;          // Tab horizontal padding
    float tabSpacing;          // Space between tabs
    float tabUnderlineHeight;  // Active tab underline height

    // Layout metrics
    float indentWidth;         // Indent step size
    float childPadding;        // Child container padding
    float groupPadding;        // Group box padding
    float tooltipPadding;      // Tooltip padding

    // Fonts
    const char* fontName;      // Editor font (e.g., "Consolas")
    const char* widgetFontName; // Widget font (e.g., "Segoe UI")

    // DPI scaling
    float dpiScale;            // Scale multiplier (1.0 = 100%)

    // Helper function
    int ScaledFontSize(int baseSize) const;
};
```

---

### Built-in Skins

D3D11GUI includes 18 pre-configured skins:

| Function | Description |
|----------|-------------|
| `CreateDarkSkin()` | VSCode-inspired dark theme (default) |
| `CreateLightSkin()` | Clean light theme |
| `CreateBlueSkin()` | Cool blue/cyan gaming theme |
| `CreateHighContrastSkin()` | Accessibility-focused high contrast |
| `CreateGamingSkin()` | Purple/magenta gaming aesthetic |
| `CreateHelloKittySkin()` | Soft baby blue/pink (Cinnamoroll-inspired) |
| `CreatePastelPinkSkin()` | Soft dusty rose/mauve dark theme |
| `CreateKawaiiSkin()` | Fluffy pink/white kawaii theme |
| `CreateDraculaSkin()` | Purple/pink on dark gray |
| `CreateNordSkin()` | Arctic north-bluish colors |
| `CreateTokyoNightSkin()` | Deep blues with neon accents |
| `CreateCatppuccinSkin()` | Soothing pastel theme |
| `CreateGruvboxSkin()` | Retro groove brown/orange |
| `CreateOneDarkSkin()` | Atom One Dark colors |
| `CreateMonokaiSkin()` | Classic Monokai colors |
| `CreateSolarizedSkin()` | Ethan Schoonover's Solarized |
| `CreateMaterialDarkSkin()` | Material Design dark |
| `CreateAyuDarkSkin()` | Ayu dark theme colors |

**Example:**
```cpp
// Switch themes at runtime
if (currentTheme == 0) gui.SetSkin(D3D11GUI::CreateDarkSkin());
else if (currentTheme == 1) gui.SetSkin(D3D11GUI::CreateDraculaSkin());
else if (currentTheme == 2) gui.SetSkin(D3D11GUI::CreateNordSkin());
```

---

### Creating Custom Skins

Start from an existing skin and modify:

```cpp
D3D11GUI::Skin CreateMyCustomSkin() {
    D3D11GUI::Skin s = D3D11GUI::CreateDarkSkin();

    // Customize colors
    s.windowBg = MinimalD3D11::Color(20, 20, 30, 255);
    s.buttonBg = MinimalD3D11::Color(80, 40, 120, 255);
    s.buttonBgHover = MinimalD3D11::Color(100, 60, 140, 255);

    // Customize metrics
    s.widgetHeight = 36.0f;
    s.borderRadius = 8.0f;

    return s;
}
```

---

## Data Structures

### InputState

Current input state accessible via `GetInput()`:

```cpp
struct InputState {
    // Mouse position
    float mouseX, mouseY;
    float mouseDeltaX, mouseDeltaY;

    // Mouse buttons (Left=0, Right=1, Middle=2)
    bool mouseDown[3];      // Currently held
    bool mousePressed[3];   // Just pressed this frame
    bool mouseReleased[3];  // Just released this frame
    float scrollDelta;      // Mouse wheel delta

    // Keyboard
    char textInput[256];    // Text input buffer
    int textInputLen;       // Length of text input
    bool keyDown[256];      // Key currently held
    bool keyPressed[256];   // Key just pressed
    bool keyReleased[256];  // Key just released

    // Modifiers
    bool ctrl, shift, alt;
};
```

---

### TextBuffer

Text buffer for the code editor:

```cpp
struct TextBuffer {
    std::vector<std::string> lines;
    Language language;  // Syntax highlighting language

    // Cursor position
    int cursorLine;
    int cursorCol;

    // Selection
    int selStartLine, selStartCol;
    int selEndLine, selEndCol;
    bool hasSelection;

    // Scroll position
    float scrollY, scrollTargetY, scrollX;

    // Methods
    void Clear();
    void SetText(const char* text);
    std::string GetText() const;
    int GetLineCount() const;
};
```

**Supported Languages:**
```cpp
enum class Language : uint8_t {
    None,
    Lua,
    Cpp,
    Python,
    JavaScript,
    Rust,
    Go,
    CSharp,
    Java
};
```

---

### TokenType

Syntax token types for highlighting:

```cpp
enum class TokenType : uint8_t {
    Default,
    Keyword,
    String,
    Number,
    Comment,
    Function,
    Operator,
    Builtin,
    Preprocessor,
    Type
};
```

---

## Input Handling

### Message Processing

Forward Windows messages to the GUI in your WndProc:

```cpp
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Process GUI input first
    gui.ProcessMessage(msg, wParam, lParam);

    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
```

### Checking Input State

```cpp
const D3D11GUI::InputState& input = gui.GetInput();

// Check if mouse button was just pressed
if (input.mousePressed[0]) {
    // Left click started
}

// Check if key is held
if (input.keyDown[VK_CONTROL] && input.keyPressed['S']) {
    // Ctrl+S pressed
}

// Check modifiers
if (input.ctrl && input.shift) {
    // Ctrl+Shift held
}
```

---

## Performance Tips

1. **Avoid creating/destroying widgets each frame** - The library handles this, but consistent widget calls improve cache locality.

2. **Use BeginChild for scrollable content** - Rather than rendering thousands of items, wrap them in a child container.

3. **Batch similar widgets** - Group similar widget types together when possible.

4. **Monitor with GetInput()** - Check input state directly rather than relying solely on widget return values for complex interactions.

5. **Use appropriate skins** - Simpler skins (fewer gradients) render slightly faster.

6. **Pre-load fonts** - The first frame rendering text may be slower due to font atlas generation.

7. **Window count** - Keep window count reasonable (under 10) for optimal Z-order management.

8. **TextEditor performance** - For very large files (10K+ lines), consider using the visible line culling that's built in.

---

## License

This library is provided as-is for use in your projects.
