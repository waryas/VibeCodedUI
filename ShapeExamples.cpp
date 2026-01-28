// ShapeExamples.cpp - Showcase of all d3d11wlib.h drawing functions
// Navigate with Arrow Keys or WASD, Mouse Drag, or Mouse Wheel

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <cstdio>
#include <cmath>
#include <dwmapi.h>
#include "d3d11wlib.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")

// Globals
HWND g_hwnd = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swapChain = nullptr;

// Viewport offset for scrolling
float g_offsetX = 0.0f;
float g_offsetY = 0.0f;
float g_scrollSpeed = 500.0f;

// Mouse drag state
bool g_dragging = false;
int g_lastMouseX = 0;
int g_lastMouseY = 0;

// Screen dimensions
int g_screenW = 0;
int g_screenH = 0;

// Toggle states for testing
bool g_shapeAA = true;
bool g_textAA = false;
bool g_textPixelSnap = true;

// Content dimensions (calculated based on what we draw)
const float CONTENT_WIDTH = 1800.0f;
const float CONTENT_HEIGHT = 3600.0f;

// Colors
using namespace MinimalD3D11;
const Color COL_WHITE(255, 255, 255);
const Color COL_BLACK(0, 0, 0);
const Color COL_RED(255, 80, 80);
const Color COL_GREEN(80, 255, 80);
const Color COL_BLUE(80, 150, 255);
const Color COL_YELLOW(255, 255, 80);
const Color COL_CYAN(80, 255, 255);
const Color COL_MAGENTA(255, 80, 255);
const Color COL_ORANGE(255, 165, 80);
const Color COL_PURPLE(180, 100, 255);
const Color COL_GRAY(128, 128, 128);
const Color COL_DARK(40, 40, 40);
const Color COL_LABEL(200, 200, 200);
const Color COL_SECTION(255, 200, 100);

// Helper to draw a section header
void DrawSectionHeader(float x, float y, const char* title) {
    g_draw->DrawRect(x - 5, y - 5, 350, 28, Color(50, 50, 60));
    g_draw->DrawText(title, x, y, "Segoe UI", 18, COL_SECTION);
}

// Helper to draw a label
void DrawLabel(float x, float y, const char* text) {
    g_draw->DrawText(text, x, y, "Segoe UI", 12, COL_LABEL);
}

