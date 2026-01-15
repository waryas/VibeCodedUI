# WLib - Ultra-Optimized D3D11 Drawing Library

A high-performance, single-header Direct3D 11 drawing library designed for minimal draw calls and maximum throughput. The library uses triple-buffered persistent mapping and achieves a single draw call per frame for all shapes and text.

## Table of Contents

- [Features](#features)
- [Requirements](#requirements)
- [Quick Start](#quick-start)
- [API Reference](#api-reference)
  - [Initialization](#initialization)
  - [Frame Management](#frame-management)
  - [Color](#color)
  - [Basic Shapes](#basic-shapes)
  - [Extended Shapes](#extended-shapes)
  - [Text Rendering](#text-rendering)
  - [Gradients and Effects](#gradients-and-effects)
  - [Clipping](#clipping)
  - [Settings](#settings)
  - [Diagnostics](#diagnostics)
- [Constants](#constants)
- [Performance Tips](#performance-tips)
- [Architecture](#architecture)

---

## Features

- **Single Draw Call**: All shapes and text rendered in one GPU draw call per frame
- **Triple Buffering**: Persistent mapped vertex buffers eliminate CPU/GPU sync stalls
- **Unified Pipeline**: Single vertex/pixel shader pair handles all primitives
- **Dynamic Font Atlas**: 2048x2048 mega-atlas with on-demand glyph rasterization
- **GPU-Accelerated Clipping**: Up to 15 stacked clip regions without CPU-side geometry clipping
- **Anti-Aliasing**: Coverage-based AA for shapes, ClearType-quality text rendering
- **UTF-8 Support**: Full Unicode text rendering including emoji (via Segoe UI Emoji fallback)
- **Zero Dependencies**: Single header, uses only Windows SDK and D3D11

---

## Requirements

- Windows OS
- Direct3D 11 capable GPU
- `d3dcompiler_47.dll` (ships with Windows 10+)
- C++11 or later

---

## Quick Start

```cpp
#include "d3d11wlib.h"

MinimalD3D11::Context draw;

// Initialize with your D3D11 objects
draw.Init(device, context, swapChain);

// Main loop
while (running) {
    draw.BeginFrame();  // Clears screen, handles resize

    draw.DrawRect(10, 10, 100, 50, MinimalD3D11::Color(255, 0, 0));
    draw.DrawText("Hello World", 50, 30, "Arial", 16, MinimalD3D11::Color(255, 255, 255));
    draw.DrawCircle(200, 100, 40, MinimalD3D11::Color(0, 255, 0));

    draw.Flush();  // Single draw call for everything
    swapChain->Present(1, 0);
}

draw.Shutdown();
```

---

## API Reference

### Initialization

#### `bool Init(ID3D11Device* device, ID3D11DeviceContext* context, IDXGISwapChain* swapChain)`

Initializes the drawing context with D3D11 resources. The library manages the render target view internally.

**Parameters:**
- `device` - D3D11 device pointer
- `context` - D3D11 immediate device context
- `swapChain` - DXGI swap chain (used to get back buffer and detect resizes)

**Returns:** `true` on success, `false` on failure

**Example:**
```cpp
MinimalD3D11::Context draw;
if (!draw.Init(device, context, swapChain)) {
    // Handle initialization failure
}
```

---

#### `void Shutdown()`

Releases all D3D11 resources created by the library. Call before destroying D3D11 device.

---

### Frame Management

#### `void BeginFrame(Color clearColor = Color(0, 0, 0, 0))`

Starts a new frame. Clears the screen, sets up the render target, resets clip stack, and handles window resize automatically.

**Parameters:**
- `clearColor` - Background clear color (default: transparent black)

**Example:**
```cpp
draw.BeginFrame(MinimalD3D11::Color(30, 30, 30));  // Dark gray background
```

---

#### `void Flush()`

Submits all queued draw commands and renders them in a **single draw call**. Call this once per frame after all drawing is complete.

**Note:** This is a blocking call that waits for the GPU if the next triple-buffer frame is still in use.

---

### Color

#### `struct Color`

RGBA color with 8 bits per channel.

**Constructors:**
```cpp
Color()                                    // Black (0, 0, 0, 255)
Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
Color(uint32_t rgba)                       // 0xAARRGGBB format
```

**Examples:**
```cpp
MinimalD3D11::Color red(255, 0, 0);
MinimalD3D11::Color semiTransparent(255, 255, 255, 128);
MinimalD3D11::Color fromHex(0xFF00FF00);  // Green with full alpha
```

---

### Basic Shapes

#### `void DrawRect(float x, float y, float w, float h, Color color)`

Draws a filled rectangle.

**Parameters:**
- `x, y` - Top-left corner position
- `w, h` - Width and height
- `color` - Fill color

---

#### `void DrawRectOutline(float x, float y, float w, float h, float thickness, Color color)`

Draws a rectangle outline.

**Parameters:**
- `x, y` - Top-left corner position
- `w, h` - Width and height
- `thickness` - Line thickness in pixels
- `color` - Outline color

---

#### `void DrawLine(float x0, float y0, float x1, float y1, float thickness, Color color)`

Draws a line between two points with anti-aliasing support.

**Parameters:**
- `x0, y0` - Start point
- `x1, y1` - End point
- `thickness` - Line thickness in pixels
- `color` - Line color

---

#### `void DrawCircle(float x, float y, float radius, Color color, int segments = 32)`

Draws a filled circle with anti-aliased edges.

**Parameters:**
- `x, y` - Center position
- `radius` - Circle radius
- `color` - Fill color
- `segments` - Number of segments (auto-calculated if 32, based on radius)

---

#### `void DrawCircleOutline(float x, float y, float radius, float thickness, Color color, int segments = 32)`

Draws a circle outline with anti-aliasing.

**Parameters:**
- `x, y` - Center position
- `radius` - Circle radius (to centerline of stroke)
- `thickness` - Outline thickness
- `color` - Outline color
- `segments` - Number of segments

---

### Extended Shapes

#### `void DrawRoundedRect(float x, float y, float w, float h, float radius, Color color)`

Draws a filled rectangle with rounded corners.

**Parameters:**
- `x, y` - Top-left corner position
- `w, h` - Width and height
- `radius` - Corner radius (clamped to half of smallest dimension)
- `color` - Fill color

---

#### `void DrawRoundedRectOutline(float x, float y, float w, float h, float radius, float thickness, Color color)`

Draws a rounded rectangle outline.

---

#### `void DrawTriangle(float x0, float y0, float x1, float y1, float x2, float y2, Color color)`

Draws a filled triangle.

**Parameters:**
- `x0, y0`, `x1, y1`, `x2, y2` - Triangle vertex positions
- `color` - Fill color

---

#### `void DrawTriangleOutline(float x0, float y0, float x1, float y1, float x2, float y2, float thickness, Color color)`

Draws a triangle outline using three lines.

---

#### `void DrawPolygon(float centerX, float centerY, float radius, int sides, Color color)`

Draws a regular polygon (pentagon, hexagon, etc.).

**Parameters:**
- `centerX, centerY` - Center position
- `radius` - Distance from center to vertices
- `sides` - Number of sides (minimum 3)
- `color` - Fill color

---

#### `void DrawPolygonOutline(float centerX, float centerY, float radius, int sides, float thickness, Color color)`

Draws a regular polygon outline.

---

#### `void DrawPie(float x, float y, float radius, float startAngle, float endAngle, Color color, int segments = 32)`

Draws a filled pie/wedge shape (like a pie chart slice).

**Parameters:**
- `x, y` - Center position
- `radius` - Pie radius
- `startAngle, endAngle` - Angles in radians (0 = right, PI/2 = down)
- `color` - Fill color
- `segments` - Arc smoothness

---

#### `void DrawArc(float x, float y, float radius, float startAngle, float endAngle, float thickness, Color color, int segments = 32)`

Draws an arc (partial circle outline).

**Parameters:**
- `x, y` - Center position
- `radius` - Arc radius
- `startAngle, endAngle` - Angles in radians
- `thickness` - Arc stroke thickness
- `color` - Arc color
- `segments` - Arc smoothness

---

#### `void DrawBezierCurve(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, float thickness, Color color, int segments = 32)`

Draws a cubic Bezier curve.

**Parameters:**
- `x0, y0` - Start point
- `x1, y1` - First control point
- `x2, y2` - Second control point
- `x3, y3` - End point
- `thickness` - Line thickness
- `color` - Curve color
- `segments` - Curve smoothness

---

#### `void DrawLineDashed(float x0, float y0, float x1, float y1, float thickness, float dashLength, float gapLength, Color color)`

Draws a dashed line.

**Parameters:**
- `x0, y0` - Start point
- `x1, y1` - End point
- `thickness` - Line thickness
- `dashLength` - Length of each dash in pixels
- `gapLength` - Length of each gap in pixels
- `color` - Line color

---

### Text Rendering

#### `void DrawText(const char* text, float x, float y, const char* fontName, int fontSize, Color color, Color outlineColor = Color(0,0,0,0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left)`

Draws UTF-8 text with optional outline. Alias for `DrawTextA`.

**Parameters:**
- `text` - UTF-8 encoded string
- `x, y` - Text position (baseline position varies by alignment)
- `fontName` - Windows font name (e.g., "Arial", "Segoe UI")
- `fontSize` - Font size in pixels
- `color` - Text color
- `outlineColor` - Outline color (default: transparent = no outline)
- `outlineThickness` - Outline thickness in pixels
- `align` - Text alignment relative to x position

**Text Alignment Options:**
```cpp
enum class TextAlign {
    Left,    // x is left edge
    Center,  // x is center
    Right    // x is right edge
};
```

**Example:**
```cpp
// Simple text
draw.DrawText("Hello", 100, 50, "Arial", 24, Color(255, 255, 255));

// Outlined text
draw.DrawText("Outlined", 100, 100, "Arial", 32,
    Color(255, 255, 0),     // Yellow text
    Color(0, 0, 0),         // Black outline
    2.0f);                  // 2px outline

// Centered text
draw.DrawText("Centered", screenWidth/2, 200, "Arial", 20,
    Color(255, 255, 255), Color(), 0, TextAlign::Center);
```

---

#### `void DrawTextA(const char* text, float x, float y, const char* fontName, int fontSize, Color color, Color outlineColor = Color(0,0,0,0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left)`

Draws ANSI/UTF-8 text. Same as `DrawText`.

---

#### `void DrawTextW(const wchar_t* text, float x, float y, const char* fontName, int fontSize, Color color, Color outlineColor = Color(0,0,0,0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left)`

Draws wide-character (UTF-16) text. Internally converts to UTF-8.

---

#### `void DrawTextMonospace(const char* text, float x, float y, const char* fontName, int fontSize, float charWidth, Color color, Color outlineColor = Color(0,0,0,0), float outlineThickness = 0.0f)`

Draws text with fixed character spacing. Useful for code editors or when mixing characters of different widths (like emoji in monospace contexts).

**Parameters:**
- `charWidth` - Fixed width for each character cell
- Other parameters same as `DrawText`

---

#### `void DrawTextMultiColor(const char* text, float x, float y, const char* fontName, int fontSize, const Color* colors, int colorCount, Color outlineColor = Color(0,0,0,0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left)`

Draws text with per-character colors (cycles through color array).

**Parameters:**
- `colors` - Array of colors to cycle through
- `colorCount` - Number of colors in array
- Other parameters same as `DrawText`

**Example:**
```cpp
Color rainbow[] = { Color(255,0,0), Color(255,165,0), Color(255,255,0),
                    Color(0,255,0), Color(0,0,255), Color(128,0,128) };
draw.DrawTextMultiColor("Rainbow!", 100, 100, "Arial", 32, rainbow, 6);
```

---

#### `float MeasureText(const char* text, const char* fontName, int fontSize, float outlineThickness = 0.0f)`

Returns the width in pixels of the given text string.

**Returns:** Text width in pixels

---

### Gradients and Effects

#### `void DrawRectGradient(float x, float y, float w, float h, Color topColor, Color bottomColor)`

Draws a rectangle with vertical gradient (top to bottom).

---

#### `void DrawRectGradientH(float x, float y, float w, float h, Color leftColor, Color rightColor)`

Draws a rectangle with horizontal gradient (left to right).

---

#### `void DrawRectShadow(float x, float y, float w, float h, float radius, float offsetX, float offsetY, Color color)`

Draws a soft drop shadow using layered rectangles with Gaussian-like falloff.

**Parameters:**
- `x, y, w, h` - Rectangle to shadow
- `radius` - Shadow blur radius
- `offsetX, offsetY` - Shadow offset from rectangle
- `color` - Shadow color (use alpha for intensity)

**Example:**
```cpp
// Draw shadow first, then rectangle on top
draw.DrawRectShadow(100, 100, 200, 100, 15, 5, 5, Color(0, 0, 0, 100));
draw.DrawRect(100, 100, 200, 100, Color(255, 255, 255));
```

---

### Clipping

#### GPU-Accelerated Clip Rects (Recommended)

The library supports GPU-accelerated clipping with automatic intersection for nested regions.

##### `void PushClipRect(float x, float y, float w, float h)`

Pushes a clip rectangle onto the stack. All subsequent drawing is clipped to this region. Nested clips are automatically intersected.

**Maximum nesting depth:** 15 clip rects per frame

---

##### `void PopClipRect()`

Pops the current clip rectangle, restoring the previous clipping region.

---

##### `void ClearClipStack()`

Resets the clip stack (also done automatically in `BeginFrame`).

---

##### `int GetClipStackDepth() const`

Returns current clip stack nesting depth.

**Example:**
```cpp
// Create a scrollable panel
draw.PushClipRect(50, 50, 300, 200);
    // Everything here is clipped to the panel area
    draw.DrawRect(0, 0, 500, 500, Color(255, 0, 0));  // Only visible portion drawn

    // Nested clip for inner content
    draw.PushClipRect(60, 60, 100, 100);
        draw.DrawCircle(100, 100, 80, Color(0, 255, 0));
    draw.PopClipRect();

draw.PopClipRect();
```

---

#### Legacy Scissor Rect (Deprecated)

##### `void SetScissorRect(float x, float y, float w, float h)`

Sets a hardware scissor rectangle. **Deprecated** - use `PushClipRect` instead.

**Note:** Requires `Flush()` before changing the scissor rect.

---

##### `void ClearScissorRect()`

Disables the scissor rectangle.

---

### Settings

#### `void SetTextAntialiasing(bool enabled)`

Enables/disables bilinear filtering for text (smoother but slightly blurrier).

**Default:** `false` (point filtering for pixel-perfect text)

---

#### `void SetShapeAntialiasing(bool enabled)`

Enables/disables coverage-based anti-aliasing for shapes.

**Default:** `true`

---

### Diagnostics

#### `float GetVertexUsagePercent() const`

Returns vertex buffer usage as percentage (0.0 to 100.0). Useful for monitoring buffer capacity.

---

#### `uint32_t GetLastFrameVertexCount() const`

Returns the number of vertices used in the last completed frame.

---

#### `float GetScreenWidth() const`

Returns current render target width in pixels.

---

#### `float GetScreenHeight() const`

Returns current render target height in pixels.

---

## Constants

Pre-calculated math constants available in the `MinimalD3D11` namespace:

| Constant | Value | Description |
|----------|-------|-------------|
| `PI` | 3.14159265359 | Pi |
| `PI_2` | 1.57079632679 | Pi / 2 (90 degrees) |
| `PI_3_2` | 4.71238898038 | 3 * Pi / 2 (270 degrees) |
| `TAU` | 6.28318530718 | 2 * Pi (full circle) |

**Example:**
```cpp
using namespace MinimalD3D11;
draw.DrawArc(100, 100, 50, 0, PI_2, 3, Color(255, 0, 0));  // Quarter arc
draw.DrawPie(200, 100, 50, 0, PI, Color(0, 255, 0));       // Half pie
```

---

## Performance Tips

1. **Minimize Flush() calls** - Ideally call once per frame. Each Flush() triggers a draw call.

2. **Batch similar operations** - While the library handles batching automatically, keeping related draws together improves cache locality.

3. **Use clip rects sparingly** - Each unique clip region consumes one of 15 available slots per frame.

4. **Pre-warm the font atlas** - Draw all characters you'll use early to avoid frame hitches from glyph rasterization.

5. **Monitor vertex usage** - Use `GetVertexUsagePercent()` to ensure you're not approaching the ~70K vertex limit.

6. **Disable text AA for small fonts** - `SetTextAntialiasing(false)` gives sharper results for small text.

7. **Auto-segment calculation** - Leave `segments` at default (32) for circles/arcs to let the library calculate optimal smoothness.

---

## Architecture

### Triple Buffering

The library maintains three vertex buffers that rotate each frame:
- Frame N: GPU is rendering
- Frame N+1: GPU is processing
- Frame N+2: CPU is writing

This eliminates CPU/GPU synchronization stalls.

### Unified Vertex Format

All primitives (shapes and text) use the same 28-byte vertex format:

```cpp
struct UnifiedVertex {
    float x, y;           // Screen position
    float u, v;           // UV coordinates (atlas for text, distance for shapes)
    uint32_t color;       // BGRA packed color
    uint32_t outlineColor; // BGRA packed outline (text only)
    uint32_t params;      // Primitive type + clip index
};
```

### Mega-Atlas

A single 2048x2048 R8G8 texture stores all glyphs:
- R channel: Outline alpha
- G channel: Text alpha

Glyphs are rasterized on-demand using GDI with 4x supersampling and gamma-correct blending.

### GPU Clipping

Clip rectangles are uploaded to a constant buffer and tested per-pixel in the pixel shader, avoiding expensive CPU-side geometry clipping.

---

## Global Instance

A convenience global pointer is provided:

```cpp
extern MinimalD3D11::Context* g_draw;
```

You can assign your context to this for easy access throughout your application.

---

## License

This library is provided as-is for use in your projects.