// Draw all shape examples
void DrawShapeExamples(float ox, float oy) {
    float x = 50 + ox;
    float y = 50 + oy;
    float spacing = 120;
    float rowHeight = 180;

    // ========== RECTANGLES ==========
    DrawSectionHeader(x, y, "Rectangles");
    y += 40;

    // Filled rectangles
    g_draw->DrawRect(x, y, 80, 60, COL_RED);
    DrawLabel(x, y + 65, "Filled");

    g_draw->DrawRect(x + spacing, y, 80, 60, COL_GREEN);
    g_draw->DrawRect(x + spacing + 10, y + 10, 60, 40, COL_BLUE);
    DrawLabel(x + spacing, y + 65, "Layered");

    g_draw->DrawRect(x + spacing * 2, y, 80, 60, Color(255, 100, 100, 128));
    DrawLabel(x + spacing * 2, y + 65, "Semi-trans");

    // Outlined rectangles
    g_draw->DrawRectOutline(x + spacing * 3, y, 80, 60, 1.0f, COL_CYAN);
    DrawLabel(x + spacing * 3, y + 65, "Outline 1px");

    g_draw->DrawRectOutline(x + spacing * 4, y, 80, 60, 3.0f, COL_MAGENTA);
    DrawLabel(x + spacing * 4, y + 65, "Outline 3px");

    g_draw->DrawRectOutline(x + spacing * 5, y, 80, 60, 6.0f, COL_YELLOW);
    DrawLabel(x + spacing * 5, y + 65, "Outline 6px");

    y += rowHeight;

    // ========== ROUNDED RECTANGLES ==========
    DrawSectionHeader(x, y, "Rounded Rectangles");
    y += 40;

    g_draw->DrawRoundedRect(x, y, 80, 60, 5, COL_BLUE);
    DrawLabel(x, y + 65, "r=5");

    g_draw->DrawRoundedRect(x + spacing, y, 80, 60, 15, COL_PURPLE);
    DrawLabel(x + spacing, y + 65, "r=15");

    g_draw->DrawRoundedRect(x + spacing * 2, y, 80, 60, 30, COL_ORANGE);
    DrawLabel(x + spacing * 2, y + 65, "r=30 (pill)");

    g_draw->DrawRoundedRectOutline(x + spacing * 3, y, 80, 60, 10, 1.0f, COL_GREEN);
    DrawLabel(x + spacing * 3, y + 65, "Outline 1px");

    g_draw->DrawRoundedRectOutline(x + spacing * 4, y, 80, 60, 10, 3.0f, COL_CYAN);
    DrawLabel(x + spacing * 4, y + 65, "Outline 3px");

    g_draw->DrawRoundedRectOutline(x + spacing * 5, y, 80, 60, 20, 5.0f, COL_RED);
    DrawLabel(x + spacing * 5, y + 65, "Outline 5px");

    y += rowHeight;

    // ========== CIRCLES ==========
    DrawSectionHeader(x, y, "Circles");
    y += 40;

    g_draw->DrawCircle(x + 40, y + 30, 30, COL_RED);
    DrawLabel(x, y + 65, "Filled r=30");

    g_draw->DrawCircle(x + spacing + 40, y + 30, 30, Color(100, 200, 255, 150));
    DrawLabel(x + spacing, y + 65, "Semi-trans");

    g_draw->DrawCircleOutline(x + spacing * 2 + 40, y + 30, 30, 1.0f, COL_GREEN);
    DrawLabel(x + spacing * 2, y + 65, "Outline 1px");

    g_draw->DrawCircleOutline(x + spacing * 3 + 40, y + 30, 30, 3.0f, COL_CYAN);
    DrawLabel(x + spacing * 3, y + 65, "Outline 3px");

    g_draw->DrawCircleOutline(x + spacing * 4 + 40, y + 30, 30, 6.0f, COL_YELLOW);
    DrawLabel(x + spacing * 4, y + 65, "Outline 6px");

    // Small circles (test AA on small shapes)
    g_draw->DrawCircle(x + spacing * 5 + 10, y + 30, 3, COL_WHITE);
    g_draw->DrawCircle(x + spacing * 5 + 25, y + 30, 5, COL_WHITE);
    g_draw->DrawCircle(x + spacing * 5 + 45, y + 30, 8, COL_WHITE);
    g_draw->DrawCircle(x + spacing * 5 + 70, y + 30, 12, COL_WHITE);
    DrawLabel(x + spacing * 5, y + 65, "Small r=3,5,8,12");

    y += rowHeight;

    // ========== LINES ==========
    DrawSectionHeader(x, y, "Lines");
    y += 40;

    // Horizontal lines with different thickness
    g_draw->DrawLine(x, y, x + 80, y, 1.0f, COL_WHITE);
    g_draw->DrawLine(x, y + 15, x + 80, y + 15, 2.0f, COL_WHITE);
    g_draw->DrawLine(x, y + 35, x + 80, y + 35, 4.0f, COL_WHITE);
    g_draw->DrawLine(x, y + 60, x + 80, y + 60, 8.0f, COL_WHITE);
    DrawLabel(x, y + 75, "1,2,4,8px");

    // Diagonal lines
    g_draw->DrawLine(x + spacing, y, x + spacing + 80, y + 60, 1.0f, COL_RED);
    g_draw->DrawLine(x + spacing + 20, y, x + spacing + 80, y + 40, 2.0f, COL_GREEN);
    g_draw->DrawLine(x + spacing + 40, y, x + spacing + 80, y + 20, 3.0f, COL_BLUE);
    DrawLabel(x + spacing, y + 75, "Diagonal");

    // Vertical lines
    for (int i = 0; i < 6; i++) {
        g_draw->DrawLine(x + spacing * 2 + i * 15, y, x + spacing * 2 + i * 15, y + 60, (float)(i + 1), COL_CYAN);
    }
    DrawLabel(x + spacing * 2, y + 75, "Vertical 1-6px");

    // Dashed lines
    g_draw->DrawLineDashed(x + spacing * 3, y + 10, x + spacing * 3 + 80, y + 10, 2.0f, 10.0f, 5.0f, COL_YELLOW);
    g_draw->DrawLineDashed(x + spacing * 3, y + 30, x + spacing * 3 + 80, y + 30, 2.0f, 5.0f, 5.0f, COL_YELLOW);
    g_draw->DrawLineDashed(x + spacing * 3, y + 50, x + spacing * 3 + 80, y + 50, 3.0f, 15.0f, 8.0f, COL_YELLOW);
    DrawLabel(x + spacing * 3, y + 75, "Dashed");

    // Anti-aliased thin lines at various angles
    float cx = x + spacing * 4 + 40;
    float cy = y + 30;
    for (int i = 0; i < 12; i++) {
        float angle = (float)i * 3.14159f / 6.0f;
        g_draw->DrawLine(cx, cy, cx + cosf(angle) * 35, cy + sinf(angle) * 35, 1.0f, COL_WHITE);
    }
    DrawLabel(x + spacing * 4, y + 75, "Radial 1px");

    // Thick radial
    cx = x + spacing * 5 + 40;
    for (int i = 0; i < 8; i++) {
        float angle = (float)i * 3.14159f / 4.0f;
        g_draw->DrawLine(cx, cy, cx + cosf(angle) * 35, cy + sinf(angle) * 35, 3.0f, COL_MAGENTA);
    }
    DrawLabel(x + spacing * 5, y + 75, "Radial 3px");

    y += rowHeight;

    // ========== TRIANGLES ==========
    DrawSectionHeader(x, y, "Triangles");
    y += 40;

    // Filled triangles
    g_draw->DrawTriangle(x, y + 60, x + 40, y, x + 80, y + 60, COL_RED);
    DrawLabel(x, y + 75, "Filled");

    g_draw->DrawTriangle(x + spacing, y + 60, x + spacing + 40, y, x + spacing + 80, y + 60, Color(100, 255, 100, 180));
    DrawLabel(x + spacing, y + 75, "Semi-trans");

    // Triangle outlines
    g_draw->DrawTriangleOutline(x + spacing * 2, y + 60, x + spacing * 2 + 40, y, x + spacing * 2 + 80, y + 60, 1.0f, COL_CYAN);
    DrawLabel(x + spacing * 2, y + 75, "Outline 1px");

    g_draw->DrawTriangleOutline(x + spacing * 3, y + 60, x + spacing * 3 + 40, y, x + spacing * 3 + 80, y + 60, 3.0f, COL_YELLOW);
    DrawLabel(x + spacing * 3, y + 75, "Outline 3px");

    g_draw->DrawTriangleOutline(x + spacing * 4, y + 60, x + spacing * 4 + 40, y, x + spacing * 4 + 80, y + 60, 5.0f, COL_MAGENTA);
    DrawLabel(x + spacing * 4, y + 75, "Outline 5px");

    // Right angle triangle
    g_draw->DrawTriangle(x + spacing * 5, y, x + spacing * 5, y + 60, x + spacing * 5 + 80, y + 60, COL_ORANGE);
    DrawLabel(x + spacing * 5, y + 75, "Right angle");

    y += rowHeight;

    // ========== POLYGONS ==========
    DrawSectionHeader(x, y, "Polygons");
    y += 40;

    g_draw->DrawPolygon(x + 40, y + 30, 30, 3, COL_RED);
    DrawLabel(x, y + 75, "3 sides");

    g_draw->DrawPolygon(x + spacing + 40, y + 30, 30, 5, COL_GREEN);
    DrawLabel(x + spacing, y + 75, "5 sides");

    g_draw->DrawPolygon(x + spacing * 2 + 40, y + 30, 30, 6, COL_BLUE);
    DrawLabel(x + spacing * 2, y + 75, "6 sides");

    g_draw->DrawPolygon(x + spacing * 3 + 40, y + 30, 30, 8, COL_PURPLE);
    DrawLabel(x + spacing * 3, y + 75, "8 sides");

    g_draw->DrawPolygonOutline(x + spacing * 4 + 40, y + 30, 30, 6, 2.0f, COL_CYAN);
    DrawLabel(x + spacing * 4, y + 75, "Hex outline");

    g_draw->DrawPolygonOutline(x + spacing * 5 + 40, y + 30, 30, 5, 4.0f, COL_YELLOW);
    DrawLabel(x + spacing * 5, y + 75, "Pent outline");

    y += rowHeight;

    // ========== ARCS & PIES ==========
    DrawSectionHeader(x, y, "Arcs & Pies");
    y += 40;

    g_draw->DrawPie(x + 40, y + 30, 30, 0.0f, 3.14159f / 2, COL_RED);
    DrawLabel(x, y + 75, "Pie 90deg");

    g_draw->DrawPie(x + spacing + 40, y + 30, 30, 0.0f, 3.14159f, COL_GREEN);
    DrawLabel(x + spacing, y + 75, "Pie 180deg");

    g_draw->DrawPie(x + spacing * 2 + 40, y + 30, 30, 0.5f, 5.0f, COL_BLUE);
    DrawLabel(x + spacing * 2, y + 75, "Pie partial");

    g_draw->DrawArc(x + spacing * 3 + 40, y + 30, 25, 0.0f, 3.14159f, 2.0f, COL_CYAN);
    DrawLabel(x + spacing * 3, y + 75, "Arc 180deg");

    g_draw->DrawArc(x + spacing * 4 + 40, y + 30, 25, 0.0f, 5.0f, 4.0f, COL_YELLOW);
    DrawLabel(x + spacing * 4, y + 75, "Arc thick");

    g_draw->DrawArc(x + spacing * 5 + 40, y + 30, 25, 1.0f, 5.5f, 6.0f, COL_MAGENTA);
    DrawLabel(x + spacing * 5, y + 75, "Arc 6px");

    y += rowHeight;

    // ========== BEZIER CURVES ==========
    DrawSectionHeader(x, y, "Bezier Curves");
    y += 40;

    g_draw->DrawBezierCurve(x, y + 60, x + 30, y, x + 50, y + 60, x + 80, y, 1.0f, COL_RED);
    DrawLabel(x, y + 75, "S-curve 1px");

    g_draw->DrawBezierCurve(x + spacing, y + 60, x + spacing + 30, y, x + spacing + 50, y + 60, x + spacing + 80, y, 3.0f, COL_GREEN);
    DrawLabel(x + spacing, y + 75, "S-curve 3px");

    g_draw->DrawBezierCurve(x + spacing * 2, y + 30, x + spacing * 2 + 80, y, x + spacing * 2, y + 60, x + spacing * 2 + 80, y + 30, 2.0f, COL_BLUE);
    DrawLabel(x + spacing * 2, y + 75, "Loop");

    g_draw->DrawBezierCurve(x + spacing * 3, y, x + spacing * 3 + 40, y + 80, x + spacing * 3 + 40, y - 20, x + spacing * 3 + 80, y + 60, 2.0f, COL_CYAN);
    DrawLabel(x + spacing * 3, y + 75, "Complex");

    y += rowHeight;

    // ========== GRADIENTS ==========
    DrawSectionHeader(x, y, "Gradients");
    y += 40;

    g_draw->DrawRectGradient(x, y, 80, 60, COL_RED, COL_BLUE);
    DrawLabel(x, y + 75, "V: Red->Blue");

    g_draw->DrawRectGradient(x + spacing, y, 80, 60, COL_YELLOW, COL_GREEN);
    DrawLabel(x + spacing, y + 75, "V: Yel->Grn");

    g_draw->DrawRectGradientH(x + spacing * 2, y, 80, 60, COL_CYAN, COL_MAGENTA);
    DrawLabel(x + spacing * 2, y + 75, "H: Cyan->Mag");

    g_draw->DrawRectGradientH(x + spacing * 3, y, 80, 60, COL_WHITE, COL_BLACK);
    DrawLabel(x + spacing * 3, y + 75, "H: Wht->Blk");

    g_draw->DrawRectGradient(x + spacing * 4, y, 80, 60, Color(255, 0, 0, 255), Color(255, 0, 0, 0));
    DrawLabel(x + spacing * 4, y + 75, "V: Fade out");

    y += rowHeight;

    // ========== SHADOWS ==========
    DrawSectionHeader(x, y, "Shadows");
    y += 40;

    g_draw->DrawRectShadow(x + 10, y + 10, 60, 40, 8.0f, 5, 5, Color(0, 0, 0, 150));
    g_draw->DrawRect(x, y, 60, 40, COL_WHITE);
    DrawLabel(x, y + 75, "Drop shadow");

    g_draw->DrawRectShadow(x + spacing + 10, y + 10, 60, 40, 15.0f, 0, 0, Color(0, 0, 0, 100));
    g_draw->DrawRect(x + spacing, y, 60, 40, COL_CYAN);
    DrawLabel(x + spacing, y + 75, "Glow");

    g_draw->DrawRectShadow(x + spacing * 2, y + 15, 80, 50, 20.0f, 0, -5, Color(100, 150, 255, 180));
    g_draw->DrawRect(x + spacing * 2, y, 80, 50, COL_DARK);
    DrawLabel(x + spacing * 2, y + 75, "Blue glow");

    y += rowHeight;

    // ========== TEXT ==========
    DrawSectionHeader(x, y, "Text Rendering");
    y += 40;

    g_draw->DrawText("Normal Text", x, y, "Segoe UI", 16, COL_WHITE);
    g_draw->DrawText("Bold-ish", x, y + 22, "Segoe UI", 16, COL_WHITE);
    DrawLabel(x, y + 75, "Basic");

    g_draw->DrawText("Size 12", x + spacing, y, "Segoe UI", 12, COL_GREEN);
    g_draw->DrawText("Size 18", x + spacing, y + 18, "Segoe UI", 18, COL_GREEN);
    g_draw->DrawText("Size 24", x + spacing, y + 40, "Segoe UI", 24, COL_GREEN);
    DrawLabel(x + spacing, y + 75, "Sizes");

    g_draw->DrawText("Outlined", x + spacing * 2, y + 10, "Segoe UI", 20, COL_WHITE, COL_BLACK, 1.0f);
    g_draw->DrawText("Thick outline", x + spacing * 2, y + 40, "Segoe UI", 18, COL_YELLOW, Color(100, 50, 0), 2.0f);
    DrawLabel(x + spacing * 2, y + 75, "Outlines");

    g_draw->DrawText("Left", x + spacing * 3, y, "Segoe UI", 14, COL_CYAN, Color(0,0,0,0), 0, TextAlign::Left);
    g_draw->DrawText("Center", x + spacing * 3 + 40, y + 20, "Segoe UI", 14, COL_CYAN, Color(0,0,0,0), 0, TextAlign::Center);
    g_draw->DrawText("Right", x + spacing * 3 + 80, y + 40, "Segoe UI", 14, COL_CYAN, Color(0,0,0,0), 0, TextAlign::Right);
    DrawLabel(x + spacing * 3, y + 75, "Alignment");

    // Multi-color text
    Color colors[] = { COL_RED, COL_ORANGE, COL_YELLOW, COL_GREEN, COL_CYAN, COL_BLUE, COL_PURPLE };
    g_draw->DrawTextMultiColor("Rainbow!", x + spacing * 4, y + 20, "Segoe UI", 22, colors, 7);
    DrawLabel(x + spacing * 4, y + 75, "Multi-color");

    y += rowHeight;

    // ========== TEXT SIZES ==========
    DrawSectionHeader(x, y, "Text Size Scaling");
    y += 40;

    g_draw->DrawText("Tiny 8px", x, y, "Segoe UI", 8, COL_WHITE);
    g_draw->DrawText("Small 10px", x, y + 12, "Segoe UI", 10, COL_WHITE);
    g_draw->DrawText("Normal 14px", x, y + 26, "Segoe UI", 14, COL_WHITE);
    g_draw->DrawText("Large 20px", x, y + 44, "Segoe UI", 20, COL_WHITE);

    g_draw->DrawText("Huge 32px", x + spacing * 2, y, "Segoe UI", 32, COL_CYAN);
    g_draw->DrawText("Giant 48px", x + spacing * 2, y + 40, "Segoe UI", 48, COL_YELLOW);

    y += rowHeight + 20;

    // ========== OUTLINED TEXT SIZES ==========
    DrawSectionHeader(x, y, "Outlined Text (Size Adaptive)");
    y += 40;

    g_draw->DrawText("Small 10px", x, y, "Segoe UI", 10, COL_WHITE, COL_BLACK, 1.0f);
    g_draw->DrawText("Medium 16px", x, y + 18, "Segoe UI", 16, COL_WHITE, COL_BLACK, 1.0f);
    g_draw->DrawText("Large 24px", x, y + 42, "Segoe UI", 24, COL_WHITE, COL_BLACK, 2.0f);

    g_draw->DrawText("Huge 36px", x + spacing * 3, y, "Segoe UI", 36, COL_YELLOW, Color(80, 40, 0), 2.0f);
    g_draw->DrawText("Giant 48px", x + spacing * 3, y + 45, "Segoe UI", 48, COL_CYAN, Color(0, 40, 80), 3.0f);

    y += rowHeight + 20;

    // ========== COMPOSITE SHAPES ==========
    DrawSectionHeader(x, y, "Composite Examples");
    y += 40;

    // Button
    g_draw->DrawRectShadow(x + 3, y + 3, 100, 35, 5, 2, 2, Color(0, 0, 0, 100));
    g_draw->DrawRoundedRect(x, y, 100, 35, 8, Color(70, 130, 200));
    g_draw->DrawText("Button", x + 50, y + 8, "Segoe UI", 14, COL_WHITE, Color(0,0,0,0), 0, TextAlign::Center);
    DrawLabel(x, y + 75, "Button");

    // Progress bar
    g_draw->DrawRoundedRect(x + spacing, y + 10, 100, 20, 5, Color(40, 40, 50));
    g_draw->DrawRoundedRect(x + spacing + 2, y + 12, 65, 16, 4, Color(80, 180, 80));
    g_draw->DrawText("65%", x + spacing + 50, y + 12, "Segoe UI", 12, COL_WHITE, Color(0,0,0,0), 0, TextAlign::Center);
    DrawLabel(x + spacing, y + 75, "Progress");

    // Checkbox
    g_draw->DrawRoundedRectOutline(x + spacing * 2, y + 10, 24, 24, 4, 2, COL_GRAY);
    g_draw->DrawLine(x + spacing * 2 + 5, y + 22, x + spacing * 2 + 10, y + 28, 3, COL_GREEN);
    g_draw->DrawLine(x + spacing * 2 + 10, y + 28, x + spacing * 2 + 20, y + 14, 3, COL_GREEN);
    g_draw->DrawText("Checked", x + spacing * 2 + 30, y + 13, "Segoe UI", 14, COL_WHITE);
    DrawLabel(x + spacing * 2, y + 75, "Checkbox");

    // Slider
    g_draw->DrawRoundedRect(x + spacing * 3, y + 18, 100, 6, 3, Color(60, 60, 70));
    g_draw->DrawRoundedRect(x + spacing * 3, y + 18, 60, 6, 3, Color(100, 150, 255));
    g_draw->DrawCircle(x + spacing * 3 + 60, y + 21, 10, COL_WHITE);
    DrawLabel(x + spacing * 3, y + 75, "Slider");

    // Icon with badge
    g_draw->DrawRoundedRect(x + spacing * 4, y + 5, 40, 40, 8, Color(80, 80, 90));
    g_draw->DrawCircle(x + spacing * 4 + 35, y + 10, 10, COL_RED);
    g_draw->DrawText("3", x + spacing * 4 + 35, y + 3, "Segoe UI", 12, COL_WHITE, Color(0,0,0,0), 0, TextAlign::Center);
    DrawLabel(x + spacing * 4, y + 75, "Badge");
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
        }
        else if (wParam == '1') {
            g_shapeAA = !g_shapeAA;  // Toggle shape AA
        }
        else if (wParam == '2') {
            g_textAA = !g_textAA;    // Toggle text AA
        }
        else if (wParam == '3') {
            g_textPixelSnap = !g_textPixelSnap;  // Toggle text pixel snapping
        }
        else if (wParam == 'R') {
            // Reset view
            g_offsetX = 0.0f;
            g_offsetY = 0.0f;
        }
        return 0;

    case WM_LBUTTONDOWN:
        g_dragging = true;
        g_lastMouseX = LOWORD(lParam);
        g_lastMouseY = HIWORD(lParam);
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        g_dragging = false;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE:
        if (g_dragging) {
            int mouseX = LOWORD(lParam);
            int mouseY = HIWORD(lParam);
            g_offsetX += (float)(mouseX - g_lastMouseX);
            g_offsetY += (float)(mouseY - g_lastMouseY);
            g_lastMouseX = mouseX;
            g_lastMouseY = mouseY;
        }
        return 0;

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        g_offsetY += (float)delta * 0.5f;
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// Initialize D3D11
bool InitD3D11(HWND hwnd, int width, int height) {
    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount = 2;
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hwnd;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        nullptr, 0, D3D11_SDK_VERSION,
        &scd, &g_swapChain, &g_device, nullptr, &g_context);

    if (FAILED(hr)) {
        scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
            nullptr, 0, D3D11_SDK_VERSION,
            &scd, &g_swapChain, &g_device, nullptr, &g_context);
    }

    return SUCCEEDED(hr);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int) {
    // Get screen size
    g_screenW = GetSystemMetrics(SM_CXSCREEN);
    g_screenH = GetSystemMetrics(SM_CYSCREEN);

    // Register window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"ShapeExamplesClass";
    RegisterClassExW(&wc);

    // Create fullscreen borderless window
    g_hwnd = CreateWindowExW(
        0,
        L"ShapeExamplesClass",
        L"Shape Examples - Arrow Keys/WASD to scroll, Mouse Drag, Mouse Wheel, ESC to exit",
        WS_POPUP | WS_VISIBLE,
        0, 0, g_screenW, g_screenH,
        nullptr, nullptr, hInstance, nullptr);

    if (!g_hwnd) return 1;

    // Initialize D3D11
    if (!InitD3D11(g_hwnd, g_screenW, g_screenH)) {
        MessageBoxW(g_hwnd, L"Failed to initialize D3D11", L"Error", MB_ICONERROR);
        return 1;
    }

    // Allocate and initialize drawing library
    g_draw = new MinimalD3D11::Context();
    if (!g_draw->Init(g_device, g_context, g_swapChain)) {
        MessageBoxW(g_hwnd, L"Failed to initialize drawing library", L"Error", MB_ICONERROR);
        delete g_draw;
        return 1;
    }

    // Timing
    LARGE_INTEGER freq, lastTime, currentTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);

    // Main loop
    MSG msg = {};
    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            continue;
        }

        // Calculate delta time
        QueryPerformanceCounter(&currentTime);
        float deltaTime = (float)(currentTime.QuadPart - lastTime.QuadPart) / freq.QuadPart;
        lastTime = currentTime;

        // Handle keyboard scrolling
        if (GetAsyncKeyState(VK_LEFT) & 0x8000 || GetAsyncKeyState('A') & 0x8000)
            g_offsetX += g_scrollSpeed * deltaTime;
        if (GetAsyncKeyState(VK_RIGHT) & 0x8000 || GetAsyncKeyState('D') & 0x8000)
            g_offsetX -= g_scrollSpeed * deltaTime;
        if (GetAsyncKeyState(VK_UP) & 0x8000 || GetAsyncKeyState('W') & 0x8000)
            g_offsetY += g_scrollSpeed * deltaTime;
        if (GetAsyncKeyState(VK_DOWN) & 0x8000 || GetAsyncKeyState('S') & 0x8000)
            g_offsetY -= g_scrollSpeed * deltaTime;

        // Clamp offset (allow generous scrolling)
        float maxX = 100.0f;
        float minX = -CONTENT_WIDTH + g_screenW * 0.5f;
        float maxY = 100.0f;
        float minY = -CONTENT_HEIGHT + g_screenH * 0.5f;
        if (g_offsetX > maxX) g_offsetX = maxX;
        if (g_offsetX < minX) g_offsetX = minX;
        if (g_offsetY > maxY) g_offsetY = maxY;
        if (g_offsetY < minY) g_offsetY = minY;

        // Begin frame with current settings
        g_draw->SetShapeAntialiasing(g_shapeAA);
        g_draw->SetTextAntialiasing(g_textAA);
        g_draw->SetTextPixelSnapping(g_textPixelSnap);
        g_draw->BeginFrame(Color(25, 25, 30));

        // Draw all shape examples with offset
        DrawShapeExamples(g_offsetX, g_offsetY);

        // Draw HUD (fixed position)
        char hudBuffer[512];
        snprintf(hudBuffer, sizeof(hudBuffer),
            "Vertices: %u (%.1f%%) | Offset: %.0f, %.0f\n"
            "[1] Shape AA: %s  [2] Text AA: %s  [3] Pixel Snap: %s\n"
            "Arrow/WASD: Scroll | Mouse Drag | Wheel | R: Reset | ESC: Exit",
            g_draw->GetLastFrameVertexCount(),
            g_draw->GetVertexUsagePercent(),
            -g_offsetX, -g_offsetY,
            g_shapeAA ? "ON" : "OFF",
            g_textAA ? "ON" : "OFF",
            g_textPixelSnap ? "ON" : "OFF");

        g_draw->DrawRect(8, 8, 530, 58, Color(0, 0, 0, 200));
        g_draw->DrawText(hudBuffer, 12, 12, "Consolas", 13, Color(0, 255, 128));

        // Flush and present
        g_draw->Flush();
        g_swapChain->Present(0, 0);
        DwmFlush();
    }

    // Cleanup
    g_draw->Shutdown();
    delete g_draw;
    g_draw = nullptr;
    if (g_swapChain) g_swapChain->Release();
    if (g_context) g_context->Release();
    if (g_device) g_device->Release();

    return 0;
}
