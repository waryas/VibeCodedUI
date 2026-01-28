#pragma once
//
// Ultra-Optimized D3D11 GUI Library
// Built on top of d3d11wlib.h - matches its optimization philosophy
// Zero allocations per frame, single draw call batching, skinnable
//
// USAGE:
//   D3D11GUI::Context gui;
//   gui.Init(&drawContext, hwnd);
//
//   while (running) {
//       gui.BeginFrame();
//       gui.BeginWindow("Editor", 100, 100, 800, 600);
//       // ... widgets
//       gui.EndWindow();
//       gui.EndFrame();  // Processes input, renders all
//   }
//

#include "d3d11wlib.h"
#include <string>
#include <vector>
#include <cstring>
#include <algorithm>
#include <functional>
#include <commdlg.h>
#include <tlhelp32.h>

#pragma comment(lib, "comdlg32.lib")

namespace D3D11GUI {

    // ============================================================================
    // SKIN SYSTEM - Pre-calculated colors for zero runtime overhead
    // ============================================================================

    struct Skin {
        // Window
        MinimalD3D11::Color windowBg;
        MinimalD3D11::Color windowBgGradient;
        MinimalD3D11::Color windowBorder;
        MinimalD3D11::Color windowBorderFocused;
        MinimalD3D11::Color titleBarBg;
        MinimalD3D11::Color titleBarBgGradient;
        MinimalD3D11::Color titleText;
        MinimalD3D11::Color titleTextShadow;

        // Scrollbar
        MinimalD3D11::Color scrollbarBg;
        MinimalD3D11::Color scrollbarThumb;
        MinimalD3D11::Color scrollbarThumbHover;
        MinimalD3D11::Color scrollbarThumbActive;

        // Text Editor
        MinimalD3D11::Color editorBg;
        MinimalD3D11::Color editorText;
        MinimalD3D11::Color editorLineNumbers;
        MinimalD3D11::Color editorLineNumberBg;
        MinimalD3D11::Color editorCursor;
        MinimalD3D11::Color editorSelection;
        MinimalD3D11::Color editorCurrentLine;

        // Lua Syntax Colors
        MinimalD3D11::Color luaKeyword;
        MinimalD3D11::Color luaString;
        MinimalD3D11::Color luaNumber;
        MinimalD3D11::Color luaComment;
        MinimalD3D11::Color luaFunction;
        MinimalD3D11::Color luaOperator;
        MinimalD3D11::Color luaBuiltin;

        // Button
        MinimalD3D11::Color buttonBg;
        MinimalD3D11::Color buttonBgHover;
        MinimalD3D11::Color buttonBgActive;
        MinimalD3D11::Color buttonBorder;
        MinimalD3D11::Color buttonText;

        // Checkbox
        MinimalD3D11::Color checkboxBg;
        MinimalD3D11::Color checkboxBgHover;
        MinimalD3D11::Color checkboxBorder;
        MinimalD3D11::Color checkboxCheck;
        MinimalD3D11::Color checkboxText;

        // Switch (toggle slider)
        MinimalD3D11::Color switchTrackOff;
        MinimalD3D11::Color switchTrackOn;
        MinimalD3D11::Color switchThumb;
        MinimalD3D11::Color switchThumbHover;
        MinimalD3D11::Color switchBorder;

        // Slider
        MinimalD3D11::Color sliderTrack;
        MinimalD3D11::Color sliderFill;
        MinimalD3D11::Color sliderThumb;
        MinimalD3D11::Color sliderThumbHover;
        MinimalD3D11::Color sliderThumbActive;

        // ProgressBar
        MinimalD3D11::Color progressBg;
        MinimalD3D11::Color progressFill;
        MinimalD3D11::Color progressBorder;

        // Panel/Group
        MinimalD3D11::Color panelBg;
        MinimalD3D11::Color panelBorder;
        MinimalD3D11::Color panelHeader;

        // Separator
        MinimalD3D11::Color separator;

        // ComboBox
        MinimalD3D11::Color comboBg;
        MinimalD3D11::Color comboBgHover;
        MinimalD3D11::Color comboBorder;
        MinimalD3D11::Color comboDropdownBg;
        MinimalD3D11::Color comboItemHover;
        MinimalD3D11::Color comboItemSelected;

        // ColorPicker
        MinimalD3D11::Color colorPickerBorder;
        MinimalD3D11::Color colorPickerBg;

        // KeyBind
        MinimalD3D11::Color keyBindBg;
        MinimalD3D11::Color keyBindBgHover;
        MinimalD3D11::Color keyBindBgActive;
        MinimalD3D11::Color keyBindBorder;

        // Tab
        MinimalD3D11::Color tabBg;
        MinimalD3D11::Color tabBgHover;
        MinimalD3D11::Color tabBgActive;
        MinimalD3D11::Color tabBorder;
        MinimalD3D11::Color tabText;
        MinimalD3D11::Color tabTextActive;
        MinimalD3D11::Color tabUnderline;

        // Child/Container
        MinimalD3D11::Color childBg;
        MinimalD3D11::Color childBorder;

        // Group box
        MinimalD3D11::Color groupBg;
        MinimalD3D11::Color groupBorder;
        MinimalD3D11::Color groupTitleBg;

        // Tooltip
        MinimalD3D11::Color tooltipBg;
        MinimalD3D11::Color tooltipBorder;
        MinimalD3D11::Color tooltipText;

        // General text
        MinimalD3D11::Color textPrimary;
        MinimalD3D11::Color textSecondary;
        MinimalD3D11::Color textDisabled;

        // Metrics (pre-calculated for zero runtime math)
        float titleBarHeight;
        float scrollbarWidth;
        float borderRadius;
        float borderWidth;
        float lineNumberWidth;
        float fontSize;
        float charWidth;   // Pre-measured for cursor positioning
        float lineHeight;  // Pre-calculated

        // Widget metrics
        float widgetHeight;      // Standard height for buttons, checkboxes, etc.
        float widgetSpacing;     // Vertical spacing between widgets
        float widgetPadding;     // Internal padding
        float checkboxSize;      // Size of checkbox box
        float sliderThumbSize;   // Slider thumb diameter
        float widgetFontSize;    // Font size for widget labels
        float keyBindFontSize;   // Font size for keybind box text
        float progressBarFontSize; // Font size for progress bar text
        float titleFontSize;     // Font size for window title
        float buttonFontSize;    // Font size for button text

        // Tab metrics
        float tabHeight;         // Height of tab buttons
        float tabPadding;        // Horizontal padding inside tabs
        float tabSpacing;        // Space between tabs
        float tabUnderlineHeight; // Height of active tab underline

        // Layout metrics
        float indentWidth;       // Width of one indent level
        float childPadding;      // Padding inside child containers
        float groupPadding;      // Padding inside group boxes
        float tooltipPadding;    // Padding inside tooltips

        const char* fontName;
        const char* widgetFontName;  // Font for widget labels

        // DPI scaling - multiplier for all font sizes (1.0 = 100%, 1.5 = 150%, etc.)
        float dpiScale = 1.0f;

        // Helper to get scaled font size (supports fractional sizes with 0.25px quantization)
        float ScaledFontSize(float baseSize) const { return baseSize * dpiScale; }
    };

    // Dark Modern skin (VSCode-inspired)
    inline Skin CreateDarkSkin() {
        Skin s;

        // Window
        s.windowBg = MinimalD3D11::Color(30, 30, 30, 250);
        s.windowBgGradient = MinimalD3D11::Color(25, 25, 28, 250);
        s.windowBorder = MinimalD3D11::Color(60, 60, 60, 255);
        s.windowBorderFocused = MinimalD3D11::Color(0, 122, 204, 255);
        s.titleBarBg = MinimalD3D11::Color(45, 45, 48, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(37, 37, 40, 255);
        s.titleText = MinimalD3D11::Color(204, 204, 204, 255);
        s.titleTextShadow = MinimalD3D11::Color(0, 0, 0, 100);

        // Scrollbar
        s.scrollbarBg = MinimalD3D11::Color(30, 30, 30, 255);
        s.scrollbarThumb = MinimalD3D11::Color(79, 79, 79, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(100, 100, 100, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(120, 120, 120, 255);

        // Text Editor
        s.editorBg = MinimalD3D11::Color(30, 30, 30, 255);
        s.editorText = MinimalD3D11::Color(212, 212, 212, 255);
        s.editorLineNumbers = MinimalD3D11::Color(133, 133, 133, 255);
        s.editorLineNumberBg = MinimalD3D11::Color(37, 37, 38, 255);
        s.editorCursor = MinimalD3D11::Color(220, 220, 220, 255);
        s.editorSelection = MinimalD3D11::Color(38, 79, 120, 200);
        s.editorCurrentLine = MinimalD3D11::Color(40, 40, 40, 255);

        // Lua Syntax (One Dark theme inspired)
        s.luaKeyword = MinimalD3D11::Color(198, 120, 221, 255);   // Purple
        s.luaString = MinimalD3D11::Color(152, 195, 121, 255);    // Green
        s.luaNumber = MinimalD3D11::Color(209, 154, 102, 255);    // Orange
        s.luaComment = MinimalD3D11::Color(92, 99, 112, 255);     // Gray
        s.luaFunction = MinimalD3D11::Color(97, 175, 239, 255);   // Blue
        s.luaOperator = MinimalD3D11::Color(86, 182, 194, 255);   // Cyan
        s.luaBuiltin = MinimalD3D11::Color(224, 108, 117, 255);   // Red

        // Button
        s.buttonBg = MinimalD3D11::Color(60, 60, 60, 255);
        s.buttonBgHover = MinimalD3D11::Color(75, 75, 75, 255);
        s.buttonBgActive = MinimalD3D11::Color(50, 50, 50, 255);
        s.buttonBorder = MinimalD3D11::Color(80, 80, 80, 255);
        s.buttonText = MinimalD3D11::Color(220, 220, 220, 255);

        // Checkbox
        s.checkboxBg = MinimalD3D11::Color(45, 45, 45, 255);
        s.checkboxBgHover = MinimalD3D11::Color(55, 55, 55, 255);
        s.checkboxBorder = MinimalD3D11::Color(80, 80, 80, 255);
        s.checkboxCheck = MinimalD3D11::Color(0, 122, 204, 255);
        s.checkboxText = MinimalD3D11::Color(200, 200, 200, 255);

        // Switch
        s.switchTrackOff = MinimalD3D11::Color(60, 60, 60, 255);
        s.switchTrackOn = MinimalD3D11::Color(0, 122, 204, 255);
        s.switchThumb = MinimalD3D11::Color(220, 220, 220, 255);
        s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchBorder = MinimalD3D11::Color(80, 80, 80, 255);

        // Slider
        s.sliderTrack = MinimalD3D11::Color(50, 50, 50, 255);
        s.sliderFill = MinimalD3D11::Color(0, 122, 204, 255);
        s.sliderThumb = MinimalD3D11::Color(200, 200, 200, 255);
        s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.sliderThumbActive = MinimalD3D11::Color(0, 122, 204, 255);

        // ProgressBar
        s.progressBg = MinimalD3D11::Color(45, 45, 45, 255);
        s.progressFill = MinimalD3D11::Color(0, 122, 204, 255);
        s.progressBorder = MinimalD3D11::Color(60, 60, 60, 255);

        // Panel
        s.panelBg = MinimalD3D11::Color(37, 37, 38, 200);
        s.panelBorder = MinimalD3D11::Color(60, 60, 60, 255);
        s.panelHeader = MinimalD3D11::Color(45, 45, 48, 255);

        // Separator
        s.separator = MinimalD3D11::Color(60, 60, 60, 255);

        // ComboBox
        s.comboBg = MinimalD3D11::Color(55, 55, 55, 255);
        s.comboBgHover = MinimalD3D11::Color(70, 70, 70, 255);
        s.comboBorder = MinimalD3D11::Color(80, 80, 80, 255);
        s.comboDropdownBg = MinimalD3D11::Color(40, 40, 42, 250);
        s.comboItemHover = MinimalD3D11::Color(62, 62, 66, 255);
        s.comboItemSelected = MinimalD3D11::Color(0, 122, 204, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(80, 80, 80, 255);
        s.colorPickerBg = MinimalD3D11::Color(40, 40, 42, 250);

        // KeyBind
        s.keyBindBg = MinimalD3D11::Color(55, 55, 55, 255);
        s.keyBindBgHover = MinimalD3D11::Color(70, 70, 70, 255);
        s.keyBindBgActive = MinimalD3D11::Color(0, 122, 204, 255);
        s.keyBindBorder = MinimalD3D11::Color(80, 80, 80, 255);

        // Tab
        s.tabBg = MinimalD3D11::Color(45, 45, 48, 255);
        s.tabBgHover = MinimalD3D11::Color(55, 55, 58, 255);
        s.tabBgActive = MinimalD3D11::Color(30, 30, 30, 255);
        s.tabBorder = MinimalD3D11::Color(60, 60, 60, 255);
        s.tabText = MinimalD3D11::Color(160, 160, 160, 255);
        s.tabTextActive = MinimalD3D11::Color(255, 255, 255, 255);
        s.tabUnderline = MinimalD3D11::Color(0, 122, 204, 255);

        // Child/Container
        s.childBg = MinimalD3D11::Color(25, 25, 28, 200);
        s.childBorder = MinimalD3D11::Color(60, 60, 60, 255);

        // Group box
        s.groupBg = MinimalD3D11::Color(35, 35, 38, 200);
        s.groupBorder = MinimalD3D11::Color(70, 70, 70, 255);
        s.groupTitleBg = MinimalD3D11::Color(45, 45, 48, 255);

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(50, 50, 52, 245);
        s.tooltipBorder = MinimalD3D11::Color(80, 80, 80, 255);
        s.tooltipText = MinimalD3D11::Color(230, 230, 230, 255);

        // Text
        s.textPrimary = MinimalD3D11::Color(220, 220, 220, 255);
        s.textSecondary = MinimalD3D11::Color(150, 150, 150, 255);
        s.textDisabled = MinimalD3D11::Color(90, 90, 90, 255);

        // Metrics
        s.titleBarHeight = 32.0f;
        s.scrollbarWidth = 14.0f;
        s.borderRadius = 6.0f;
        s.borderWidth = 1.0f;
        s.lineNumberWidth = 60.0f;
        s.fontSize = 18.0f;        // Base font size for text editor
        s.charWidth = 10.8f;       // Adjusted for larger font
        s.lineHeight = 26.0f;      // Increased for readability

        // Widget metrics
        s.widgetHeight = 32.0f;    // Taller widgets for 4K
        s.widgetSpacing = 10.0f;
        s.widgetPadding = 14.0f;
        s.checkboxSize = 24.0f;    // Larger checkboxes for 4K
        s.sliderThumbSize = 22.0f; // Larger slider thumbs for 4K
        s.widgetFontSize = 16.0f;  // Widget label font size (was 14)
        s.keyBindFontSize = 16.0f; // KeyBind box text (was 14)
        s.progressBarFontSize = 16.0f; // Progress bar text (was 14)
        s.titleFontSize = 15.0f;   // Window title font size (was 13)
        s.buttonFontSize = 16.0f;  // Button text font size (was 14)

        // Tab metrics
        s.tabHeight = 34.0f;       // Taller tabs for 4K
        s.tabPadding = 14.0f;
        s.tabSpacing = 3.0f;
        s.tabUnderlineHeight = 3.0f;

        // Layout metrics
        s.indentWidth = 20.0f;
        s.childPadding = 8.0f;
        s.groupPadding = 10.0f;
        s.tooltipPadding = 8.0f;

        s.fontName = "Consolas";
        s.widgetFontName = "Segoe UI";

        return s;
    }

    // Light skin (optional)
    inline Skin CreateLightSkin() {
        Skin s;

        s.windowBg = MinimalD3D11::Color(243, 243, 243, 255);
        s.windowBgGradient = MinimalD3D11::Color(250, 250, 250, 255);
        s.windowBorder = MinimalD3D11::Color(200, 200, 200, 255);
        s.windowBorderFocused = MinimalD3D11::Color(0, 122, 204, 255);
        s.titleBarBg = MinimalD3D11::Color(221, 221, 221, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(210, 210, 210, 255);
        s.titleText = MinimalD3D11::Color(51, 51, 51, 255);
        s.titleTextShadow = MinimalD3D11::Color(255, 255, 255, 50);

        s.scrollbarBg = MinimalD3D11::Color(240, 240, 240, 255);
        s.scrollbarThumb = MinimalD3D11::Color(180, 180, 180, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(160, 160, 160, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(140, 140, 140, 255);

        s.editorBg = MinimalD3D11::Color(255, 255, 255, 255);
        s.editorText = MinimalD3D11::Color(51, 51, 51, 255);
        s.editorLineNumbers = MinimalD3D11::Color(150, 150, 150, 255);
        s.editorLineNumberBg = MinimalD3D11::Color(240, 240, 240, 255);
        s.editorCursor = MinimalD3D11::Color(0, 0, 0, 255);
        s.editorSelection = MinimalD3D11::Color(173, 214, 255, 200);
        s.editorCurrentLine = MinimalD3D11::Color(255, 255, 204, 255);

        s.luaKeyword = MinimalD3D11::Color(175, 0, 219, 255);
        s.luaString = MinimalD3D11::Color(0, 128, 0, 255);
        s.luaNumber = MinimalD3D11::Color(9, 134, 88, 255);
        s.luaComment = MinimalD3D11::Color(128, 128, 128, 255);
        s.luaFunction = MinimalD3D11::Color(0, 0, 255, 255);
        s.luaOperator = MinimalD3D11::Color(0, 0, 0, 255);
        s.luaBuiltin = MinimalD3D11::Color(167, 29, 93, 255);

        // Button
        s.buttonBg = MinimalD3D11::Color(225, 225, 225, 255);
        s.buttonBgHover = MinimalD3D11::Color(210, 210, 210, 255);
        s.buttonBgActive = MinimalD3D11::Color(190, 190, 190, 255);
        s.buttonBorder = MinimalD3D11::Color(180, 180, 180, 255);
        s.buttonText = MinimalD3D11::Color(30, 30, 30, 255);

        // Checkbox
        s.checkboxBg = MinimalD3D11::Color(255, 255, 255, 255);
        s.checkboxBgHover = MinimalD3D11::Color(240, 240, 240, 255);
        s.checkboxBorder = MinimalD3D11::Color(150, 150, 150, 255);
        s.checkboxCheck = MinimalD3D11::Color(0, 122, 204, 255);
        s.checkboxText = MinimalD3D11::Color(30, 30, 30, 255);

        // Switch
        s.switchTrackOff = MinimalD3D11::Color(180, 180, 180, 255);
        s.switchTrackOn = MinimalD3D11::Color(0, 122, 204, 255);
        s.switchThumb = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchThumbHover = MinimalD3D11::Color(245, 245, 245, 255);
        s.switchBorder = MinimalD3D11::Color(150, 150, 150, 255);

        // Slider
        s.sliderTrack = MinimalD3D11::Color(200, 200, 200, 255);
        s.sliderFill = MinimalD3D11::Color(0, 122, 204, 255);
        s.sliderThumb = MinimalD3D11::Color(80, 80, 80, 255);
        s.sliderThumbHover = MinimalD3D11::Color(60, 60, 60, 255);
        s.sliderThumbActive = MinimalD3D11::Color(0, 122, 204, 255);

        // ProgressBar
        s.progressBg = MinimalD3D11::Color(220, 220, 220, 255);
        s.progressFill = MinimalD3D11::Color(0, 122, 204, 255);
        s.progressBorder = MinimalD3D11::Color(180, 180, 180, 255);

        // Panel
        s.panelBg = MinimalD3D11::Color(250, 250, 250, 200);
        s.panelBorder = MinimalD3D11::Color(200, 200, 200, 255);
        s.panelHeader = MinimalD3D11::Color(240, 240, 240, 255);

        // Separator
        s.separator = MinimalD3D11::Color(200, 200, 200, 255);

        // ComboBox
        s.comboBg = MinimalD3D11::Color(255, 255, 255, 255);
        s.comboBgHover = MinimalD3D11::Color(240, 240, 240, 255);
        s.comboBorder = MinimalD3D11::Color(180, 180, 180, 255);
        s.comboDropdownBg = MinimalD3D11::Color(255, 255, 255, 250);
        s.comboItemHover = MinimalD3D11::Color(230, 230, 230, 255);
        s.comboItemSelected = MinimalD3D11::Color(0, 122, 204, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(180, 180, 180, 255);
        s.colorPickerBg = MinimalD3D11::Color(255, 255, 255, 250);

        // KeyBind
        s.keyBindBg = MinimalD3D11::Color(255, 255, 255, 255);
        s.keyBindBgHover = MinimalD3D11::Color(240, 240, 240, 255);
        s.keyBindBgActive = MinimalD3D11::Color(0, 122, 204, 255);
        s.keyBindBorder = MinimalD3D11::Color(180, 180, 180, 255);

        // Tab
        s.tabBg = MinimalD3D11::Color(240, 240, 240, 255);
        s.tabBgHover = MinimalD3D11::Color(230, 230, 230, 255);
        s.tabBgActive = MinimalD3D11::Color(255, 255, 255, 255);
        s.tabBorder = MinimalD3D11::Color(200, 200, 200, 255);
        s.tabText = MinimalD3D11::Color(100, 100, 100, 255);
        s.tabTextActive = MinimalD3D11::Color(30, 30, 30, 255);
        s.tabUnderline = MinimalD3D11::Color(0, 122, 204, 255);

        // Child/Container
        s.childBg = MinimalD3D11::Color(250, 250, 250, 200);
        s.childBorder = MinimalD3D11::Color(200, 200, 200, 255);

        // Group box
        s.groupBg = MinimalD3D11::Color(248, 248, 248, 200);
        s.groupBorder = MinimalD3D11::Color(200, 200, 200, 255);
        s.groupTitleBg = MinimalD3D11::Color(240, 240, 240, 255);

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(255, 255, 225, 250);
        s.tooltipBorder = MinimalD3D11::Color(150, 150, 150, 255);
        s.tooltipText = MinimalD3D11::Color(30, 30, 30, 255);

        // Text
        s.textPrimary = MinimalD3D11::Color(30, 30, 30, 255);
        s.textSecondary = MinimalD3D11::Color(100, 100, 100, 255);
        s.textDisabled = MinimalD3D11::Color(160, 160, 160, 255);

        // Metrics (same as dark skin)
        s.titleBarHeight = 32.0f;
        s.scrollbarWidth = 14.0f;
        s.borderRadius = 6.0f;
        s.borderWidth = 1.0f;
        s.lineNumberWidth = 60.0f;
        s.fontSize = 18.0f;        // Base font size for text editor
        s.charWidth = 10.8f;       // Adjusted for larger font
        s.lineHeight = 26.0f;      // Increased for readability

        // Widget metrics
        s.widgetHeight = 32.0f;    // Taller widgets for 4K
        s.widgetSpacing = 10.0f;
        s.widgetPadding = 14.0f;
        s.checkboxSize = 24.0f;    // Larger checkboxes for 4K
        s.sliderThumbSize = 22.0f; // Larger slider thumbs for 4K
        s.widgetFontSize = 16.0f;  // Widget label font size (was 14)
        s.keyBindFontSize = 16.0f; // KeyBind box text (was 14)
        s.progressBarFontSize = 16.0f; // Progress bar text (was 14)
        s.titleFontSize = 15.0f;   // Window title font size (was 13)
        s.buttonFontSize = 16.0f;  // Button text font size (was 14)

        // Tab metrics
        s.tabHeight = 34.0f;       // Taller tabs for 4K
        s.tabPadding = 14.0f;
        s.tabSpacing = 3.0f;
        s.tabUnderlineHeight = 3.0f;

        // Layout metrics
        s.indentWidth = 20.0f;
        s.childPadding = 8.0f;
        s.groupPadding = 10.0f;
        s.tooltipPadding = 8.0f;

        s.fontName = "Consolas";
        s.widgetFontName = "Segoe UI";

        return s;
    }

    // Blue/Cyan theme skin (game-friendly cool tones)
    inline Skin CreateBlueSkin() {
        Skin s = CreateDarkSkin();  // Start from dark as base

        // Window - deep blue
        s.windowBg = MinimalD3D11::Color(15, 25, 40, 250);
        s.windowBgGradient = MinimalD3D11::Color(10, 20, 35, 250);
        s.windowBorder = MinimalD3D11::Color(40, 80, 120, 255);
        s.windowBorderFocused = MinimalD3D11::Color(0, 180, 220, 255);
        s.titleBarBg = MinimalD3D11::Color(20, 40, 65, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(15, 35, 55, 255);
        s.titleText = MinimalD3D11::Color(180, 220, 255, 255);

        // Scrollbar
        s.scrollbarBg = MinimalD3D11::Color(15, 25, 40, 255);
        s.scrollbarThumb = MinimalD3D11::Color(50, 100, 150, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(60, 120, 180, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(0, 180, 220, 255);

        // Editor
        s.editorBg = MinimalD3D11::Color(12, 22, 35, 255);
        s.editorSelection = MinimalD3D11::Color(30, 80, 130, 200);
        s.editorCurrentLine = MinimalD3D11::Color(20, 35, 55, 255);

        // Button - cyan accent
        s.buttonBg = MinimalD3D11::Color(30, 60, 90, 255);
        s.buttonBgHover = MinimalD3D11::Color(40, 80, 120, 255);
        s.buttonBgActive = MinimalD3D11::Color(0, 140, 180, 255);
        s.buttonBorder = MinimalD3D11::Color(50, 100, 150, 255);

        // Checkbox
        s.checkboxBg = MinimalD3D11::Color(25, 45, 70, 255);
        s.checkboxBgHover = MinimalD3D11::Color(35, 60, 90, 255);
        s.checkboxBorder = MinimalD3D11::Color(50, 100, 150, 255);
        s.checkboxCheck = MinimalD3D11::Color(0, 200, 255, 255);

        // Switch
        s.switchTrackOff = MinimalD3D11::Color(35, 60, 90, 255);
        s.switchTrackOn = MinimalD3D11::Color(0, 180, 220, 255);
        s.switchThumb = MinimalD3D11::Color(200, 230, 255, 255);
        s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchBorder = MinimalD3D11::Color(50, 100, 150, 255);

        // Slider
        s.sliderTrack = MinimalD3D11::Color(25, 45, 70, 255);
        s.sliderFill = MinimalD3D11::Color(0, 180, 220, 255);
        s.sliderThumbActive = MinimalD3D11::Color(0, 200, 255, 255);

        // Progress
        s.progressBg = MinimalD3D11::Color(25, 45, 70, 255);
        s.progressFill = MinimalD3D11::Color(0, 180, 220, 255);
        s.progressBorder = MinimalD3D11::Color(40, 80, 120, 255);

        // Panel
        s.panelBg = MinimalD3D11::Color(18, 32, 50, 200);
        s.panelBorder = MinimalD3D11::Color(40, 80, 120, 255);
        s.panelHeader = MinimalD3D11::Color(25, 45, 70, 255);

        // Separator
        s.separator = MinimalD3D11::Color(40, 80, 120, 255);

        // ComboBox
        s.comboBg = MinimalD3D11::Color(30, 55, 85, 255);
        s.comboBgHover = MinimalD3D11::Color(40, 75, 110, 255);
        s.comboBorder = MinimalD3D11::Color(50, 100, 150, 255);
        s.comboDropdownBg = MinimalD3D11::Color(20, 40, 60, 250);
        s.comboItemHover = MinimalD3D11::Color(35, 70, 105, 255);
        s.comboItemSelected = MinimalD3D11::Color(0, 160, 200, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(50, 100, 150, 255);
        s.colorPickerBg = MinimalD3D11::Color(20, 40, 60, 250);

        // KeyBind
        s.keyBindBg = MinimalD3D11::Color(30, 55, 85, 255);
        s.keyBindBgHover = MinimalD3D11::Color(40, 75, 110, 255);
        s.keyBindBgActive = MinimalD3D11::Color(0, 160, 200, 255);
        s.keyBindBorder = MinimalD3D11::Color(50, 100, 150, 255);

        // Tab - deep blue
        s.tabBg = MinimalD3D11::Color(25, 45, 70, 255);
        s.tabBgHover = MinimalD3D11::Color(35, 60, 95, 255);
        s.tabBgActive = MinimalD3D11::Color(40, 75, 115, 255);
        s.tabBorder = MinimalD3D11::Color(50, 100, 150, 255);
        s.tabText = MinimalD3D11::Color(140, 180, 220, 255);
        s.tabTextActive = MinimalD3D11::Color(200, 230, 255, 255);
        s.tabUnderline = MinimalD3D11::Color(0, 180, 220, 255);

        // Child/Container
        s.childBg = MinimalD3D11::Color(18, 32, 52, 240);
        s.childBorder = MinimalD3D11::Color(50, 100, 150, 255);

        // Group box
        s.groupBg = MinimalD3D11::Color(20, 38, 58, 245);
        s.groupBorder = MinimalD3D11::Color(50, 100, 150, 255);
        s.groupTitleBg = MinimalD3D11::Color(30, 55, 85, 255);

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(15, 30, 50, 250);
        s.tooltipBorder = MinimalD3D11::Color(50, 100, 150, 255);
        s.tooltipText = MinimalD3D11::Color(200, 230, 255, 255);

        return s;
    }

    // High contrast skin (accessibility-friendly)
    inline Skin CreateHighContrastSkin() {
        Skin s = CreateDarkSkin();  // Start from dark as base

        // Window - pure black background
        s.windowBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.windowBgGradient = MinimalD3D11::Color(0, 0, 0, 255);
        s.windowBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.windowBorderFocused = MinimalD3D11::Color(255, 255, 0, 255);
        s.titleBarBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(0, 0, 0, 255);
        s.titleText = MinimalD3D11::Color(255, 255, 255, 255);
        s.titleTextShadow = MinimalD3D11::Color(0, 0, 0, 0);

        // Scrollbar
        s.scrollbarBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.scrollbarThumb = MinimalD3D11::Color(255, 255, 255, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(255, 255, 0, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(0, 255, 255, 255);

        // Editor
        s.editorBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.editorText = MinimalD3D11::Color(255, 255, 255, 255);
        s.editorLineNumbers = MinimalD3D11::Color(255, 255, 255, 255);
        s.editorLineNumberBg = MinimalD3D11::Color(30, 30, 30, 255);
        s.editorCursor = MinimalD3D11::Color(255, 255, 0, 255);
        s.editorSelection = MinimalD3D11::Color(0, 0, 180, 255);
        s.editorCurrentLine = MinimalD3D11::Color(30, 30, 30, 255);

        // Lua Syntax - high contrast colors
        s.luaKeyword = MinimalD3D11::Color(255, 128, 255, 255);
        s.luaString = MinimalD3D11::Color(128, 255, 128, 255);
        s.luaNumber = MinimalD3D11::Color(255, 200, 100, 255);
        s.luaComment = MinimalD3D11::Color(128, 128, 128, 255);
        s.luaFunction = MinimalD3D11::Color(128, 200, 255, 255);
        s.luaOperator = MinimalD3D11::Color(255, 255, 255, 255);
        s.luaBuiltin = MinimalD3D11::Color(255, 100, 100, 255);

        // Button - white outline
        s.buttonBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.buttonBgHover = MinimalD3D11::Color(60, 60, 60, 255);
        s.buttonBgActive = MinimalD3D11::Color(255, 255, 0, 255);
        s.buttonBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.buttonText = MinimalD3D11::Color(255, 255, 255, 255);

        // Checkbox
        s.checkboxBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.checkboxBgHover = MinimalD3D11::Color(60, 60, 60, 255);
        s.checkboxBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.checkboxCheck = MinimalD3D11::Color(0, 255, 0, 255);
        s.checkboxText = MinimalD3D11::Color(255, 255, 255, 255);

        // Switch
        s.switchTrackOff = MinimalD3D11::Color(40, 40, 40, 255);
        s.switchTrackOn = MinimalD3D11::Color(0, 180, 0, 255);
        s.switchThumb = MinimalD3D11::Color(0, 255, 0, 255);
        s.switchThumbHover = MinimalD3D11::Color(150, 255, 150, 255);
        s.switchBorder = MinimalD3D11::Color(255, 255, 255, 255);

        // Slider
        s.sliderTrack = MinimalD3D11::Color(80, 80, 80, 255);
        s.sliderFill = MinimalD3D11::Color(0, 255, 255, 255);
        s.sliderThumb = MinimalD3D11::Color(255, 255, 255, 255);
        s.sliderThumbHover = MinimalD3D11::Color(255, 255, 0, 255);
        s.sliderThumbActive = MinimalD3D11::Color(0, 255, 255, 255);

        // Progress
        s.progressBg = MinimalD3D11::Color(40, 40, 40, 255);
        s.progressFill = MinimalD3D11::Color(0, 255, 0, 255);
        s.progressBorder = MinimalD3D11::Color(255, 255, 255, 255);

        // Panel
        s.panelBg = MinimalD3D11::Color(20, 20, 20, 255);
        s.panelBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.panelHeader = MinimalD3D11::Color(40, 40, 40, 255);

        // Separator
        s.separator = MinimalD3D11::Color(255, 255, 255, 255);

        // ComboBox
        s.comboBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.comboBgHover = MinimalD3D11::Color(60, 60, 60, 255);
        s.comboBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.comboDropdownBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.comboItemHover = MinimalD3D11::Color(80, 80, 80, 255);
        s.comboItemSelected = MinimalD3D11::Color(0, 0, 180, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.colorPickerBg = MinimalD3D11::Color(30, 30, 30, 255);

        // KeyBind
        s.keyBindBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.keyBindBgHover = MinimalD3D11::Color(60, 60, 60, 255);
        s.keyBindBgActive = MinimalD3D11::Color(255, 255, 0, 255);
        s.keyBindBorder = MinimalD3D11::Color(255, 255, 255, 255);

        // Text - pure white
        s.textPrimary = MinimalD3D11::Color(255, 255, 255, 255);
        s.textSecondary = MinimalD3D11::Color(200, 200, 200, 255);
        s.textDisabled = MinimalD3D11::Color(128, 128, 128, 255);

        // Tab - high contrast
        s.tabBg = MinimalD3D11::Color(0, 0, 0, 255);
        s.tabBgHover = MinimalD3D11::Color(60, 60, 60, 255);
        s.tabBgActive = MinimalD3D11::Color(40, 40, 40, 255);
        s.tabBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.tabText = MinimalD3D11::Color(200, 200, 200, 255);
        s.tabTextActive = MinimalD3D11::Color(255, 255, 255, 255);
        s.tabUnderline = MinimalD3D11::Color(0, 255, 255, 255);

        // Child/Container
        s.childBg = MinimalD3D11::Color(10, 10, 10, 240);
        s.childBorder = MinimalD3D11::Color(255, 255, 255, 255);

        // Group box
        s.groupBg = MinimalD3D11::Color(20, 20, 20, 245);
        s.groupBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.groupTitleBg = MinimalD3D11::Color(40, 40, 40, 255);

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(0, 0, 0, 250);
        s.tooltipBorder = MinimalD3D11::Color(255, 255, 255, 255);
        s.tooltipText = MinimalD3D11::Color(255, 255, 255, 255);

        return s;
    }

    // Purple/Gaming skin (modern gaming aesthetic)
    inline Skin CreateGamingSkin() {
        Skin s = CreateDarkSkin();

        // Window - deep purple/black
        s.windowBg = MinimalD3D11::Color(18, 12, 28, 250);
        s.windowBgGradient = MinimalD3D11::Color(12, 8, 20, 250);
        s.windowBorder = MinimalD3D11::Color(80, 40, 120, 255);
        s.windowBorderFocused = MinimalD3D11::Color(180, 80, 255, 255);
        s.titleBarBg = MinimalD3D11::Color(35, 20, 55, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(25, 15, 40, 255);
        s.titleText = MinimalD3D11::Color(220, 180, 255, 255);

        // Scrollbar
        s.scrollbarBg = MinimalD3D11::Color(18, 12, 28, 255);
        s.scrollbarThumb = MinimalD3D11::Color(100, 50, 150, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(140, 70, 200, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(180, 80, 255, 255);

        // Editor
        s.editorBg = MinimalD3D11::Color(15, 10, 22, 255);
        s.editorSelection = MinimalD3D11::Color(80, 40, 120, 200);
        s.editorCurrentLine = MinimalD3D11::Color(25, 18, 38, 255);

        // Button - purple/magenta accent
        s.buttonBg = MinimalD3D11::Color(55, 30, 80, 255);
        s.buttonBgHover = MinimalD3D11::Color(80, 45, 115, 255);
        s.buttonBgActive = MinimalD3D11::Color(160, 60, 220, 255);
        s.buttonBorder = MinimalD3D11::Color(100, 50, 150, 255);

        // Checkbox
        s.checkboxBg = MinimalD3D11::Color(40, 25, 60, 255);
        s.checkboxBgHover = MinimalD3D11::Color(55, 35, 80, 255);
        s.checkboxBorder = MinimalD3D11::Color(100, 50, 150, 255);
        s.checkboxCheck = MinimalD3D11::Color(200, 100, 255, 255);

        // Switch
        s.switchTrackOff = MinimalD3D11::Color(50, 35, 75, 255);
        s.switchTrackOn = MinimalD3D11::Color(180, 80, 255, 255);
        s.switchThumb = MinimalD3D11::Color(230, 200, 255, 255);
        s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchBorder = MinimalD3D11::Color(100, 50, 150, 255);

        // Slider
        s.sliderTrack = MinimalD3D11::Color(40, 25, 60, 255);
        s.sliderFill = MinimalD3D11::Color(180, 80, 255, 255);
        s.sliderThumbActive = MinimalD3D11::Color(220, 120, 255, 255);

        // Progress
        s.progressBg = MinimalD3D11::Color(40, 25, 60, 255);
        s.progressFill = MinimalD3D11::Color(180, 80, 255, 255);
        s.progressBorder = MinimalD3D11::Color(80, 40, 120, 255);

        // Panel
        s.panelBg = MinimalD3D11::Color(25, 16, 38, 200);
        s.panelBorder = MinimalD3D11::Color(80, 40, 120, 255);
        s.panelHeader = MinimalD3D11::Color(40, 25, 60, 255);

        // Separator
        s.separator = MinimalD3D11::Color(80, 40, 120, 255);

        // ComboBox
        s.comboBg = MinimalD3D11::Color(50, 30, 75, 255);
        s.comboBgHover = MinimalD3D11::Color(70, 40, 100, 255);
        s.comboBorder = MinimalD3D11::Color(100, 50, 150, 255);
        s.comboDropdownBg = MinimalD3D11::Color(30, 18, 45, 250);
        s.comboItemHover = MinimalD3D11::Color(60, 35, 90, 255);
        s.comboItemSelected = MinimalD3D11::Color(140, 60, 200, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(100, 50, 150, 255);
        s.colorPickerBg = MinimalD3D11::Color(30, 18, 45, 250);

        // KeyBind
        s.keyBindBg = MinimalD3D11::Color(50, 30, 75, 255);
        s.keyBindBgHover = MinimalD3D11::Color(70, 40, 100, 255);
        s.keyBindBgActive = MinimalD3D11::Color(160, 60, 220, 255);
        s.keyBindBorder = MinimalD3D11::Color(100, 50, 150, 255);

        // Tab - purple gaming
        s.tabBg = MinimalD3D11::Color(40, 25, 60, 255);
        s.tabBgHover = MinimalD3D11::Color(60, 35, 90, 255);
        s.tabBgActive = MinimalD3D11::Color(70, 42, 105, 255);
        s.tabBorder = MinimalD3D11::Color(100, 50, 150, 255);
        s.tabText = MinimalD3D11::Color(180, 150, 210, 255);
        s.tabTextActive = MinimalD3D11::Color(230, 200, 255, 255);
        s.tabUnderline = MinimalD3D11::Color(180, 80, 255, 255);

        // Child/Container
        s.childBg = MinimalD3D11::Color(22, 15, 35, 240);
        s.childBorder = MinimalD3D11::Color(100, 50, 150, 255);

        // Group box
        s.groupBg = MinimalD3D11::Color(28, 18, 42, 245);
        s.groupBorder = MinimalD3D11::Color(100, 50, 150, 255);
        s.groupTitleBg = MinimalD3D11::Color(45, 28, 68, 255);

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(20, 12, 30, 250);
        s.tooltipBorder = MinimalD3D11::Color(100, 50, 150, 255);
        s.tooltipText = MinimalD3D11::Color(230, 200, 255, 255);

        return s;
    }

    // Hello Kitty / Cinnamoroll theme - soft baby blue and white with pink accents
    inline Skin CreateHelloKittySkin() {
        Skin s = CreateDarkSkin();

        // Window - soft baby blue with white tones
        s.windowBg = MinimalD3D11::Color(235, 245, 255, 250);
        s.windowBgGradient = MinimalD3D11::Color(220, 235, 250, 250);
        s.windowBorder = MinimalD3D11::Color(180, 210, 240, 255);
        s.windowBorderFocused = MinimalD3D11::Color(255, 150, 180, 255);  // Pink focus
        s.titleBarBg = MinimalD3D11::Color(160, 200, 240, 255);  // Cinnamoroll blue
        s.titleBarBgGradient = MinimalD3D11::Color(140, 185, 230, 255);
        s.titleText = MinimalD3D11::Color(80, 80, 100, 255);
        s.titleTextShadow = MinimalD3D11::Color(255, 255, 255, 80);

        // Scrollbar
        s.scrollbarBg = MinimalD3D11::Color(230, 240, 250, 255);
        s.scrollbarThumb = MinimalD3D11::Color(180, 210, 240, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(160, 195, 235, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(255, 150, 180, 255);

        // Editor
        s.editorBg = MinimalD3D11::Color(250, 252, 255, 255);
        s.editorText = MinimalD3D11::Color(60, 60, 80, 255);
        s.editorLineNumbers = MinimalD3D11::Color(150, 170, 200, 255);
        s.editorLineNumberBg = MinimalD3D11::Color(235, 245, 255, 255);
        s.editorCursor = MinimalD3D11::Color(255, 120, 160, 255);  // Pink cursor
        s.editorSelection = MinimalD3D11::Color(255, 200, 220, 180);  // Light pink selection
        s.editorCurrentLine = MinimalD3D11::Color(245, 250, 255, 255);

        // Lua syntax - soft pastel colors
        s.luaKeyword = MinimalD3D11::Color(200, 120, 180, 255);   // Pink-purple
        s.luaString = MinimalD3D11::Color(120, 180, 140, 255);    // Soft green
        s.luaNumber = MinimalD3D11::Color(255, 160, 120, 255);    // Peach
        s.luaComment = MinimalD3D11::Color(160, 180, 200, 255);   // Soft blue-gray
        s.luaFunction = MinimalD3D11::Color(100, 160, 220, 255);  // Sky blue
        s.luaOperator = MinimalD3D11::Color(180, 140, 200, 255);  // Lavender
        s.luaBuiltin = MinimalD3D11::Color(255, 140, 160, 255);   // Pink

        // Button - soft pink
        s.buttonBg = MinimalD3D11::Color(255, 200, 215, 255);
        s.buttonBgHover = MinimalD3D11::Color(255, 180, 200, 255);
        s.buttonBgActive = MinimalD3D11::Color(255, 150, 180, 255);
        s.buttonBorder = MinimalD3D11::Color(255, 160, 190, 255);
        s.buttonText = MinimalD3D11::Color(100, 60, 80, 255);

        // Checkbox
        s.checkboxBg = MinimalD3D11::Color(250, 252, 255, 255);
        s.checkboxBgHover = MinimalD3D11::Color(255, 230, 240, 255);
        s.checkboxBorder = MinimalD3D11::Color(200, 180, 200, 255);
        s.checkboxCheck = MinimalD3D11::Color(255, 120, 160, 255);  // Pink check
        s.checkboxText = MinimalD3D11::Color(80, 80, 100, 255);

        // Switch
        s.switchTrackOff = MinimalD3D11::Color(220, 210, 225, 255);
        s.switchTrackOn = MinimalD3D11::Color(255, 150, 180, 255);
        s.switchThumb = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchThumbHover = MinimalD3D11::Color(255, 240, 245, 255);
        s.switchBorder = MinimalD3D11::Color(200, 180, 200, 255);

        // Slider
        s.sliderTrack = MinimalD3D11::Color(220, 230, 245, 255);
        s.sliderFill = MinimalD3D11::Color(255, 150, 180, 255);  // Pink fill
        s.sliderThumb = MinimalD3D11::Color(255, 180, 200, 255);
        s.sliderThumbHover = MinimalD3D11::Color(255, 160, 185, 255);
        s.sliderThumbActive = MinimalD3D11::Color(255, 120, 160, 255);

        // Progress
        s.progressBg = MinimalD3D11::Color(230, 240, 250, 255);
        s.progressFill = MinimalD3D11::Color(160, 200, 240, 255);  // Cinnamoroll blue
        s.progressBorder = MinimalD3D11::Color(180, 210, 240, 255);

        // Panel
        s.panelBg = MinimalD3D11::Color(245, 250, 255, 220);
        s.panelBorder = MinimalD3D11::Color(200, 220, 245, 255);
        s.panelHeader = MinimalD3D11::Color(220, 235, 255, 255);

        // Separator
        s.separator = MinimalD3D11::Color(200, 220, 245, 255);

        // ComboBox
        s.comboBg = MinimalD3D11::Color(250, 252, 255, 255);
        s.comboBgHover = MinimalD3D11::Color(240, 248, 255, 255);
        s.comboBorder = MinimalD3D11::Color(180, 210, 240, 255);
        s.comboDropdownBg = MinimalD3D11::Color(255, 255, 255, 252);
        s.comboItemHover = MinimalD3D11::Color(255, 220, 235, 255);
        s.comboItemSelected = MinimalD3D11::Color(255, 180, 200, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(200, 180, 200, 255);
        s.colorPickerBg = MinimalD3D11::Color(255, 252, 255, 252);

        // KeyBind
        s.keyBindBg = MinimalD3D11::Color(250, 252, 255, 255);
        s.keyBindBgHover = MinimalD3D11::Color(255, 240, 248, 255);
        s.keyBindBgActive = MinimalD3D11::Color(255, 180, 200, 255);
        s.keyBindBorder = MinimalD3D11::Color(200, 180, 210, 255);

        // Text
        s.textPrimary = MinimalD3D11::Color(80, 80, 100, 255);
        s.textSecondary = MinimalD3D11::Color(130, 140, 160, 255);
        s.textDisabled = MinimalD3D11::Color(180, 190, 200, 255);

        // Tab - soft blue with pink accents
        s.tabBg = MinimalD3D11::Color(220, 235, 250, 255);
        s.tabBgHover = MinimalD3D11::Color(200, 225, 248, 255);
        s.tabBgActive = MinimalD3D11::Color(245, 250, 255, 255);
        s.tabBorder = MinimalD3D11::Color(180, 210, 240, 255);
        s.tabText = MinimalD3D11::Color(100, 120, 150, 255);
        s.tabTextActive = MinimalD3D11::Color(80, 80, 100, 255);
        s.tabUnderline = MinimalD3D11::Color(255, 150, 180, 255);

        // Child/Container
        s.childBg = MinimalD3D11::Color(248, 252, 255, 240);
        s.childBorder = MinimalD3D11::Color(200, 220, 245, 255);

        // Group box
        s.groupBg = MinimalD3D11::Color(245, 250, 255, 245);
        s.groupBorder = MinimalD3D11::Color(200, 220, 245, 255);
        s.groupTitleBg = MinimalD3D11::Color(220, 235, 255, 255);

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(255, 255, 245, 250);
        s.tooltipBorder = MinimalD3D11::Color(200, 180, 200, 255);
        s.tooltipText = MinimalD3D11::Color(80, 80, 100, 255);

        return s;
    }

    // Pastel Pink theme - soft, cute, kawaii pink aesthetic
    inline Skin CreatePastelPinkSkin() {
        Skin s = CreateDarkSkin();

        // Window - soft dusty rose/mauve dark background
        s.windowBg = MinimalD3D11::Color(48, 36, 42, 250);
        s.windowBgGradient = MinimalD3D11::Color(42, 32, 38, 250);
        s.windowBorder = MinimalD3D11::Color(220, 170, 190, 255);
        s.windowBorderFocused = MinimalD3D11::Color(255, 182, 193, 255);  // Light pink
        s.titleBarBg = MinimalD3D11::Color(75, 55, 65, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(65, 48, 58, 255);
        s.titleText = MinimalD3D11::Color(255, 220, 230, 255);

        // Scrollbar - soft pink
        s.scrollbarBg = MinimalD3D11::Color(48, 36, 42, 255);
        s.scrollbarThumb = MinimalD3D11::Color(200, 150, 170, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(225, 175, 195, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(255, 182, 193, 255);

        // Editor - warm mauve tint
        s.editorBg = MinimalD3D11::Color(42, 32, 38, 255);
        s.editorSelection = MinimalD3D11::Color(255, 182, 193, 150);
        s.editorCurrentLine = MinimalD3D11::Color(55, 42, 50, 255);

        // Button - cute soft pink
        s.buttonBg = MinimalD3D11::Color(200, 150, 170, 255);
        s.buttonBgHover = MinimalD3D11::Color(220, 175, 195, 255);
        s.buttonBgActive = MinimalD3D11::Color(255, 192, 203, 255);  // Classic pink
        s.buttonBorder = MinimalD3D11::Color(230, 180, 200, 255);
        s.buttonText = MinimalD3D11::Color(60, 40, 50, 255);

        // Checkbox - soft pink accents
        s.checkboxBg = MinimalD3D11::Color(65, 50, 58, 255);
        s.checkboxBgHover = MinimalD3D11::Color(85, 65, 75, 255);
        s.checkboxBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.checkboxCheck = MinimalD3D11::Color(255, 182, 193, 255);

        // Switch - soft pink
        s.switchTrackOff = MinimalD3D11::Color(75, 60, 68, 255);
        s.switchTrackOn = MinimalD3D11::Color(255, 140, 160, 255);
        s.switchThumb = MinimalD3D11::Color(255, 220, 230, 255);
        s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchBorder = MinimalD3D11::Color(200, 150, 170, 255);

        // Slider - cute pink fill
        s.sliderTrack = MinimalD3D11::Color(65, 50, 58, 255);
        s.sliderFill = MinimalD3D11::Color(255, 182, 193, 255);
        s.sliderThumb = MinimalD3D11::Color(255, 200, 210, 255);
        s.sliderThumbHover = MinimalD3D11::Color(255, 215, 225, 255);
        s.sliderThumbActive = MinimalD3D11::Color(255, 192, 203, 255);

        // Progress - soft pink
        s.progressBg = MinimalD3D11::Color(65, 50, 58, 255);
        s.progressFill = MinimalD3D11::Color(255, 182, 193, 255);
        s.progressBorder = MinimalD3D11::Color(200, 150, 170, 255);

        // Panel - dusty rose
        s.panelBg = MinimalD3D11::Color(55, 42, 50, 200);
        s.panelBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.panelHeader = MinimalD3D11::Color(75, 58, 68, 255);

        // Separator - soft pink
        s.separator = MinimalD3D11::Color(180, 140, 160, 255);

        // ComboBox - cute pink
        s.comboBg = MinimalD3D11::Color(85, 65, 75, 255);
        s.comboBgHover = MinimalD3D11::Color(110, 85, 98, 255);
        s.comboBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.comboDropdownBg = MinimalD3D11::Color(58, 45, 52, 250);
        s.comboItemHover = MinimalD3D11::Color(100, 78, 88, 255);
        s.comboItemSelected = MinimalD3D11::Color(255, 182, 193, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.colorPickerBg = MinimalD3D11::Color(58, 45, 52, 250);

        // KeyBind - cute pink
        s.keyBindBg = MinimalD3D11::Color(85, 65, 75, 255);
        s.keyBindBgHover = MinimalD3D11::Color(110, 85, 98, 255);
        s.keyBindBgActive = MinimalD3D11::Color(255, 182, 193, 255);
        s.keyBindBorder = MinimalD3D11::Color(200, 150, 170, 255);

        // Tab - dark pink
        s.tabBg = MinimalD3D11::Color(65, 50, 58, 255);
        s.tabBgHover = MinimalD3D11::Color(85, 65, 75, 255);
        s.tabBgActive = MinimalD3D11::Color(95, 75, 85, 255);
        s.tabBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.tabText = MinimalD3D11::Color(200, 170, 185, 255);
        s.tabTextActive = MinimalD3D11::Color(255, 215, 225, 255);
        s.tabUnderline = MinimalD3D11::Color(255, 182, 193, 255);

        // Child/Container - dark dusty rose
        s.childBg = MinimalD3D11::Color(52, 40, 46, 240);
        s.childBorder = MinimalD3D11::Color(200, 150, 170, 255);

        // Group box - slightly lighter dark pink
        s.groupBg = MinimalD3D11::Color(58, 45, 52, 245);
        s.groupBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.groupTitleBg = MinimalD3D11::Color(75, 58, 68, 255);

        // Tooltip - dark with pink border
        s.tooltipBg = MinimalD3D11::Color(50, 38, 45, 250);
        s.tooltipBorder = MinimalD3D11::Color(200, 150, 170, 255);
        s.tooltipText = MinimalD3D11::Color(255, 215, 225, 255);

        return s;
    }

    // Kawaii skin - soft pink/white fluffy aesthetic
    inline Skin CreateKawaiiSkin() {
        Skin s = CreateDarkSkin();

        // Window - soft cloudy white with pink tint
        s.windowBg = MinimalD3D11::Color(255, 245, 248, 250);
        s.windowBgGradient = MinimalD3D11::Color(252, 238, 243, 250);
        s.windowBorder = MinimalD3D11::Color(255, 200, 215, 255);
        s.windowBorderFocused = MinimalD3D11::Color(255, 170, 192, 255);
        s.titleBarBg = MinimalD3D11::Color(255, 218, 230, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(255, 200, 218, 255);
        s.titleText = MinimalD3D11::Color(180, 100, 130, 255);
        s.titleTextShadow = MinimalD3D11::Color(255, 230, 240, 100);

        // Scrollbar - fluffy pink
        s.scrollbarBg = MinimalD3D11::Color(255, 240, 245, 255);
        s.scrollbarThumb = MinimalD3D11::Color(255, 190, 210, 255);
        s.scrollbarThumbHover = MinimalD3D11::Color(255, 170, 195, 255);
        s.scrollbarThumbActive = MinimalD3D11::Color(255, 150, 180, 255);

        // Editor - soft cream white
        s.editorBg = MinimalD3D11::Color(255, 250, 252, 255);
        s.editorText = MinimalD3D11::Color(120, 80, 100, 255);
        s.editorLineNumbers = MinimalD3D11::Color(200, 150, 170, 255);
        s.editorLineNumberBg = MinimalD3D11::Color(255, 242, 247, 255);
        s.editorCursor = MinimalD3D11::Color(255, 130, 170, 255);
        s.editorSelection = MinimalD3D11::Color(255, 200, 220, 180);
        s.editorCurrentLine = MinimalD3D11::Color(255, 235, 242, 255);

        // Lua Syntax - soft kawaii colors
        s.luaKeyword = MinimalD3D11::Color(230, 100, 150, 255);   // Soft pink
        s.luaString = MinimalD3D11::Color(180, 140, 200, 255);    // Lavender
        s.luaNumber = MinimalD3D11::Color(255, 150, 130, 255);    // Peach
        s.luaComment = MinimalD3D11::Color(180, 180, 190, 255);   // Soft gray
        s.luaFunction = MinimalD3D11::Color(200, 120, 180, 255);  // Rose
        s.luaOperator = MinimalD3D11::Color(170, 130, 160, 255);  // Dusty mauve
        s.luaBuiltin = MinimalD3D11::Color(150, 180, 220, 255);   // Sky blue

        // Button - cute rounded fluffy pink
        s.buttonBg = MinimalD3D11::Color(255, 210, 225, 255);
        s.buttonBgHover = MinimalD3D11::Color(255, 190, 210, 255);
        s.buttonBgActive = MinimalD3D11::Color(255, 170, 195, 255);
        s.buttonBorder = MinimalD3D11::Color(255, 180, 205, 255);
        s.buttonText = MinimalD3D11::Color(150, 90, 120, 255);

        // Checkbox - soft pink accents
        s.checkboxBg = MinimalD3D11::Color(255, 245, 250, 255);
        s.checkboxBgHover = MinimalD3D11::Color(255, 235, 245, 255);
        s.checkboxBorder = MinimalD3D11::Color(255, 190, 210, 255);
        s.checkboxCheck = MinimalD3D11::Color(255, 150, 180, 255);
        s.checkboxText = MinimalD3D11::Color(150, 100, 125, 255);

        // Switch - kawaii pink
        s.switchTrackOff = MinimalD3D11::Color(230, 220, 230, 255);
        s.switchTrackOn = MinimalD3D11::Color(255, 170, 200, 255);
        s.switchThumb = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchThumbHover = MinimalD3D11::Color(255, 245, 250, 255);
        s.switchBorder = MinimalD3D11::Color(255, 190, 210, 255);

        // Slider - fluffy pink gradient feel
        s.sliderTrack = MinimalD3D11::Color(255, 230, 240, 255);
        s.sliderFill = MinimalD3D11::Color(255, 180, 205, 255);
        s.sliderThumb = MinimalD3D11::Color(255, 200, 220, 255);
        s.sliderThumbHover = MinimalD3D11::Color(255, 170, 200, 255);
        s.sliderThumbActive = MinimalD3D11::Color(255, 150, 185, 255);

        // Progress - kawaii pink
        s.progressBg = MinimalD3D11::Color(255, 235, 245, 255);
        s.progressFill = MinimalD3D11::Color(255, 175, 200, 255);
        s.progressBorder = MinimalD3D11::Color(255, 200, 218, 255);

        // Panel - soft white with pink tint
        s.panelBg = MinimalD3D11::Color(255, 248, 252, 230);
        s.panelBorder = MinimalD3D11::Color(255, 200, 220, 255);
        s.panelHeader = MinimalD3D11::Color(255, 225, 238, 255);

        // Separator - gentle pink
        s.separator = MinimalD3D11::Color(255, 210, 225, 255);

        // ComboBox - cute soft pink
        s.comboBg = MinimalD3D11::Color(255, 245, 250, 255);
        s.comboBgHover = MinimalD3D11::Color(255, 235, 245, 255);
        s.comboBorder = MinimalD3D11::Color(255, 195, 215, 255);
        s.comboDropdownBg = MinimalD3D11::Color(255, 250, 253, 250);
        s.comboItemHover = MinimalD3D11::Color(255, 225, 238, 255);
        s.comboItemSelected = MinimalD3D11::Color(255, 200, 218, 255);

        // ColorPicker
        s.colorPickerBorder = MinimalD3D11::Color(255, 195, 215, 255);
        s.colorPickerBg = MinimalD3D11::Color(255, 250, 253, 250);

        // KeyBind - fluffy pink
        s.keyBindBg = MinimalD3D11::Color(255, 240, 248, 255);
        s.keyBindBgHover = MinimalD3D11::Color(255, 225, 238, 255);
        s.keyBindBgActive = MinimalD3D11::Color(255, 190, 215, 255);
        s.keyBindBorder = MinimalD3D11::Color(255, 195, 215, 255);

        // General text - soft dark pink for readability on white
        s.textPrimary = MinimalD3D11::Color(140, 90, 115, 255);
        s.textSecondary = MinimalD3D11::Color(180, 140, 160, 255);
        s.textDisabled = MinimalD3D11::Color(210, 180, 195, 255);

        // Tab - soft pink tabs
        s.tabBg = MinimalD3D11::Color(255, 230, 240, 255);
        s.tabBgHover = MinimalD3D11::Color(255, 215, 230, 255);
        s.tabBgActive = MinimalD3D11::Color(255, 200, 220, 255);
        s.tabBorder = MinimalD3D11::Color(255, 190, 210, 255);
        s.tabText = MinimalD3D11::Color(160, 110, 135, 255);
        s.tabTextActive = MinimalD3D11::Color(140, 80, 110, 255);
        s.tabUnderline = MinimalD3D11::Color(255, 160, 190, 255);

        // Child/Container - soft pink tint
        s.childBg = MinimalD3D11::Color(255, 248, 252, 240);
        s.childBorder = MinimalD3D11::Color(255, 200, 218, 255);

        // Group box - light pink background, readable
        s.groupBg = MinimalD3D11::Color(255, 240, 248, 245);
        s.groupBorder = MinimalD3D11::Color(255, 195, 215, 255);
        s.groupTitleBg = MinimalD3D11::Color(255, 210, 228, 255);

        // Tooltip - soft cream with pink border
        s.tooltipBg = MinimalD3D11::Color(255, 252, 255, 250);
        s.tooltipBorder = MinimalD3D11::Color(255, 200, 220, 255);
        s.tooltipText = MinimalD3D11::Color(140, 90, 115, 255);

        return s;
    }

    // Dracula theme - Purple/pink on dark gray
    inline Skin CreateDraculaSkin() {
        Skin s;

        // Dracula palette
        MinimalD3D11::Color bg(40, 42, 54, 255);
        MinimalD3D11::Color currentLine(68, 71, 90, 255);
        MinimalD3D11::Color foreground(248, 248, 242, 255);
        MinimalD3D11::Color comment(98, 114, 164, 255);
        MinimalD3D11::Color cyan(139, 233, 253, 255);
        MinimalD3D11::Color green(80, 250, 123, 255);
        MinimalD3D11::Color orange(255, 184, 108, 255);
        MinimalD3D11::Color pink(255, 121, 198, 255);
        MinimalD3D11::Color purple(189, 147, 249, 255);
        MinimalD3D11::Color red(255, 85, 85, 255);
        MinimalD3D11::Color yellow(241, 250, 140, 255);

        // Window
        s.windowBg = bg;
        s.windowBgGradient = MinimalD3D11::Color(35, 37, 48, 250);
        s.windowBorder = currentLine;
        s.windowBorderFocused = purple;
        s.titleBarBg = MinimalD3D11::Color(33, 34, 44, 255);
        s.titleBarBgGradient = MinimalD3D11::Color(28, 29, 38, 255);
        s.titleText = foreground;
        s.titleTextShadow = MinimalD3D11::Color(0, 0, 0, 100);

        // Scrollbar
        s.scrollbarBg = bg;
        s.scrollbarThumb = currentLine;
        s.scrollbarThumbHover = comment;
        s.scrollbarThumbActive = purple;

        // Text Editor
        s.editorBg = bg;
        s.editorText = foreground;
        s.editorLineNumbers = comment;
        s.editorLineNumberBg = MinimalD3D11::Color(33, 34, 44, 255);
        s.editorCursor = pink;
        s.editorSelection = MinimalD3D11::Color(68, 71, 90, 200);
        s.editorCurrentLine = currentLine;

        // Syntax
        s.luaKeyword = purple;
        s.luaString = yellow;
        s.luaNumber = purple;
        s.luaComment = comment;
        s.luaFunction = green;
        s.luaOperator = pink;
        s.luaBuiltin = cyan;

        // Button
        s.buttonBg = currentLine;
        s.buttonBgHover = MinimalD3D11::Color(78, 81, 100, 255);
        s.buttonBgActive = purple;
        s.buttonBorder = MinimalD3D11::Color(88, 91, 110, 255);
        s.buttonText = foreground;

        // Checkbox
        s.checkboxBg = currentLine;
        s.checkboxBgHover = MinimalD3D11::Color(78, 81, 100, 255);
        s.checkboxBorder = comment;
        s.checkboxCheck = green;
        s.checkboxText = foreground;

        // Switch
        s.switchTrackOff = currentLine;
        s.switchTrackOn = green;
        s.switchThumb = foreground;
        s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchBorder = comment;

        // Slider
        s.sliderTrack = currentLine;
        s.sliderFill = purple;
        s.sliderThumb = foreground;
        s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.sliderThumbActive = pink;

        // ProgressBar
        s.progressBg = currentLine;
        s.progressFill = cyan;
        s.progressBorder = comment;

        // Panel
        s.panelBg = MinimalD3D11::Color(33, 34, 44, 200);
        s.panelBorder = currentLine;
        s.panelHeader = currentLine;

        // Separator
        s.separator = currentLine;

        // ComboBox
        s.comboBg = currentLine;
        s.comboBgHover = MinimalD3D11::Color(78, 81, 100, 255);
        s.comboBorder = comment;
        s.comboDropdownBg = bg;
        s.comboItemHover = MinimalD3D11::Color(68, 71, 90, 255);
        s.comboItemSelected = purple;

        // ColorPicker
        s.colorPickerBorder = comment;
        s.colorPickerBg = bg;

        // KeyBind
        s.keyBindBg = currentLine;
        s.keyBindBgHover = MinimalD3D11::Color(78, 81, 100, 255);
        s.keyBindBgActive = purple;
        s.keyBindBorder = comment;

        // Tab
        s.tabBg = MinimalD3D11::Color(33, 34, 44, 255);
        s.tabBgHover = currentLine;
        s.tabBgActive = bg;
        s.tabBorder = currentLine;
        s.tabText = comment;
        s.tabTextActive = foreground;
        s.tabUnderline = pink;

        // Child/Container
        s.childBg = MinimalD3D11::Color(33, 34, 44, 200);
        s.childBorder = currentLine;

        // Group box
        s.groupBg = MinimalD3D11::Color(45, 47, 59, 200);
        s.groupBorder = currentLine;
        s.groupTitleBg = currentLine;

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(33, 34, 44, 245);
        s.tooltipBorder = purple;
        s.tooltipText = foreground;

        // Text
        s.textPrimary = foreground;
        s.textSecondary = comment;
        s.textDisabled = MinimalD3D11::Color(78, 81, 100, 255);

        // Metrics
        s.titleBarHeight = 32.0f;
        s.scrollbarWidth = 14.0f;
        s.borderRadius = 6.0f;
        s.borderWidth = 1.0f;
        s.lineNumberWidth = 60.0f;
        s.fontSize = 16.0f;
        s.charWidth = 9.6f;
        s.lineHeight = 24.0f;
        s.widgetHeight = 28.0f;
        s.widgetSpacing = 8.0f;
        s.widgetPadding = 12.0f;
        s.checkboxSize = 20.0f;
        s.sliderThumbSize = 18.0f;
        s.widgetFontSize = 14.0f;
        s.keyBindFontSize = 14.0f;
        s.progressBarFontSize = 14.0f;
        s.titleFontSize = 13.0f;
        s.buttonFontSize = 14.0f;
        s.tabHeight = 28.0f;
        s.tabPadding = 12.0f;
        s.tabSpacing = 2.0f;
        s.tabUnderlineHeight = 2.0f;
        s.indentWidth = 20.0f;
        s.childPadding = 8.0f;
        s.groupPadding = 10.0f;
        s.tooltipPadding = 8.0f;
        s.fontName = "Segoe UI";
        s.widgetFontName = "Segoe UI";

        return s;
    }

    // Nord theme - Arctic, north-bluish colors
    inline Skin CreateNordSkin() {
        Skin s;

        // Nord palette
        MinimalD3D11::Color nord0(46, 52, 64, 255);
        MinimalD3D11::Color nord1(59, 66, 82, 255);
        MinimalD3D11::Color nord2(67, 76, 94, 255);
        MinimalD3D11::Color nord3(76, 86, 106, 255);
        MinimalD3D11::Color nord4(216, 222, 233, 255);
        MinimalD3D11::Color nord6(236, 239, 244, 255);
        MinimalD3D11::Color nord7(143, 188, 187, 255);
        MinimalD3D11::Color nord8(136, 192, 208, 255);
        MinimalD3D11::Color nord10(94, 129, 172, 255);
        MinimalD3D11::Color nord11(191, 97, 106, 255);
        MinimalD3D11::Color nord13(235, 203, 139, 255);
        MinimalD3D11::Color nord14(163, 190, 140, 255);
        MinimalD3D11::Color nord15(180, 142, 173, 255);

        // Window
        s.windowBg = nord0;
        s.windowBgGradient = MinimalD3D11::Color(42, 47, 58, 250);
        s.windowBorder = nord2;
        s.windowBorderFocused = nord10;
        s.titleBarBg = nord1;
        s.titleBarBgGradient = MinimalD3D11::Color(53, 60, 76, 255);
        s.titleText = nord4;
        s.titleTextShadow = MinimalD3D11::Color(0, 0, 0, 100);

        // Scrollbar
        s.scrollbarBg = nord0;
        s.scrollbarThumb = nord2;
        s.scrollbarThumbHover = nord3;
        s.scrollbarThumbActive = nord10;

        // Text Editor
        s.editorBg = nord0;
        s.editorText = nord4;
        s.editorLineNumbers = nord3;
        s.editorLineNumberBg = nord1;
        s.editorCursor = nord8;
        s.editorSelection = MinimalD3D11::Color(94, 129, 172, 150);
        s.editorCurrentLine = nord1;

        // Syntax
        s.luaKeyword = nord15;
        s.luaString = nord14;
        s.luaNumber = nord15;
        s.luaComment = nord3;
        s.luaFunction = nord8;
        s.luaOperator = nord7;
        s.luaBuiltin = nord11;

        // Button
        s.buttonBg = nord2;
        s.buttonBgHover = nord3;
        s.buttonBgActive = nord10;
        s.buttonBorder = nord3;
        s.buttonText = nord4;

        // Checkbox
        s.checkboxBg = nord1;
        s.checkboxBgHover = nord2;
        s.checkboxBorder = nord3;
        s.checkboxCheck = nord14;
        s.checkboxText = nord4;

        // Switch
        s.switchTrackOff = nord2;
        s.switchTrackOn = nord14;
        s.switchThumb = nord6;
        s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.switchBorder = nord3;

        // Slider
        s.sliderTrack = nord1;
        s.sliderFill = nord8;
        s.sliderThumb = nord6;
        s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255);
        s.sliderThumbActive = nord10;

        // ProgressBar
        s.progressBg = nord1;
        s.progressFill = nord7;
        s.progressBorder = nord3;

        // Panel
        s.panelBg = MinimalD3D11::Color(59, 66, 82, 200);
        s.panelBorder = nord2;
        s.panelHeader = nord2;

        // Separator
        s.separator = nord2;

        // ComboBox
        s.comboBg = nord2;
        s.comboBgHover = nord3;
        s.comboBorder = nord3;
        s.comboDropdownBg = nord1;
        s.comboItemHover = nord2;
        s.comboItemSelected = nord10;

        // ColorPicker
        s.colorPickerBorder = nord3;
        s.colorPickerBg = nord1;

        // KeyBind
        s.keyBindBg = nord2;
        s.keyBindBgHover = nord3;
        s.keyBindBgActive = nord10;
        s.keyBindBorder = nord3;

        // Tab
        s.tabBg = nord1;
        s.tabBgHover = nord2;
        s.tabBgActive = nord0;
        s.tabBorder = nord2;
        s.tabText = nord3;
        s.tabTextActive = nord6;
        s.tabUnderline = nord8;

        // Child/Container
        s.childBg = MinimalD3D11::Color(52, 58, 70, 200);
        s.childBorder = nord2;

        // Group box
        s.groupBg = MinimalD3D11::Color(55, 62, 78, 200);
        s.groupBorder = nord2;
        s.groupTitleBg = nord2;

        // Tooltip
        s.tooltipBg = MinimalD3D11::Color(59, 66, 82, 245);
        s.tooltipBorder = nord8;
        s.tooltipText = nord4;

        // Text
        s.textPrimary = nord4;
        s.textSecondary = nord3;
        s.textDisabled = MinimalD3D11::Color(76, 86, 106, 180);

        // Metrics
        s.titleBarHeight = 32.0f;
        s.scrollbarWidth = 14.0f;
        s.borderRadius = 6.0f;
        s.borderWidth = 1.0f;
        s.lineNumberWidth = 60.0f;
        s.fontSize = 16.0f;
        s.charWidth = 9.6f;
        s.lineHeight = 24.0f;
        s.widgetHeight = 28.0f;
        s.widgetSpacing = 8.0f;
        s.widgetPadding = 12.0f;
        s.checkboxSize = 20.0f;
        s.sliderThumbSize = 18.0f;
        s.widgetFontSize = 14.0f;
        s.keyBindFontSize = 14.0f;
        s.progressBarFontSize = 14.0f;
        s.titleFontSize = 13.0f;
        s.buttonFontSize = 14.0f;
        s.tabHeight = 28.0f;
        s.tabPadding = 12.0f;
        s.tabSpacing = 2.0f;
        s.tabUnderlineHeight = 2.0f;
        s.indentWidth = 20.0f;
        s.childPadding = 8.0f;
        s.groupPadding = 10.0f;
        s.tooltipPadding = 8.0f;
        s.fontName = "Segoe UI";
        s.widgetFontName = "Segoe UI";

        return s;
    }

    // Tokyo Night theme - Deep blues with neon accents
    inline Skin CreateTokyoNightSkin() {
        Skin s = CreateDarkSkin();  // Start from dark base

        MinimalD3D11::Color bg(26, 27, 38, 255);
        MinimalD3D11::Color bgDark(22, 22, 30, 255);
        MinimalD3D11::Color bgHighlight(41, 46, 66, 255);
        MinimalD3D11::Color fg(169, 177, 214, 255);
        MinimalD3D11::Color fgDark(86, 95, 137, 255);
        MinimalD3D11::Color blue(122, 162, 247, 255);
        MinimalD3D11::Color cyan(125, 207, 255, 255);
        MinimalD3D11::Color magenta(187, 154, 247, 255);
        MinimalD3D11::Color green(158, 206, 106, 255);
        MinimalD3D11::Color red(247, 118, 142, 255);

        s.windowBg = bg; s.windowBgGradient = bgDark; s.windowBorder = bgHighlight; s.windowBorderFocused = blue;
        s.titleBarBg = bgDark; s.titleBarBgGradient = MinimalD3D11::Color(18, 18, 26, 255); s.titleText = fg;
        s.scrollbarBg = bg; s.scrollbarThumb = bgHighlight; s.scrollbarThumbHover = fgDark; s.scrollbarThumbActive = blue;
        s.editorBg = bg; s.editorText = fg; s.editorLineNumbers = fgDark; s.editorLineNumberBg = bgDark;
        s.editorCursor = magenta; s.editorSelection = MinimalD3D11::Color(122, 162, 247, 100); s.editorCurrentLine = bgHighlight;
        s.luaKeyword = magenta; s.luaString = green; s.luaNumber = magenta; s.luaComment = fgDark;
        s.luaFunction = blue; s.luaOperator = cyan; s.luaBuiltin = red;
        s.buttonBg = bgHighlight; s.buttonBgHover = MinimalD3D11::Color(55, 60, 82, 255); s.buttonBgActive = blue;
        s.buttonBorder = fgDark; s.buttonText = fg;
        s.checkboxBg = bgDark; s.checkboxBgHover = bgHighlight; s.checkboxBorder = fgDark; s.checkboxCheck = green; s.checkboxText = fg;
        s.switchTrackOff = bgHighlight; s.switchTrackOn = green; s.switchThumb = fg; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = fgDark;
        s.sliderTrack = bgDark; s.sliderFill = blue; s.sliderThumb = fg; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = magenta;
        s.progressBg = bgDark; s.progressFill = cyan; s.progressBorder = fgDark;
        s.panelBg = MinimalD3D11::Color(22, 22, 30, 200); s.panelBorder = bgHighlight; s.panelHeader = bgHighlight;
        s.separator = bgHighlight;
        s.comboBg = bgHighlight; s.comboBgHover = MinimalD3D11::Color(55, 60, 82, 255); s.comboBorder = fgDark;
        s.comboDropdownBg = bgDark; s.comboItemHover = bgHighlight; s.comboItemSelected = blue;
        s.colorPickerBorder = fgDark; s.colorPickerBg = bgDark;
        s.keyBindBg = bgHighlight; s.keyBindBgHover = MinimalD3D11::Color(55, 60, 82, 255); s.keyBindBgActive = magenta; s.keyBindBorder = fgDark;
        s.tabBg = bgDark; s.tabBgHover = bgHighlight; s.tabBgActive = bg; s.tabBorder = bgHighlight;
        s.tabText = fgDark; s.tabTextActive = fg; s.tabUnderline = magenta;
        s.childBg = MinimalD3D11::Color(24, 25, 34, 200); s.childBorder = bgHighlight;
        s.groupBg = MinimalD3D11::Color(28, 29, 40, 200); s.groupBorder = bgHighlight; s.groupTitleBg = bgHighlight;
        s.tooltipBg = MinimalD3D11::Color(22, 22, 30, 245); s.tooltipBorder = blue; s.tooltipText = fg;
        s.textPrimary = fg; s.textSecondary = fgDark; s.textDisabled = MinimalD3D11::Color(60, 65, 90, 255);

        return s;
    }

    // Catppuccin Mocha theme - Warm pastel colors on dark bg
    inline Skin CreateCatppuccinSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color base(30, 30, 46, 255);
        MinimalD3D11::Color mantle(24, 24, 37, 255);
        MinimalD3D11::Color surface0(49, 50, 68, 255);
        MinimalD3D11::Color surface1(69, 71, 90, 255);
        MinimalD3D11::Color surface2(88, 91, 112, 255);
        MinimalD3D11::Color overlay0(108, 112, 134, 255);
        MinimalD3D11::Color text(205, 214, 244, 255);
        MinimalD3D11::Color subtext0(166, 173, 200, 255);
        MinimalD3D11::Color lavender(180, 190, 254, 255);
        MinimalD3D11::Color blue(137, 180, 250, 255);
        MinimalD3D11::Color sapphire(116, 199, 236, 255);
        MinimalD3D11::Color green(166, 227, 161, 255);
        MinimalD3D11::Color mauve(203, 166, 247, 255);
        MinimalD3D11::Color pink(245, 194, 231, 255);
        MinimalD3D11::Color red(243, 139, 168, 255);

        s.windowBg = base; s.windowBgGradient = mantle; s.windowBorder = surface1; s.windowBorderFocused = mauve;
        s.titleBarBg = mantle; s.titleBarBgGradient = MinimalD3D11::Color(20, 20, 32, 255); s.titleText = text;
        s.scrollbarBg = base; s.scrollbarThumb = surface1; s.scrollbarThumbHover = surface2; s.scrollbarThumbActive = mauve;
        s.editorBg = base; s.editorText = text; s.editorLineNumbers = overlay0; s.editorLineNumberBg = mantle;
        s.editorCursor = pink; s.editorSelection = MinimalD3D11::Color(137, 180, 250, 100); s.editorCurrentLine = surface0;
        s.luaKeyword = mauve; s.luaString = green; s.luaNumber = mauve; s.luaComment = overlay0;
        s.luaFunction = blue; s.luaOperator = sapphire; s.luaBuiltin = red;
        s.buttonBg = surface0; s.buttonBgHover = surface1; s.buttonBgActive = mauve; s.buttonBorder = surface2; s.buttonText = text;
        s.checkboxBg = mantle; s.checkboxBgHover = surface0; s.checkboxBorder = surface2; s.checkboxCheck = green; s.checkboxText = text;
        s.switchTrackOff = surface0; s.switchTrackOn = green; s.switchThumb = text; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = surface2;
        s.sliderTrack = mantle; s.sliderFill = blue; s.sliderThumb = text; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = lavender;
        s.progressBg = mantle; s.progressFill = sapphire; s.progressBorder = surface2;
        s.panelBg = MinimalD3D11::Color(24, 24, 37, 200); s.panelBorder = surface0; s.panelHeader = surface0;
        s.separator = surface0;
        s.comboBg = surface0; s.comboBgHover = surface1; s.comboBorder = surface2;
        s.comboDropdownBg = mantle; s.comboItemHover = surface0; s.comboItemSelected = mauve;
        s.colorPickerBorder = surface2; s.colorPickerBg = mantle;
        s.keyBindBg = surface0; s.keyBindBgHover = surface1; s.keyBindBgActive = lavender; s.keyBindBorder = surface2;
        s.tabBg = mantle; s.tabBgHover = surface0; s.tabBgActive = base; s.tabBorder = surface0;
        s.tabText = subtext0; s.tabTextActive = text; s.tabUnderline = pink;
        s.childBg = MinimalD3D11::Color(26, 26, 40, 200); s.childBorder = surface0;
        s.groupBg = MinimalD3D11::Color(32, 32, 48, 200); s.groupBorder = surface0; s.groupTitleBg = surface0;
        s.tooltipBg = MinimalD3D11::Color(24, 24, 37, 245); s.tooltipBorder = lavender; s.tooltipText = text;
        s.textPrimary = text; s.textSecondary = subtext0; s.textDisabled = overlay0;

        return s;
    }

    // Gruvbox Dark theme - Warm retro colors
    inline Skin CreateGruvboxSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color bg0(40, 40, 40, 255);
        MinimalD3D11::Color bg1(60, 56, 54, 255);
        MinimalD3D11::Color bg2(80, 73, 69, 255);
        MinimalD3D11::Color bg3(102, 92, 84, 255);
        MinimalD3D11::Color fg0(251, 241, 199, 255);
        MinimalD3D11::Color fg1(235, 219, 178, 255);
        MinimalD3D11::Color fg3(189, 174, 147, 255);
        MinimalD3D11::Color red(251, 73, 52, 255);
        MinimalD3D11::Color green(184, 187, 38, 255);
        MinimalD3D11::Color yellow(250, 189, 47, 255);
        MinimalD3D11::Color aqua(142, 192, 124, 255);
        MinimalD3D11::Color orange(254, 128, 25, 255);

        s.windowBg = bg0; s.windowBgGradient = MinimalD3D11::Color(35, 35, 35, 250); s.windowBorder = bg2; s.windowBorderFocused = orange;
        s.titleBarBg = bg1; s.titleBarBgGradient = MinimalD3D11::Color(52, 48, 46, 255); s.titleText = fg1;
        s.scrollbarBg = bg0; s.scrollbarThumb = bg2; s.scrollbarThumbHover = bg3; s.scrollbarThumbActive = orange;
        s.editorBg = bg0; s.editorText = fg1; s.editorLineNumbers = fg3; s.editorLineNumberBg = bg1;
        s.editorCursor = orange; s.editorSelection = MinimalD3D11::Color(254, 128, 25, 100); s.editorCurrentLine = bg1;
        s.luaKeyword = orange; s.luaString = green; s.luaNumber = orange; s.luaComment = fg3;
        s.luaFunction = aqua; s.luaOperator = yellow; s.luaBuiltin = red;
        s.buttonBg = bg1; s.buttonBgHover = bg2; s.buttonBgActive = orange; s.buttonBorder = bg3; s.buttonText = fg1;
        s.checkboxBg = bg1; s.checkboxBgHover = bg2; s.checkboxBorder = bg3; s.checkboxCheck = aqua; s.checkboxText = fg1;
        s.switchTrackOff = bg2; s.switchTrackOn = aqua; s.switchThumb = fg0; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = bg3;
        s.sliderTrack = bg1; s.sliderFill = yellow; s.sliderThumb = fg0; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = orange;
        s.progressBg = bg1; s.progressFill = aqua; s.progressBorder = bg3;
        s.panelBg = MinimalD3D11::Color(60, 56, 54, 200); s.panelBorder = bg2; s.panelHeader = bg2;
        s.separator = bg2;
        s.comboBg = bg1; s.comboBgHover = bg2; s.comboBorder = bg3;
        s.comboDropdownBg = bg1; s.comboItemHover = bg2; s.comboItemSelected = orange;
        s.colorPickerBorder = bg3; s.colorPickerBg = bg1;
        s.keyBindBg = bg1; s.keyBindBgHover = bg2; s.keyBindBgActive = yellow; s.keyBindBorder = bg3;
        s.tabBg = bg1; s.tabBgHover = bg2; s.tabBgActive = bg0; s.tabBorder = bg2;
        s.tabText = fg3; s.tabTextActive = fg0; s.tabUnderline = yellow;
        s.childBg = MinimalD3D11::Color(50, 48, 47, 200); s.childBorder = bg2;
        s.groupBg = MinimalD3D11::Color(55, 52, 50, 200); s.groupBorder = bg2; s.groupTitleBg = bg2;
        s.tooltipBg = MinimalD3D11::Color(60, 56, 54, 245); s.tooltipBorder = yellow; s.tooltipText = fg1;
        s.textPrimary = fg1; s.textSecondary = fg3; s.textDisabled = MinimalD3D11::Color(120, 110, 100, 255);

        return s;
    }

    // One Dark theme - Atom editor inspired
    inline Skin CreateOneDarkSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color bg(40, 44, 52, 255);
        MinimalD3D11::Color bgLight(50, 54, 62, 255);
        MinimalD3D11::Color bgLighter(62, 68, 81, 255);
        MinimalD3D11::Color fg(171, 178, 191, 255);
        MinimalD3D11::Color fgDark(92, 99, 112, 255);
        MinimalD3D11::Color red(224, 108, 117, 255);
        MinimalD3D11::Color green(152, 195, 121, 255);
        MinimalD3D11::Color yellow(229, 192, 123, 255);
        MinimalD3D11::Color blue(97, 175, 239, 255);
        MinimalD3D11::Color purple(198, 120, 221, 255);
        MinimalD3D11::Color cyan(86, 182, 194, 255);
        MinimalD3D11::Color orange(209, 154, 102, 255);

        s.windowBg = bg; s.windowBgGradient = MinimalD3D11::Color(35, 39, 46, 250); s.windowBorder = bgLighter; s.windowBorderFocused = blue;
        s.titleBarBg = MinimalD3D11::Color(33, 37, 43, 255); s.titleBarBgGradient = MinimalD3D11::Color(28, 32, 38, 255); s.titleText = fg;
        s.scrollbarBg = bg; s.scrollbarThumb = bgLighter; s.scrollbarThumbHover = fgDark; s.scrollbarThumbActive = blue;
        s.editorBg = bg; s.editorText = fg; s.editorLineNumbers = fgDark; s.editorLineNumberBg = MinimalD3D11::Color(33, 37, 43, 255);
        s.editorCursor = purple; s.editorSelection = MinimalD3D11::Color(97, 175, 239, 100); s.editorCurrentLine = bgLight;
        s.luaKeyword = purple; s.luaString = green; s.luaNumber = orange; s.luaComment = fgDark;
        s.luaFunction = blue; s.luaOperator = cyan; s.luaBuiltin = red;
        s.buttonBg = bgLight; s.buttonBgHover = bgLighter; s.buttonBgActive = blue; s.buttonBorder = fgDark; s.buttonText = fg;
        s.checkboxBg = bgLight; s.checkboxBgHover = bgLighter; s.checkboxBorder = fgDark; s.checkboxCheck = green; s.checkboxText = fg;
        s.switchTrackOff = bgLighter; s.switchTrackOn = green; s.switchThumb = fg; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = fgDark;
        s.sliderTrack = bgLight; s.sliderFill = blue; s.sliderThumb = fg; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = purple;
        s.progressBg = bgLight; s.progressFill = cyan; s.progressBorder = fgDark;
        s.panelBg = MinimalD3D11::Color(33, 37, 43, 200); s.panelBorder = bgLight; s.panelHeader = bgLight;
        s.separator = bgLight;
        s.comboBg = bgLight; s.comboBgHover = bgLighter; s.comboBorder = fgDark;
        s.comboDropdownBg = MinimalD3D11::Color(33, 37, 43, 255); s.comboItemHover = bgLight; s.comboItemSelected = blue;
        s.colorPickerBorder = fgDark; s.colorPickerBg = MinimalD3D11::Color(33, 37, 43, 255);
        s.keyBindBg = bgLight; s.keyBindBgHover = bgLighter; s.keyBindBgActive = purple; s.keyBindBorder = fgDark;
        s.tabBg = MinimalD3D11::Color(33, 37, 43, 255); s.tabBgHover = bgLight; s.tabBgActive = bg; s.tabBorder = bgLight;
        s.tabText = fgDark; s.tabTextActive = fg; s.tabUnderline = purple;
        s.childBg = MinimalD3D11::Color(36, 40, 48, 200); s.childBorder = bgLight;
        s.groupBg = MinimalD3D11::Color(38, 42, 50, 200); s.groupBorder = bgLight; s.groupTitleBg = bgLight;
        s.tooltipBg = MinimalD3D11::Color(33, 37, 43, 245); s.tooltipBorder = blue; s.tooltipText = fg;
        s.textPrimary = fg; s.textSecondary = fgDark; s.textDisabled = MinimalD3D11::Color(72, 79, 92, 255);

        return s;
    }

    // Monokai theme - Classic syntax theme
    inline Skin CreateMonokaiSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color bg(39, 40, 34, 255);
        MinimalD3D11::Color bgLight(55, 56, 50, 255);
        MinimalD3D11::Color bgLighter(73, 72, 62, 255);
        MinimalD3D11::Color fg(248, 248, 242, 255);
        MinimalD3D11::Color fgDark(117, 113, 94, 255);
        MinimalD3D11::Color red(249, 38, 114, 255);
        MinimalD3D11::Color orange(253, 151, 31, 255);
        MinimalD3D11::Color yellow(230, 219, 116, 255);
        MinimalD3D11::Color green(166, 226, 46, 255);
        MinimalD3D11::Color cyan(102, 217, 239, 255);
        MinimalD3D11::Color purple(174, 129, 255, 255);

        s.windowBg = bg; s.windowBgGradient = MinimalD3D11::Color(34, 35, 29, 250); s.windowBorder = bgLighter; s.windowBorderFocused = red;
        s.titleBarBg = MinimalD3D11::Color(30, 31, 26, 255); s.titleBarBgGradient = MinimalD3D11::Color(25, 26, 22, 255); s.titleText = fg;
        s.scrollbarBg = bg; s.scrollbarThumb = bgLighter; s.scrollbarThumbHover = fgDark; s.scrollbarThumbActive = red;
        s.editorBg = bg; s.editorText = fg; s.editorLineNumbers = fgDark; s.editorLineNumberBg = MinimalD3D11::Color(30, 31, 26, 255);
        s.editorCursor = red; s.editorSelection = MinimalD3D11::Color(249, 38, 114, 100); s.editorCurrentLine = bgLight;
        s.luaKeyword = red; s.luaString = yellow; s.luaNumber = purple; s.luaComment = fgDark;
        s.luaFunction = green; s.luaOperator = cyan; s.luaBuiltin = orange;
        s.buttonBg = bgLight; s.buttonBgHover = bgLighter; s.buttonBgActive = red; s.buttonBorder = fgDark; s.buttonText = fg;
        s.checkboxBg = bgLight; s.checkboxBgHover = bgLighter; s.checkboxBorder = fgDark; s.checkboxCheck = green; s.checkboxText = fg;
        s.switchTrackOff = bgLighter; s.switchTrackOn = green; s.switchThumb = fg; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = fgDark;
        s.sliderTrack = bgLight; s.sliderFill = cyan; s.sliderThumb = fg; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = red;
        s.progressBg = bgLight; s.progressFill = green; s.progressBorder = fgDark;
        s.panelBg = MinimalD3D11::Color(30, 31, 26, 200); s.panelBorder = bgLight; s.panelHeader = bgLight;
        s.separator = bgLight;
        s.comboBg = bgLight; s.comboBgHover = bgLighter; s.comboBorder = fgDark;
        s.comboDropdownBg = MinimalD3D11::Color(30, 31, 26, 255); s.comboItemHover = bgLight; s.comboItemSelected = red;
        s.colorPickerBorder = fgDark; s.colorPickerBg = MinimalD3D11::Color(30, 31, 26, 255);
        s.keyBindBg = bgLight; s.keyBindBgHover = bgLighter; s.keyBindBgActive = purple; s.keyBindBorder = fgDark;
        s.tabBg = MinimalD3D11::Color(30, 31, 26, 255); s.tabBgHover = bgLight; s.tabBgActive = bg; s.tabBorder = bgLight;
        s.tabText = fgDark; s.tabTextActive = fg; s.tabUnderline = orange;
        s.childBg = MinimalD3D11::Color(34, 35, 29, 200); s.childBorder = bgLight;
        s.groupBg = MinimalD3D11::Color(36, 37, 31, 200); s.groupBorder = bgLight; s.groupTitleBg = bgLight;
        s.tooltipBg = MinimalD3D11::Color(30, 31, 26, 245); s.tooltipBorder = cyan; s.tooltipText = fg;
        s.textPrimary = fg; s.textSecondary = fgDark; s.textDisabled = MinimalD3D11::Color(90, 88, 76, 255);

        return s;
    }

    // Solarized Dark theme - Precision color scheme
    inline Skin CreateSolarizedSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color base03(0, 43, 54, 255);
        MinimalD3D11::Color base02(7, 54, 66, 255);
        MinimalD3D11::Color base01(88, 110, 117, 255);
        MinimalD3D11::Color base00(101, 123, 131, 255);
        MinimalD3D11::Color base1(147, 161, 161, 255);
        MinimalD3D11::Color yellow(181, 137, 0, 255);
        MinimalD3D11::Color orange(203, 75, 22, 255);
        MinimalD3D11::Color red(220, 50, 47, 255);
        MinimalD3D11::Color violet(108, 113, 196, 255);
        MinimalD3D11::Color blue(38, 139, 210, 255);
        MinimalD3D11::Color cyan(42, 161, 152, 255);
        MinimalD3D11::Color green(133, 153, 0, 255);

        s.windowBg = base03; s.windowBgGradient = MinimalD3D11::Color(0, 38, 48, 250); s.windowBorder = base01; s.windowBorderFocused = blue;
        s.titleBarBg = base02; s.titleBarBgGradient = MinimalD3D11::Color(5, 48, 58, 255); s.titleText = base1;
        s.scrollbarBg = base03; s.scrollbarThumb = base01; s.scrollbarThumbHover = base00; s.scrollbarThumbActive = blue;
        s.editorBg = base03; s.editorText = base1; s.editorLineNumbers = base01; s.editorLineNumberBg = base02;
        s.editorCursor = orange; s.editorSelection = MinimalD3D11::Color(38, 139, 210, 100); s.editorCurrentLine = base02;
        s.luaKeyword = violet; s.luaString = cyan; s.luaNumber = violet; s.luaComment = base01;
        s.luaFunction = blue; s.luaOperator = green; s.luaBuiltin = red;
        s.buttonBg = base02; s.buttonBgHover = MinimalD3D11::Color(20, 65, 78, 255); s.buttonBgActive = blue; s.buttonBorder = base01; s.buttonText = base1;
        s.checkboxBg = base02; s.checkboxBgHover = MinimalD3D11::Color(20, 65, 78, 255); s.checkboxBorder = base01; s.checkboxCheck = green; s.checkboxText = base1;
        s.switchTrackOff = base02; s.switchTrackOn = green; s.switchThumb = base1; s.switchThumbHover = MinimalD3D11::Color(200, 200, 200, 255); s.switchBorder = base01;
        s.sliderTrack = base02; s.sliderFill = blue; s.sliderThumb = base1; s.sliderThumbHover = MinimalD3D11::Color(200, 200, 200, 255); s.sliderThumbActive = cyan;
        s.progressBg = base02; s.progressFill = cyan; s.progressBorder = base01;
        s.panelBg = MinimalD3D11::Color(7, 54, 66, 200); s.panelBorder = base01; s.panelHeader = MinimalD3D11::Color(20, 65, 78, 255);
        s.separator = base01;
        s.comboBg = base02; s.comboBgHover = MinimalD3D11::Color(20, 65, 78, 255); s.comboBorder = base01;
        s.comboDropdownBg = base02; s.comboItemHover = MinimalD3D11::Color(20, 65, 78, 255); s.comboItemSelected = blue;
        s.colorPickerBorder = base01; s.colorPickerBg = base02;
        s.keyBindBg = base02; s.keyBindBgHover = MinimalD3D11::Color(20, 65, 78, 255); s.keyBindBgActive = violet; s.keyBindBorder = base01;
        s.tabBg = base02; s.tabBgHover = MinimalD3D11::Color(20, 65, 78, 255); s.tabBgActive = base03; s.tabBorder = base01;
        s.tabText = base00; s.tabTextActive = base1; s.tabUnderline = cyan;
        s.childBg = MinimalD3D11::Color(4, 48, 58, 200); s.childBorder = base01;
        s.groupBg = MinimalD3D11::Color(6, 52, 63, 200); s.groupBorder = base01; s.groupTitleBg = MinimalD3D11::Color(20, 65, 78, 255);
        s.tooltipBg = MinimalD3D11::Color(7, 54, 66, 245); s.tooltipBorder = cyan; s.tooltipText = base1;
        s.textPrimary = base1; s.textSecondary = base00; s.textDisabled = base01;

        return s;
    }

    // Material Dark theme - Google Material Design inspired
    inline Skin CreateMaterialDarkSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color bg(38, 50, 56, 255);
        MinimalD3D11::Color surface(55, 71, 79, 255);
        MinimalD3D11::Color surfaceLight(69, 90, 100, 255);
        MinimalD3D11::Color fg(236, 239, 241, 255);
        MinimalD3D11::Color fgSecondary(176, 190, 197, 255);
        MinimalD3D11::Color cyan(0, 188, 212, 255);
        MinimalD3D11::Color teal(0, 150, 136, 255);
        MinimalD3D11::Color green(139, 195, 74, 255);
        MinimalD3D11::Color pink(233, 30, 99, 255);

        s.windowBg = bg; s.windowBgGradient = MinimalD3D11::Color(33, 43, 48, 250); s.windowBorder = surfaceLight; s.windowBorderFocused = cyan;
        s.titleBarBg = MinimalD3D11::Color(33, 43, 48, 255); s.titleBarBgGradient = MinimalD3D11::Color(28, 36, 41, 255); s.titleText = fg;
        s.scrollbarBg = bg; s.scrollbarThumb = surfaceLight; s.scrollbarThumbHover = fgSecondary; s.scrollbarThumbActive = cyan;
        s.editorBg = bg; s.editorText = fg; s.editorLineNumbers = fgSecondary; s.editorLineNumberBg = MinimalD3D11::Color(33, 43, 48, 255);
        s.editorCursor = cyan; s.editorSelection = MinimalD3D11::Color(0, 188, 212, 100); s.editorCurrentLine = surface;
        s.luaKeyword = pink; s.luaString = green; s.luaNumber = pink; s.luaComment = fgSecondary;
        s.luaFunction = cyan; s.luaOperator = teal; s.luaBuiltin = MinimalD3D11::Color(255, 152, 0, 255);
        s.buttonBg = surface; s.buttonBgHover = surfaceLight; s.buttonBgActive = cyan; s.buttonBorder = surfaceLight; s.buttonText = fg;
        s.checkboxBg = surface; s.checkboxBgHover = surfaceLight; s.checkboxBorder = fgSecondary; s.checkboxCheck = teal; s.checkboxText = fg;
        s.switchTrackOff = surface; s.switchTrackOn = teal; s.switchThumb = fg; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = fgSecondary;
        s.sliderTrack = surface; s.sliderFill = cyan; s.sliderThumb = fg; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = teal;
        s.progressBg = surface; s.progressFill = teal; s.progressBorder = fgSecondary;
        s.panelBg = MinimalD3D11::Color(33, 43, 48, 200); s.panelBorder = surface; s.panelHeader = surface;
        s.separator = surface;
        s.comboBg = surface; s.comboBgHover = surfaceLight; s.comboBorder = fgSecondary;
        s.comboDropdownBg = MinimalD3D11::Color(33, 43, 48, 255); s.comboItemHover = surface; s.comboItemSelected = cyan;
        s.colorPickerBorder = fgSecondary; s.colorPickerBg = MinimalD3D11::Color(33, 43, 48, 255);
        s.keyBindBg = surface; s.keyBindBgHover = surfaceLight; s.keyBindBgActive = teal; s.keyBindBorder = fgSecondary;
        s.tabBg = MinimalD3D11::Color(33, 43, 48, 255); s.tabBgHover = surface; s.tabBgActive = bg; s.tabBorder = surface;
        s.tabText = fgSecondary; s.tabTextActive = fg; s.tabUnderline = teal;
        s.childBg = MinimalD3D11::Color(35, 46, 52, 200); s.childBorder = surface;
        s.groupBg = MinimalD3D11::Color(40, 52, 58, 200); s.groupBorder = surface; s.groupTitleBg = surface;
        s.tooltipBg = MinimalD3D11::Color(33, 43, 48, 245); s.tooltipBorder = cyan; s.tooltipText = fg;
        s.textPrimary = fg; s.textSecondary = fgSecondary; s.textDisabled = MinimalD3D11::Color(96, 125, 139, 255);

        return s;
    }

    // Ayu Dark theme - Warm dark modern theme
    inline Skin CreateAyuDarkSkin() {
        Skin s = CreateDarkSkin();

        MinimalD3D11::Color bg(10, 14, 20, 255);
        MinimalD3D11::Color bgLight(28, 34, 44, 255);
        MinimalD3D11::Color bgLighter(43, 51, 64, 255);
        MinimalD3D11::Color fg(179, 185, 192, 255);
        MinimalD3D11::Color fgDark(107, 115, 125, 255);
        MinimalD3D11::Color orange(255, 170, 51, 255);
        MinimalD3D11::Color yellow(255, 211, 51, 255);
        MinimalD3D11::Color green(170, 214, 84, 255);
        MinimalD3D11::Color cyan(92, 207, 230, 255);
        MinimalD3D11::Color blue(57, 186, 230, 255);
        MinimalD3D11::Color red(255, 51, 51, 255);

        s.windowBg = bg; s.windowBgGradient = MinimalD3D11::Color(6, 9, 14, 250); s.windowBorder = bgLighter; s.windowBorderFocused = orange;
        s.titleBarBg = MinimalD3D11::Color(6, 9, 14, 255); s.titleBarBgGradient = MinimalD3D11::Color(3, 5, 8, 255); s.titleText = fg;
        s.scrollbarBg = bg; s.scrollbarThumb = bgLighter; s.scrollbarThumbHover = fgDark; s.scrollbarThumbActive = orange;
        s.editorBg = bg; s.editorText = fg; s.editorLineNumbers = fgDark; s.editorLineNumberBg = MinimalD3D11::Color(6, 9, 14, 255);
        s.editorCursor = orange; s.editorSelection = MinimalD3D11::Color(255, 170, 51, 100); s.editorCurrentLine = bgLight;
        s.luaKeyword = orange; s.luaString = green; s.luaNumber = orange; s.luaComment = fgDark;
        s.luaFunction = blue; s.luaOperator = cyan; s.luaBuiltin = red;
        s.buttonBg = bgLight; s.buttonBgHover = bgLighter; s.buttonBgActive = orange; s.buttonBorder = fgDark; s.buttonText = fg;
        s.checkboxBg = bgLight; s.checkboxBgHover = bgLighter; s.checkboxBorder = fgDark; s.checkboxCheck = green; s.checkboxText = fg;
        s.switchTrackOff = bgLighter; s.switchTrackOn = green; s.switchThumb = fg; s.switchThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.switchBorder = fgDark;
        s.sliderTrack = bgLight; s.sliderFill = blue; s.sliderThumb = fg; s.sliderThumbHover = MinimalD3D11::Color(255, 255, 255, 255); s.sliderThumbActive = orange;
        s.progressBg = bgLight; s.progressFill = cyan; s.progressBorder = fgDark;
        s.panelBg = MinimalD3D11::Color(6, 9, 14, 200); s.panelBorder = bgLight; s.panelHeader = bgLight;
        s.separator = bgLight;
        s.comboBg = bgLight; s.comboBgHover = bgLighter; s.comboBorder = fgDark;
        s.comboDropdownBg = MinimalD3D11::Color(6, 9, 14, 255); s.comboItemHover = bgLight; s.comboItemSelected = orange;
        s.colorPickerBorder = fgDark; s.colorPickerBg = MinimalD3D11::Color(6, 9, 14, 255);
        s.keyBindBg = bgLight; s.keyBindBgHover = bgLighter; s.keyBindBgActive = yellow; s.keyBindBorder = fgDark;
        s.tabBg = MinimalD3D11::Color(6, 9, 14, 255); s.tabBgHover = bgLight; s.tabBgActive = bg; s.tabBorder = bgLight;
        s.tabText = fgDark; s.tabTextActive = fg; s.tabUnderline = yellow;
        s.childBg = MinimalD3D11::Color(8, 11, 17, 200); s.childBorder = bgLight;
        s.groupBg = MinimalD3D11::Color(12, 16, 22, 200); s.groupBorder = bgLight; s.groupTitleBg = bgLight;
        s.tooltipBg = MinimalD3D11::Color(6, 9, 14, 245); s.tooltipBorder = orange; s.tooltipText = fg;
        s.textPrimary = fg; s.textSecondary = fgDark; s.textDisabled = MinimalD3D11::Color(70, 78, 88, 255);

        return s;
    }

    // ============================================================================
    // INPUT STATE - Cached per frame for zero Win32 calls during rendering
    // ============================================================================

    struct InputState {
        // Mouse
        float mouseX, mouseY;
        float mouseDeltaX, mouseDeltaY;
        bool mouseDown[3];           // Left, Right, Middle - current state
        bool mousePressed[3];        // Just pressed this frame (edge detected)
        bool mouseReleased[3];       // Just released this frame (edge detected)
        bool mousePressedRaw[3];     // Raw pressed event this frame (from message)
        bool mouseReleasedRaw[3];    // Raw released event this frame (from message)
        float scrollDelta;

        // Click consumption - prevents clicks from passing through to widgets below
        bool mouseClickConsumed[3];  // Set when a widget handles the click

        // Keyboard (ring buffer for text input)
        char textInput[256];
        int textInputLen;

        // Special keys
        bool keyDown[256];
        bool keyPressed[256];
        bool keyReleased[256];
        bool keyPressedRaw[256];     // Raw pressed event this frame (from message)

        // Modifiers
        bool ctrl, shift, alt;
    };

    // ============================================================================
    // CODE EDITOR - Generic syntax highlighting with pluggable tokenizers
    // ============================================================================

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

    // ============================================================================
    // TEXT BUFFER - Optimized for large documents
    // ============================================================================

    struct TextBuffer {
        std::vector<std::string> lines;
        std::vector<std::vector<TokenType>> tokenTypes;  // Per-char token type
        Language language = Language::None;

        // Cursor state
        int cursorLine;
        int cursorCol;

        // Selection (anchor point)
        int selStartLine, selStartCol;
        int selEndLine, selEndCol;
        bool hasSelection;

        // Scroll position
        float scrollY;
        float scrollTargetY;
        float scrollX;

        // Dirty flag for re-tokenization
        bool dirty;

        // Drag state (moved from static to fix multi-frame issues)
        bool textDragging;
        int dragStartLine, dragStartCol;
        bool scrollbarDragging;
        float scrollbarDragOffset;

        // Scroll tracking
        bool needsScrollToCursor;  // Only scroll to cursor when user types or navigates

        TextBuffer() : cursorLine(0), cursorCol(0),
                      selStartLine(0), selStartCol(0),
                      selEndLine(0), selEndCol(0),
                      hasSelection(false),
                      scrollY(0), scrollTargetY(0), scrollX(0),
                      dirty(true),
                      textDragging(false), dragStartLine(0), dragStartCol(0),
                      scrollbarDragging(false), scrollbarDragOffset(0),
                      needsScrollToCursor(false) {
            lines.push_back("");  // Start with one empty line
            tokenTypes.push_back({});
        }

        void Clear() {
            lines.clear();
            lines.push_back("");
            tokenTypes.clear();
            tokenTypes.push_back({});
            cursorLine = cursorCol = 0;
            selStartLine = selStartCol = 0;
            selEndLine = selEndCol = 0;
            hasSelection = false;
            scrollY = scrollTargetY = scrollX = 0;
            dirty = true;
            textDragging = false;
            dragStartLine = dragStartCol = 0;
            scrollbarDragging = false;
            scrollbarDragOffset = 0;
            needsScrollToCursor = false;
        }

        void SetText(const char* text) {
            Clear();
            lines.clear();
            tokenTypes.clear();

            std::string current;
            while (*text) {
                if (*text == '\n') {
                    lines.push_back(current);
                    tokenTypes.push_back({});
                    current.clear();
                } else if (*text != '\r') {
                    current += *text;
                }
                text++;
            }
            lines.push_back(current);
            tokenTypes.push_back({});
            dirty = true;
        }

        std::string GetText() const {
            std::string result;
            for (size_t i = 0; i < lines.size(); i++) {
                result += lines[i];
                if (i < lines.size() - 1) result += '\n';
            }
            return result;
        }

        int GetLineCount() const { return (int)lines.size(); }
    };

    // ============================================================================
    // WIDGET STATE - Persistent state for stateful widgets
    // ============================================================================

    struct SliderState {
        bool dragging;
        float dragStartValue;
    };

    // ============================================================================
    // WINDOW STATE
    // ============================================================================

    struct WindowState {
        float x, y, w, h;
        bool dragging;
        bool resizing;
        bool focused;
        float dragOffsetX, dragOffsetY;
        int resizeEdge;  // 0=none, 1=right, 2=bottom, 3=corner

        // Layout cursor for auto-layout
        float layoutX, layoutY;
        float layoutW;  // Available width for widgets
        float contentStartY;  // Where content area begins (after title bar)
        float contentH;  // Available height for content

        // Per-window layout state (for SameLine)
        bool sameLine;
        float sameLineX;
        float lastWidgetHeight;

        // Content scrolling
        float scrollY;
        float scrollTargetY;
        float contentTotalHeight;  // Total height of all widgets (calculated each frame)
        bool scrollbarDragging;
        float scrollbarDragOffset;

        // Cached visibility bounds (computed once per frame in BeginWindow)
        float visibleTop;           // = contentStartY (for fast widget visibility checks)
        float visibleBottom;        // = y + h - padding
        bool mouseBlockedByHigherWindow;  // Cached result of IsPointOverHigherWindow
        bool isOffScreen;           // True if window is completely outside viewport
    };

    // ============================================================================
    // GUI CONTEXT
    // ============================================================================

    class Context {
    public:
        // File picker state (threaded dialog) - public for thread access
        struct FilePickerState {
            HANDLE thread = NULL;
            volatile LONG busy = 0;       // 1 = dialog open, 0 = idle
            volatile LONG result = 0;     // 1 = file selected, 0 = cancelled
            char path[MAX_PATH];          // Result path
            char filter[256];             // Filter string
            HWND hwnd;                    // Owner window
            bool save;                    // Save vs Open dialog
        };

        void Init(MinimalD3D11::Context* draw, HWND hwnd);
        void SetSkin(const Skin& skin) { m_skin = skin; RecalculateMetrics(); }
        const Skin& GetSkin() const { return m_skin; }

        // Frame lifecycle
        void BeginFrame();
        void EndFrame();

        // Window widget
        bool BeginWindow(const char* title, float defaultX, float defaultY,
                        float defaultW, float defaultH, bool* open = nullptr);
        void EndWindow();

        // Text Editor widget (returns true if text changed)
        bool TextEditor(const char* id, TextBuffer& buffer, float height = 0);

        // ========== NEW WIDGETS ==========

        // Button - returns true if clicked
        bool Button(const char* label, float width = 0);

        // Checkbox - returns true if value changed
        bool Checkbox(const char* label, bool* value);

        // Switch (toggle slider) - returns true if value changed
        bool Switch(const char* label, bool* value);

        // Slider - returns true if value changed
        bool SliderFloat(const char* label, float* value, float minVal, float maxVal);
        bool SliderInt(const char* label, int* value, int minVal, int maxVal);

        // Progress bar - display only
        void ProgressBar(float fraction, float width = 0, float height = 0, const char* overlay = nullptr);

        // Label/Text
        void Label(const char* text);
        void LabelColored(const char* text, MinimalD3D11::Color color);

        // Separator
        void Separator();

        // Spacing
        void Spacing(float height = 0);

        // Same line - next widget on same line
        void SameLine(float spacing = 0);

        // Panel/Group - collapsible section (returns true if expanded)
        bool BeginPanel(const char* title, bool* expanded = nullptr);
        void EndPanel();

        // ComboBox - returns true if selection changed
        bool ComboBox(const char* label, int* selectedIndex, const char* const* items, int itemCount);

        // ColorPicker - returns true if color changed
        bool ColorPicker(const char* label, float* r, float* g, float* b, float* a = nullptr);
        bool ColorPickerU8(const char* label, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* a = nullptr);

        // KeyBind picker - returns true if key changed, stores virtual key code
        bool KeyBind(const char* label, int* keyCode);

        // FilePicker - opens file dialog, returns true if file selected
        // pathBuffer must be at least MAX_PATH chars, filter format: "Description\0*.ext\0"
        bool FilePicker(const char* label, char* pathBuffer, int bufferSize, const char* filter = nullptr, bool save = false);

        // Check if file picker dialog is currently open (blocks input while true)
        bool IsFilePickerBusy() const;

        // ProcessPicker - dropdown list of running processes, returns true if selection changed
        bool ProcessPicker(const char* label, DWORD* selectedPid, char* processNameBuffer = nullptr, int nameBufferSize = 0);

        // ========== LAYOUT WIDGETS ==========

        // Vertical separator (for use with SameLine)
        void SeparatorVertical(float height = 0);

        // Tab bar system
        bool BeginTabBar(const char* id);
        void EndTabBar();
        bool BeginTabItem(const char* label);  // Returns true if tab is selected
        void EndTabItem();

        // Child container (scrollable sub-region)
        bool BeginChild(const char* id, float width = 0, float height = 0, bool border = true);
        void EndChild();

        // Columns layout
        void BeginColumns(int count, const char* id = nullptr, bool border = false);
        void NextColumn();
        void EndColumns();
        void SetColumnWidth(int index, float width);

        // Indentation
        void Indent(float width = 0);
        void Unindent(float width = 0);

        // Group box (visual grouping with title)
        bool BeginGroup(const char* title);
        void EndGroup();

        // Tooltip (shows on hover)
        void SetTooltip(const char* text);

        // Dummy/spacer widget
        void Dummy(float width, float height);

        // Get available content region
        float GetContentRegionAvailWidth() const;
        float GetContentRegionAvailHeight() const;

        // Get cursor position (for custom layouts)
        float GetCursorPosX() const;
        float GetCursorPosY() const;
        void SetCursorPosX(float x);
        void SetCursorPosY(float y);

        // Input access
        const InputState& GetInput() const { return m_input; }

        // Process Windows messages (call from WndProc)
        void ProcessMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    private:
        MinimalD3D11::Context* m_draw;
        HWND m_hwnd;
        Skin m_skin;
        InputState m_input;
        InputState m_prevInput;

        // Viewport dimensions for off-screen culling
        float m_viewportWidth = 0;
        float m_viewportHeight = 0;

        // Current window state
        WindowState* m_currentWindow;
        std::string m_currentWindowName;
        std::unordered_map<std::string, WindowState> m_windows;

        // Z-order: back to front (last = topmost)
        std::vector<std::string> m_windowOrder;

        // Hot window - the one currently being dragged/resized (captures all input)
        std::string m_hotWindow;

        // Deferred rendering: queue draw commands per window for Z-order rendering
        struct WindowDrawCmd {
            std::string name;
            std::vector<std::function<void()>> commands;
        };
        std::vector<WindowDrawCmd> m_windowDrawQueue;
        int m_currentDrawCmdIndex = -1;  // Index into m_windowDrawQueue, -1 if none

        // Overlay draw queue - rendered after all windows (for popups, dropdowns)
        std::vector<std::function<void()>> m_overlayDrawQueue;

        // Active overlay regions that block mouse input
        // We keep previous frame's overlays for input blocking since overlays are registered AFTER BeginWindow
        struct OverlayRegion {
            float x, y, w, h;
        };
        static constexpr int MAX_OVERLAYS = 32;
        OverlayRegion m_activeOverlays[MAX_OVERLAYS];      // Current frame (being built)
        int m_activeOverlayCount = 0;
        OverlayRegion m_prevFrameOverlays[MAX_OVERLAYS];   // Previous frame (used for input blocking)
        int m_prevFrameOverlayCount = 0;

        // Widget state (persistent across frames)
        std::unordered_map<std::string, SliderState> m_sliderState;
        std::unordered_map<std::string, bool> m_panelExpanded;
        std::unordered_map<std::string, bool> m_comboOpen;  // ComboBox dropdown open state
        std::unordered_map<std::string, bool> m_colorPickerOpen;  // ColorPicker expanded state
        std::string m_activeKeyBind;  // Currently listening for key input

        // File picker state (see public FilePickerState struct)
        FilePickerState m_filePickerState;

        // Process picker state
        struct ProcessInfo {
            DWORD pid;
            char name[MAX_PATH];
        };
        std::unordered_map<std::string, bool> m_processPickerOpen;
        std::unordered_map<std::string, float> m_processPickerScroll;  // Scroll offset per picker
        std::vector<ProcessInfo> m_processListCache;
        DWORD m_processListCacheTime = 0;  // GetTickCount() when cached
        std::string m_processPickerDragging;  // Which picker's scrollbar is being dragged
        float m_processPickerDragOffset = 0;  // Offset from top of thumb when drag started

        // Tab state
        std::unordered_map<std::string, int> m_tabBarSelected;  // Selected tab index per tab bar
        std::string m_currentTabBar;  // Current tab bar being built
        int m_currentTabIndex;        // Index of current tab being built
        bool m_currentTabVisible;     // Is current tab the selected one?
        float m_tabBarStartY;         // Y position where tab bar started
        float m_tabBarNextX;          // X offset for next tab button

        // Child container state
        struct ChildState {
            float scrollY;
            float scrollTargetY;
            bool scrollbarDragging;
            float scrollbarDragOffset;
        };
        std::unordered_map<std::string, ChildState> m_childState;
        static constexpr int MAX_CHILD_DEPTH = 16;
        WindowState m_childStack[MAX_CHILD_DEPTH];  // Stack for nested children
        int m_childStackSize = 0;

        // Column state (fixed-size to avoid heap allocations)
        struct ColumnState {
            int count;
            int current;
            float startX;
            float startY;   // Y position when columns started
            float maxY;     // Track max Y across all columns
            float width;
            float widths[16];  // Per-column widths (0 = auto), max 16 columns
        };
        static constexpr int MAX_COLUMN_DEPTH = 8;
        ColumnState m_columnStack[MAX_COLUMN_DEPTH];
        int m_columnStackSize = 0;

        // Layout state
        int m_indentLevel;  // Current indent level
        std::string m_hoveredWidget;  // Widget being hovered (for tooltips)
        float m_hoverTime;  // How long current widget has been hovered
        std::string m_tooltipText;  // Tooltip to show this frame

        // Cursor blink (real-time based)
        LARGE_INTEGER m_lastBlinkTime;
        LARGE_INTEGER m_perfFreq;
        bool m_cursorVisible;

        // Smooth scroll
        static constexpr float SCROLL_SPEED = 12.0f;

        // Pre-calculated metrics
        float m_charWidthCache;

        // Editor render cache (avoid heap allocation every frame)
        static constexpr int MAX_VISIBLE_LINES = 128;
        std::string m_visibleLinesCache[MAX_VISIBLE_LINES];
        std::vector<TokenType> m_visibleTokensCache[MAX_VISIBLE_LINES];
        int m_visibleLineCount = 0;

        void RecalculateMetrics();
        void Tokenize(TextBuffer& buffer);
        void HandleTextInput(TextBuffer& buffer, char c);
        void HandleKeyDown(TextBuffer& buffer, int key);
        void DeleteSelection(TextBuffer& buffer);
        void ClampCursor(TextBuffer& buffer);
        MinimalD3D11::Color GetTokenColor(TokenType type);

        // Selection helpers
        void GetOrderedSelection(const TextBuffer& buffer, int& startLine, int& startCol, int& endLine, int& endCol);
        std::string GetSelectedText(const TextBuffer& buffer);
        void SetClipboardText(const std::string& text);
        std::string GetClipboardText();

        // UTF-8 helpers (convert between byte offset and codepoint/visual column)
        static int ByteOffsetToColumn(const std::string& str, int byteOffset);
        static int ColumnToByteOffset(const std::string& str, int column);
        static int CountCodepoints(const std::string& str);
        int PixelXToColumn(const std::string& str, float pixelX, const char* fontName, float fontSize);

        // Widget visibility helper (for clipping)
        bool IsWidgetVisible(float y, float height);

        // Z-order helpers
        void BringWindowToFront(const std::string& name);
        bool IsWindowTopmost(const std::string& name) const;
        bool IsPointOverHigherWindow(float x, float y, const std::string& windowName) const;

        // Deferred rendering - queue draw command for current window
        void QueueDraw(std::function<void()> cmd);
        void QueueOverlayDraw(std::function<void()> cmd);  // For popups/dropdowns
        void RegisterOverlayRegion(float x, float y, float w, float h);  // Block input in region
        bool IsMouseOverOverlay() const;  // Check if mouse is over any active overlay
        void RenderWindowsInZOrder();

        // Click consumption - prevents clicks from passing through overlays/windows
        void ConsumeClick(int button = 0) { m_input.mouseClickConsumed[button] = true; }
        bool IsClickConsumed(int button = 0) const { return m_input.mouseClickConsumed[button]; }

        // Combined check: is input blocked for current widget?
        bool IsInputBlocked() const {
            return IsMouseOverOverlay() || IsClickConsumed(0) ||
                   InterlockedCompareExchange(const_cast<volatile LONG*>(&m_filePickerState.busy), 0, 0) == 1;
        }
    };

    // ============================================================================
    // IMPLEMENTATION
    // ============================================================================

    inline void Context::Init(MinimalD3D11::Context* draw, HWND hwnd) {
        m_draw = draw;
        m_hwnd = hwnd;
        m_skin = CreateDarkSkin();
        m_currentWindow = nullptr;
        m_currentWindowName.clear();
        m_windowOrder.clear();
        m_hotWindow.clear();
        QueryPerformanceFrequency(&m_perfFreq);
        QueryPerformanceCounter(&m_lastBlinkTime);
        m_cursorVisible = true;
        m_currentTabIndex = 0;
        m_currentTabVisible = false;
        m_indentLevel = 0;
        m_hoverTime = 0;
        memset(&m_input, 0, sizeof(m_input));
        memset(&m_prevInput, 0, sizeof(m_prevInput));
        RecalculateMetrics();
    }

    inline void Context::RecalculateMetrics() {
        // Measure a character to get accurate width
        m_charWidthCache = m_draw->MeasureText("M", m_skin.fontName, m_skin.fontSize);
        m_skin.charWidth = m_charWidthCache;
    }

    inline void Context::BeginFrame() {
        // Update viewport dimensions for off-screen culling
        RECT clientRect;
        if (GetClientRect(m_hwnd, &clientRect)) {
            m_viewportWidth = (float)(clientRect.right - clientRect.left);
            m_viewportHeight = (float)(clientRect.bottom - clientRect.top);
        }

        // Clear deferred draw queue for new frame (reserve capacity to avoid reallocs)
        m_windowDrawQueue.clear();
        m_windowDrawQueue.reserve(8);  // Typical app has ~3-5 windows
        m_overlayDrawQueue.clear();
        m_overlayDrawQueue.reserve(16);  // Dropdowns, popups, tooltips

        // Swap overlay buffers - previous frame's overlays are used for input blocking
        memcpy(m_prevFrameOverlays, m_activeOverlays, m_activeOverlayCount * sizeof(OverlayRegion));
        m_prevFrameOverlayCount = m_activeOverlayCount;
        m_activeOverlayCount = 0;

        // Clear click consumed flags for new frame
        memset(m_input.mouseClickConsumed, 0, sizeof(m_input.mouseClickConsumed));

        m_currentDrawCmdIndex = -1;

        // Get mouse position
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(m_hwnd, &pt);

        float prevMouseX = m_input.mouseX;
        float prevMouseY = m_input.mouseY;
        m_input.mouseX = (float)pt.x;
        m_input.mouseY = (float)pt.y;
        m_input.mouseDeltaX = m_input.mouseX - prevMouseX;
        m_input.mouseDeltaY = m_input.mouseY - prevMouseY;

        // Use raw events if they were set this frame (handles case where both press and release happen in same frame)
        // Otherwise fall back to edge detection
        for (int i = 0; i < 3; i++) {
            m_input.mousePressed[i] = m_input.mousePressedRaw[i] || (m_input.mouseDown[i] && !m_prevInput.mouseDown[i]);
            m_input.mouseReleased[i] = m_input.mouseReleasedRaw[i] || (!m_input.mouseDown[i] && m_prevInput.mouseDown[i]);
        }

        // Vectorized key state update - process 8 keys at a time using uint64_t
        // For keyPressed: (raw OR (down AND NOT prev))
        // For keyReleased: (NOT down AND prev)
        uint64_t* keyDown64 = (uint64_t*)m_input.keyDown;
        uint64_t* prevDown64 = (uint64_t*)m_prevInput.keyDown;
        uint64_t* keyPressed64 = (uint64_t*)m_input.keyPressed;
        uint64_t* keyReleased64 = (uint64_t*)m_input.keyReleased;
        uint64_t* keyPressedRaw64 = (uint64_t*)m_input.keyPressedRaw;
        for (int i = 0; i < 32; i++) {  // 256 / 8 = 32
            keyPressed64[i] = keyPressedRaw64[i] | (keyDown64[i] & ~prevDown64[i]);
            keyReleased64[i] = ~keyDown64[i] & prevDown64[i];
        }

        // Update modifiers
        m_input.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        m_input.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        m_input.alt = (GetKeyState(VK_MENU) & 0x8000) != 0;

        // Cursor blink (500ms period, real-time based)
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double elapsed = (double)(now.QuadPart - m_lastBlinkTime.QuadPart) / (double)m_perfFreq.QuadPart;
        if (elapsed >= 0.5) {
            m_lastBlinkTime = now;
            m_cursorVisible = !m_cursorVisible;
        }
    }

    inline void Context::EndFrame() {
        // Render all windows in Z-order (back to front)
        RenderWindowsInZOrder();

        // Save current input as previous for next frame's edge detection
        memcpy(&m_prevInput, &m_input, sizeof(InputState));

        // Clear per-frame input and raw events
        m_input.textInputLen = 0;
        m_input.scrollDelta = 0;

        // Clear raw event flags for next frame (memset is faster than loop)
        memset(m_input.mousePressedRaw, 0, sizeof(m_input.mousePressedRaw));
        memset(m_input.mouseReleasedRaw, 0, sizeof(m_input.mouseReleasedRaw));
        memset(m_input.keyPressedRaw, 0, sizeof(m_input.keyPressedRaw));
    }

    inline void Context::ProcessMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_LBUTTONDOWN:
                m_input.mouseDown[0] = true;
                m_input.mousePressedRaw[0] = true;  // Track raw event
                break;
            case WM_LBUTTONUP:
                m_input.mouseDown[0] = false;
                m_input.mouseReleasedRaw[0] = true;  // Track raw event
                break;
            case WM_RBUTTONDOWN:
                m_input.mouseDown[1] = true;
                m_input.mousePressedRaw[1] = true;
                break;
            case WM_RBUTTONUP:
                m_input.mouseDown[1] = false;
                m_input.mouseReleasedRaw[1] = true;
                break;
            case WM_MBUTTONDOWN:
                m_input.mouseDown[2] = true;
                m_input.mousePressedRaw[2] = true;
                break;
            case WM_MBUTTONUP:
                m_input.mouseDown[2] = false;
                m_input.mouseReleasedRaw[2] = true;
                break;
            case WM_MOUSEWHEEL:
                m_input.scrollDelta += (float)GET_WHEEL_DELTA_WPARAM(wParam) / 120.0f;  // Accumulate
                break;
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                if (wParam < 256) {
                    m_input.keyDown[wParam] = true;
                    m_input.keyPressedRaw[wParam] = true;  // Track raw event
                }
                break;
            case WM_KEYUP:
            case WM_SYSKEYUP:
                if (wParam < 256) m_input.keyDown[wParam] = false;
                break;
            case WM_CHAR:
                if (m_input.textInputLen < 255 && wParam >= 32 && wParam < 127) {
                    m_input.textInput[m_input.textInputLen++] = (char)wParam;
                }
                break;
        }
    }

    // ============================================================================
    // Z-ORDER HELPERS
    // ============================================================================

    inline void Context::BringWindowToFront(const std::string& name) {
        // Remove from current position
        auto it = std::find(m_windowOrder.begin(), m_windowOrder.end(), name);
        if (it != m_windowOrder.end()) {
            m_windowOrder.erase(it);
        }
        // Add to front (end of vector = topmost)
        m_windowOrder.push_back(name);
    }

    inline bool Context::IsWindowTopmost(const std::string& name) const {
        return !m_windowOrder.empty() && m_windowOrder.back() == name;
    }

    inline bool Context::IsPointOverHigherWindow(float x, float y, const std::string& windowName) const {
        // Find this window's position in z-order
        int myIndex = -1;
        for (int i = 0; i < (int)m_windowOrder.size(); i++) {
            if (m_windowOrder[i] == windowName) {
                myIndex = i;
                break;
            }
        }
        if (myIndex < 0) return false;

        // Check if any window ABOVE this one contains the point
        for (int i = myIndex + 1; i < (int)m_windowOrder.size(); i++) {
            auto it = m_windows.find(m_windowOrder[i]);
            if (it != m_windows.end()) {
                const WindowState& other = it->second;
                if (x >= other.x && x < other.x + other.w &&
                    y >= other.y && y < other.y + other.h) {
                    return true;  // Point is over a higher window
                }
            }
        }
        return false;
    }

    inline void Context::RenderWindowsInZOrder() {
        // For typical 2-5 windows, linear search is faster than hash map
        // and avoids heap allocations entirely
        for (const auto& windowName : m_windowOrder) {
            for (auto& wdc : m_windowDrawQueue) {
                if (wdc.name == windowName) {
                    for (auto& cmd : wdc.commands) {
                        cmd();
                    }
                    break;
                }
            }
        }

        // Render overlays last (popups, dropdowns) - always on top
        for (auto& cmd : m_overlayDrawQueue) {
            cmd();
        }
    }

    inline void Context::QueueDraw(std::function<void()> cmd) {
        if (m_currentDrawCmdIndex >= 0 && m_currentDrawCmdIndex < (int)m_windowDrawQueue.size()) {
            m_windowDrawQueue[m_currentDrawCmdIndex].commands.push_back(std::move(cmd));
        }
    }

    inline void Context::QueueOverlayDraw(std::function<void()> cmd) {
        m_overlayDrawQueue.push_back(std::move(cmd));
    }

    inline void Context::RegisterOverlayRegion(float x, float y, float w, float h) {
        if (m_activeOverlayCount < MAX_OVERLAYS) {
            m_activeOverlays[m_activeOverlayCount++] = { x, y, w, h };
        }
    }

    inline bool Context::IsMouseOverOverlay() const {
        float mx = m_input.mouseX;
        float my = m_input.mouseY;
        // Check previous frame's overlays (since current frame overlays aren't registered yet during BeginWindow)
        for (int i = 0; i < m_prevFrameOverlayCount; i++) {
            const OverlayRegion& r = m_prevFrameOverlays[i];
            if (mx >= r.x && mx < r.x + r.w && my >= r.y && my < r.y + r.h) {
                return true;
            }
        }
        return false;
    }

    // ============================================================================
    // WINDOW WIDGET
    // ============================================================================

    inline bool Context::BeginWindow(const char* title, float defaultX, float defaultY,
                                     float defaultW, float defaultH, bool* open) {
        std::string windowName = title;

        // Get or create window state
        auto& ws = m_windows[windowName];
        if (ws.w == 0) {  // First time - add to z-order
            ws.x = defaultX;
            ws.y = defaultY;
            ws.w = defaultW;
            ws.h = defaultH;
            ws.focused = false;
            ws.scrollY = 0;
            ws.scrollTargetY = 0;
            ws.scrollbarDragging = false;
            m_windowOrder.push_back(windowName);
        }
        m_currentWindow = &ws;
        m_currentWindowName = windowName;

        // Initialize layout cursor (adjusted for scroll)
        ws.contentStartY = ws.y + m_skin.titleBarHeight + m_skin.widgetPadding;
        ws.contentH = ws.h - m_skin.titleBarHeight - m_skin.widgetPadding * 2;
        ws.layoutX = ws.x + m_skin.widgetPadding;
        ws.layoutY = ws.contentStartY - ws.scrollY;  // Apply scroll offset
        ws.layoutW = ws.w - m_skin.widgetPadding * 2 - m_skin.scrollbarWidth;

        // Reset per-window same-line state at start of window
        ws.sameLine = false;
        ws.sameLineX = ws.layoutX;
        ws.lastWidgetHeight = 0;

        const Skin& s = m_skin;

        // Cache visibility bounds for fast widget checks (avoids repeated calculations)
        ws.visibleTop = ws.contentStartY;
        ws.visibleBottom = ws.y + ws.h - s.widgetPadding;

        // Check if window is completely off-screen (early exit optimization)
        ws.isOffScreen = (ws.x + ws.w < 0) || (ws.x > m_viewportWidth) ||
                         (ws.y + ws.h < 0) || (ws.y > m_viewportHeight);
        if (ws.isOffScreen) {
            // Still need to set up draw command queue for consistency, but skip all content
            m_windowDrawQueue.push_back(WindowDrawCmd{windowName, {}});
            m_currentDrawCmdIndex = (int)m_windowDrawQueue.size() - 1;
            ws.mouseBlockedByHigherWindow = true;  // Block all input
            return false;  // Signal caller to skip window content
        }
        float mx = m_input.mouseX, my = m_input.mouseY;

        // Check if this window is the hot window (being dragged/resized)
        bool isHotWindow = (m_hotWindow == windowName);
        bool canInteract = isHotWindow || m_hotWindow.empty();

        // Continue dragging/resizing while mouse is held (only for hot window)
        if (ws.dragging && isHotWindow) {
            if (m_input.mouseDown[0]) {
                ws.x = mx - ws.dragOffsetX;
                ws.y = my - ws.dragOffsetY;
            } else {
                ws.dragging = false;
                m_hotWindow.clear();  // Release hot window
            }
        }

        if (ws.resizing && isHotWindow) {
            if (m_input.mouseDown[0]) {
                if (ws.resizeEdge & 1) ws.w = (std::max)(200.0f, mx - ws.x);
                if (ws.resizeEdge & 2) ws.h = (std::max)(100.0f, my - ws.y);
            } else {
                ws.resizing = false;
                m_hotWindow.clear();  // Release hot window
            }
        }

        // Check if mouse is over window (AFTER position updated from drag)
        bool overWindow = mx >= ws.x && mx < ws.x + ws.w && my >= ws.y && my < ws.y + ws.h;
        bool overTitleBar = mx >= ws.x && mx < ws.x + ws.w && my >= ws.y && my < ws.y + s.titleBarHeight;

        // Check if a higher z-order window is blocking this one (cache for widget reuse)
        bool blockedByHigherWindow = IsPointOverHigherWindow(mx, my, windowName);
        ws.mouseBlockedByHigherWindow = blockedByHigherWindow;

        // Resize edges (8px hot zone at bottom and right edges, inside the window)
        const float resizeZone = 8.0f;
        bool overRightEdge = overWindow && mx >= ws.x + ws.w - resizeZone && my >= ws.y + s.titleBarHeight;
        bool overBottomEdge = overWindow && my >= ws.y + ws.h - resizeZone && mx < ws.x + ws.w - resizeZone;
        bool overCorner = overWindow && mx >= ws.x + ws.w - resizeZone && my >= ws.y + ws.h - resizeZone;

        // Check if mouse is over an overlay (dropdown, popup, etc.) - blocks window interaction
        bool blockedByOverlay = IsMouseOverOverlay() || IsClickConsumed(0);

        // Handle starting drag/resize - only if not blocked and no other window is hot
        if (m_input.mousePressed[0] && canInteract && !blockedByHigherWindow && !blockedByOverlay && !ws.dragging && !ws.resizing) {
            if (overTitleBar && !overCorner && !overRightEdge) {
                ws.dragging = true;
                ws.dragOffsetX = mx - ws.x;
                ws.dragOffsetY = my - ws.y;
                m_hotWindow = windowName;  // Capture input
                BringWindowToFront(windowName);
                ConsumeClick(0);  // Consume click for window interaction
            } else if (overCorner) {
                ws.resizing = true;
                ws.resizeEdge = 3;
                m_hotWindow = windowName;
                BringWindowToFront(windowName);
                ConsumeClick(0);
            } else if (overRightEdge) {
                ws.resizing = true;
                ws.resizeEdge = 1;
                m_hotWindow = windowName;
                BringWindowToFront(windowName);
                ConsumeClick(0);
            } else if (overBottomEdge) {
                ws.resizing = true;
                ws.resizeEdge = 2;
                m_hotWindow = windowName;
                BringWindowToFront(windowName);
                ConsumeClick(0);
            } else if (overWindow) {
                BringWindowToFront(windowName);
                // Don't consume here - let widgets in the window handle the click
            }
        }

        // Update focused state
        ws.focused = IsWindowTopmost(windowName);

        // Start new draw command queue for this window (pre-reserve for typical widget count)
        m_windowDrawQueue.push_back(WindowDrawCmd{windowName, {}});
        m_currentDrawCmdIndex = (int)m_windowDrawQueue.size() - 1;
        m_windowDrawQueue[m_currentDrawCmdIndex].commands.reserve(64);  // Typical window has ~30-50 widgets

        // Queue window background and title bar draws (capture values by copy)
        {
            float wx = ws.x, wy = ws.y, ww = ws.w, wh = ws.h;
            float tbh = s.titleBarHeight;
            auto wbg = s.windowBg, wbgGrad = s.windowBgGradient;
            auto tbbg = s.titleBarBg, tbbgGrad = s.titleBarBgGradient;
            auto ttShadow = s.titleTextShadow, tt = s.titleText;
            std::string titleStr = title;
            float titleFontSz = s.ScaledFontSize(s.titleFontSize);

            QueueDraw([=]() {
                m_draw->DrawRectGradient(wx, wy, ww, wh, wbg, wbgGrad);
                m_draw->DrawRectGradient(wx, wy, ww, tbh, tbbg, tbbgGrad);
                m_draw->DrawText(titleStr.c_str(), wx + 10, wy + 6, "Segoe UI", titleFontSz,
                                ttShadow, MinimalD3D11::Color(0,0,0,0), 0, MinimalD3D11::TextAlign::Left);
                m_draw->DrawText(titleStr.c_str(), wx + 9, wy + 5, "Segoe UI", titleFontSz,
                                tt, MinimalD3D11::Color(0,0,0,0), 0, MinimalD3D11::TextAlign::Left);
            });
        }

        // Push clip rect for window content area (widgets will be clipped to this region)
        // This enables partial widget rendering instead of strict hide/show
        {
            float clipX = ws.x + s.borderWidth;
            float clipY = ws.contentStartY;
            float clipW = ws.w - s.borderWidth * 2 - s.scrollbarWidth;
            float clipH = ws.h - s.titleBarHeight - s.widgetPadding - s.borderWidth;

            QueueDraw([=]() {
                m_draw->PushClipRect(clipX, clipY, clipW, clipH);
            });
        }

        return true;
    }

    inline void Context::EndWindow() {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate content height (from layout cursor position)
        ws.contentTotalHeight = ws.layoutY + ws.scrollY - ws.contentStartY + s.widgetPadding;

        // Content area bounds
        float contentTop = ws.contentStartY;
        float contentBottom = ws.y + ws.h - s.widgetPadding;
        float scrollbarX = ws.x + ws.w - s.scrollbarWidth - s.borderWidth;

        // Calculate scroll limits
        float maxScroll = (std::max)(0.0f, ws.contentTotalHeight - ws.contentH);

        // Handle scroll input (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overContent = !inputBlocked && mx >= ws.x && mx < ws.x + ws.w && my >= contentTop && my < contentBottom;
        bool overScrollbar = !inputBlocked && mx >= scrollbarX && mx < scrollbarX + s.scrollbarWidth &&
                            my >= contentTop && my < contentBottom;

        // Scrollbar calculations
        float thumbHeight = (ws.contentTotalHeight > ws.contentH) ?
                           (std::max)(20.0f, ws.contentH * ws.contentH / ws.contentTotalHeight) : 0;
        float thumbY = (maxScroll > 0) ?
                      contentTop + (ws.contentH - thumbHeight) * (ws.scrollY / maxScroll) : contentTop;
        bool overThumb = overScrollbar && my >= thumbY && my < thumbY + thumbHeight;

        // Scrollbar drag (only if click not consumed)
        if (m_input.mousePressed[0] && overScrollbar && ws.contentTotalHeight > ws.contentH && !IsClickConsumed(0)) {
            if (overThumb) {
                ws.scrollbarDragging = true;
                ws.scrollbarDragOffset = my - thumbY;
            } else {
                // Click on track - jump
                float clickRatio = (my - contentTop) / ws.contentH;
                ws.scrollTargetY = clickRatio * maxScroll;
            }
        }

        if (ws.scrollbarDragging) {
            if (m_input.mouseDown[0]) {
                float newThumbY = my - ws.scrollbarDragOffset;
                float scrollRatio = (newThumbY - contentTop) / (ws.contentH - thumbHeight);
                scrollRatio = (std::max)(0.0f, (std::min)(scrollRatio, 1.0f));
                ws.scrollY = scrollRatio * maxScroll;
                ws.scrollTargetY = ws.scrollY;
            } else {
                ws.scrollbarDragging = false;
            }
        }

        // Mouse wheel scroll
        if (overContent && m_input.scrollDelta != 0) {
            ws.scrollTargetY -= m_input.scrollDelta * s.lineHeight * 3;
        }

        // Clamp and smooth scroll
        ws.scrollTargetY = (std::max)(0.0f, (std::min)(ws.scrollTargetY, maxScroll));
        float scrollDiff = ws.scrollTargetY - ws.scrollY;
        if (fabsf(scrollDiff) > 0.5f) {
            ws.scrollY += scrollDiff * (std::min)(1.0f, 12.0f * 0.016f);
        } else {
            ws.scrollY = ws.scrollTargetY;
        }
        ws.scrollY = (std::max)(0.0f, (std::min)(ws.scrollY, maxScroll));

        // Pop clip rect BEFORE drawing scrollbar/border (they should not be clipped)
        QueueDraw([=]() {
            m_draw->PopClipRect();
        });

        // Queue scrollbar and border draws (capture values by copy)
        {
            float wx = ws.x, wy = ws.y, ww = ws.w, wh = ws.h;
            float sbX = scrollbarX;
            float cTop = contentTop;
            float cH = ws.contentH;
            float ctH = ws.contentTotalHeight;
            float currentScrollY = ws.scrollY;
            float thH = thumbHeight;
            float mxCopy = mx, myCopy = my;
            bool sbDragging = ws.scrollbarDragging;
            bool wsFocused = ws.focused;
            auto sbBg = s.scrollbarBg;
            auto sbThumb = s.scrollbarThumb;
            auto sbThumbHover = s.scrollbarThumbHover;
            auto sbThumbActive = s.scrollbarThumbActive;
            auto wBorder = s.windowBorder;
            auto wBorderFocused = s.windowBorderFocused;
            float bRadius = s.borderRadius;
            float bWidth = s.borderWidth;
            float sbWidth = s.scrollbarWidth;

            QueueDraw([=]() {
                // Draw scrollbar if needed
                if (ctH > cH) {
                    m_draw->DrawRect(sbX, cTop, sbWidth, cH, sbBg);

                    float mScroll = (std::max)(0.0f, ctH - cH);
                    float currentThumbY = (mScroll > 0) ?
                                         cTop + (cH - thH) * (currentScrollY / mScroll) : cTop;

                    bool thumbHover = mxCopy >= sbX && mxCopy < sbX + sbWidth &&
                                     myCopy >= currentThumbY && myCopy < currentThumbY + thH;
                    MinimalD3D11::Color thumbColor = sbDragging ? sbThumbActive :
                                                    (thumbHover ? sbThumbHover : sbThumb);

                    m_draw->DrawRoundedRect(sbX + 2, currentThumbY, sbWidth - 4, thH, 3.0f, thumbColor);
                }

                // Draw border on top of everything
                MinimalD3D11::Color borderColor = wsFocused ? wBorderFocused : wBorder;
                m_draw->DrawRoundedRectOutline(wx, wy, ww, wh, bRadius, bWidth, borderColor);
            });
        }

        m_currentDrawCmdIndex = -1;
        m_currentWindow = nullptr;
        m_currentWindowName.clear();
    }

    // ============================================================================
    // LUA TOKENIZER - Ultra-fast with hash lookup
    // ============================================================================

    // FNV-1a hash for fast string hashing
    __forceinline uint32_t fnv1a_hash(const char* str, size_t len) {
        uint32_t hash = 2166136261u;
        for (size_t i = 0; i < len; i++) {
            hash ^= (uint8_t)str[i];
            hash *= 16777619u;
        }
        return hash;
    }

    // ============================================================================
    // SYNTAX TOKENIZER - Compact multi-language support
    // ============================================================================

    struct KeywordTable {
        static constexpr int TABLE_SIZE = 128;
        struct Entry { uint32_t hash; TokenType type; char word[20]; };
        Entry table[TABLE_SIZE];

        KeywordTable() { memset(table, 0, sizeof(table)); }

        void Add(const char* word, TokenType type) {
            size_t len = strlen(word);
            uint32_t h = fnv1a_hash(word, len);
            int idx = h & (TABLE_SIZE - 1);
            while (table[idx].hash != 0) idx = (idx + 1) & (TABLE_SIZE - 1);
            table[idx].hash = h;
            table[idx].type = type;
            strncpy_s(table[idx].word, word, 19);
        }

        void AddList(const char** words, TokenType type) {
            for (; *words; words++) Add(*words, type);
        }

        __forceinline TokenType Lookup(const char* word, size_t len) const {
            if (len == 0 || len > 19) return TokenType::Default;
            uint32_t h = fnv1a_hash(word, len);
            int idx = h & (TABLE_SIZE - 1);
            for (int i = 0; i < 8; i++) {
                if (table[idx].hash == 0) return TokenType::Default;
                if (table[idx].hash == h && strncmp(table[idx].word, word, len) == 0 && table[idx].word[len] == 0)
                    return table[idx].type;
                idx = (idx + 1) & (TABLE_SIZE - 1);
            }
            return TokenType::Default;
        }
    };

    // Language definitions - keywords, types, builtins for each language
    struct LangDef {
        const char* lineComment;      // "//" or "#" or "--"
        const char* blockStart;       // "/*" or "--[[" or "'''"
        const char* blockEnd;         // "*/" or "]]" or "'''"
        bool hasPreprocessor;         // #include, #define, etc.
        bool backtickStrings;         // JavaScript template literals
        bool rawStrings;              // r"..." or @"..."
        KeywordTable keywords;
    };

    // Static language definitions
    inline LangDef& GetLangDef(Language lang) {
        static LangDef defs[9];
        static bool initialized = false;

        if (!initialized) {
            initialized = true;

            // Lua
            {
                LangDef& d = defs[(int)Language::Lua];
                d.lineComment = "--"; d.blockStart = "--[["; d.blockEnd = "]]";
                d.hasPreprocessor = false; d.backtickStrings = false; d.rawStrings = false;
                const char* kw[] = {"and","break","do","else","elseif","end","false","for","function","goto","if","in","local","nil","not","or","repeat","return","then","true","until","while",nullptr};
                const char* bi[] = {"print","pairs","ipairs","next","tonumber","tostring","type","assert","error","pcall","xpcall","select","unpack","rawget","rawset","setmetatable","getmetatable","string","table","math","io","os","coroutine","debug",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(bi, TokenType::Builtin);
            }
            // C/C++
            {
                LangDef& d = defs[(int)Language::Cpp];
                d.lineComment = "//"; d.blockStart = "/*"; d.blockEnd = "*/";
                d.hasPreprocessor = true; d.backtickStrings = false; d.rawStrings = false;
                const char* kw[] = {"auto","break","case","catch","class","const","constexpr","continue","default","delete","do","else","enum","explicit","extern","false","for","friend","goto","if","inline","mutable","namespace","new","noexcept","nullptr","operator","private","protected","public","register","return","sizeof","static","static_cast","dynamic_cast","reinterpret_cast","const_cast","struct","switch","template","this","throw","true","try","typedef","typeid","typename","union","using","virtual","volatile","while","override","final",nullptr};
                const char* ty[] = {"void","bool","char","short","int","long","float","double","signed","unsigned","int8_t","int16_t","int32_t","int64_t","uint8_t","uint16_t","uint32_t","uint64_t","size_t","ptrdiff_t","wchar_t","char16_t","char32_t","string","vector","map","set","unordered_map","unordered_set","array","list","deque","pair","tuple","shared_ptr","unique_ptr","weak_ptr","optional","variant","any","span","string_view",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(ty, TokenType::Type);
            }
            // Python
            {
                LangDef& d = defs[(int)Language::Python];
                d.lineComment = "#"; d.blockStart = "\"\"\""; d.blockEnd = "\"\"\"";
                d.hasPreprocessor = false; d.backtickStrings = false; d.rawStrings = true;
                const char* kw[] = {"False","None","True","and","as","assert","async","await","break","class","continue","def","del","elif","else","except","finally","for","from","global","if","import","in","is","lambda","nonlocal","not","or","pass","raise","return","try","while","with","yield",nullptr};
                const char* bi[] = {"abs","all","any","bin","bool","bytearray","bytes","callable","chr","classmethod","compile","complex","delattr","dict","dir","divmod","enumerate","eval","exec","filter","float","format","frozenset","getattr","globals","hasattr","hash","help","hex","id","input","int","isinstance","issubclass","iter","len","list","locals","map","max","memoryview","min","next","object","oct","open","ord","pow","print","property","range","repr","reversed","round","set","setattr","slice","sorted","staticmethod","str","sum","super","tuple","type","vars","zip",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(bi, TokenType::Builtin);
            }
            // JavaScript/TypeScript
            {
                LangDef& d = defs[(int)Language::JavaScript];
                d.lineComment = "//"; d.blockStart = "/*"; d.blockEnd = "*/";
                d.hasPreprocessor = false; d.backtickStrings = true; d.rawStrings = false;
                const char* kw[] = {"async","await","break","case","catch","class","const","continue","debugger","default","delete","do","else","enum","export","extends","false","finally","for","function","if","implements","import","in","instanceof","interface","let","new","null","of","package","private","protected","public","return","static","super","switch","this","throw","true","try","typeof","undefined","var","void","while","with","yield",nullptr};
                const char* bi[] = {"Array","Boolean","Date","Error","Function","JSON","Map","Math","Number","Object","Promise","Proxy","Reflect","RegExp","Set","String","Symbol","WeakMap","WeakSet","console","document","window","fetch","setTimeout","setInterval","parseInt","parseFloat","isNaN","isFinite","decodeURI","encodeURI","require","module","exports",nullptr};
                const char* ty[] = {"any","boolean","number","string","symbol","bigint","unknown","never","void",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(bi, TokenType::Builtin);
                d.keywords.AddList(ty, TokenType::Type);
            }
            // Rust
            {
                LangDef& d = defs[(int)Language::Rust];
                d.lineComment = "//"; d.blockStart = "/*"; d.blockEnd = "*/";
                d.hasPreprocessor = false; d.backtickStrings = false; d.rawStrings = true;
                const char* kw[] = {"as","async","await","break","const","continue","crate","dyn","else","enum","extern","false","fn","for","if","impl","in","let","loop","match","mod","move","mut","pub","ref","return","self","Self","static","struct","super","trait","true","type","union","unsafe","use","where","while",nullptr};
                const char* ty[] = {"bool","char","str","i8","i16","i32","i64","i128","isize","u8","u16","u32","u64","u128","usize","f32","f64","String","Vec","Box","Rc","Arc","Cell","RefCell","Option","Result","Some","None","Ok","Err",nullptr};
                const char* bi[] = {"println","print","eprintln","eprint","format","panic","assert","assert_eq","assert_ne","debug_assert","vec","todo","unimplemented","unreachable",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(ty, TokenType::Type);
                d.keywords.AddList(bi, TokenType::Builtin);
            }
            // Go
            {
                LangDef& d = defs[(int)Language::Go];
                d.lineComment = "//"; d.blockStart = "/*"; d.blockEnd = "*/";
                d.hasPreprocessor = false; d.backtickStrings = true; d.rawStrings = false;
                const char* kw[] = {"break","case","chan","const","continue","default","defer","else","fallthrough","for","func","go","goto","if","import","interface","map","package","range","return","select","struct","switch","type","var",nullptr};
                const char* ty[] = {"bool","byte","complex64","complex128","error","float32","float64","int","int8","int16","int32","int64","rune","string","uint","uint8","uint16","uint32","uint64","uintptr",nullptr};
                const char* bi[] = {"append","cap","close","complex","copy","delete","imag","len","make","new","panic","print","println","real","recover","true","false","nil","iota",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(ty, TokenType::Type);
                d.keywords.AddList(bi, TokenType::Builtin);
            }
            // C#
            {
                LangDef& d = defs[(int)Language::CSharp];
                d.lineComment = "//"; d.blockStart = "/*"; d.blockEnd = "*/";
                d.hasPreprocessor = true; d.backtickStrings = false; d.rawStrings = true;
                const char* kw[] = {"abstract","as","base","break","case","catch","checked","class","const","continue","default","delegate","do","else","enum","event","explicit","extern","false","finally","fixed","for","foreach","goto","if","implicit","in","interface","internal","is","lock","namespace","new","null","object","operator","out","override","params","private","protected","public","readonly","ref","return","sealed","sizeof","stackalloc","static","struct","switch","this","throw","true","try","typeof","unchecked","unsafe","using","virtual","void","volatile","while","async","await","var","dynamic","nameof","when","yield",nullptr};
                const char* ty[] = {"bool","byte","char","decimal","double","float","int","long","sbyte","short","string","uint","ulong","ushort","nint","nuint","List","Dictionary","HashSet","Queue","Stack","Array","Tuple","Task","Action","Func","Span","Memory",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(ty, TokenType::Type);
            }
            // Java
            {
                LangDef& d = defs[(int)Language::Java];
                d.lineComment = "//"; d.blockStart = "/*"; d.blockEnd = "*/";
                d.hasPreprocessor = false; d.backtickStrings = false; d.rawStrings = false;
                const char* kw[] = {"abstract","assert","break","case","catch","class","const","continue","default","do","else","enum","extends","final","finally","for","goto","if","implements","import","instanceof","interface","native","new","package","private","protected","public","return","static","strictfp","super","switch","synchronized","this","throw","throws","transient","try","void","volatile","while","true","false","null","var","yield","record","sealed","permits","non-sealed",nullptr};
                const char* ty[] = {"boolean","byte","char","double","float","int","long","short","String","Integer","Long","Double","Float","Boolean","Character","Byte","Short","Object","Class","List","ArrayList","Map","HashMap","Set","HashSet","Optional","Stream",nullptr};
                d.keywords.AddList(kw, TokenType::Keyword);
                d.keywords.AddList(ty, TokenType::Type);
            }
        }
        return defs[(int)lang];
    }

    // Unified tokenizer for all languages
    inline void Context::Tokenize(TextBuffer& buffer) {
        if (!buffer.dirty) return;
        buffer.dirty = false;

        if (buffer.language == Language::None) {
            buffer.tokenTypes.resize(buffer.lines.size());
            for (auto& t : buffer.tokenTypes) t.clear();
            return;
        }

        LangDef& lang = GetLangDef(buffer.language);
        buffer.tokenTypes.resize(buffer.lines.size());

        bool inBlock = false;
        size_t lcLen = lang.lineComment ? strlen(lang.lineComment) : 0;
        size_t bsLen = lang.blockStart ? strlen(lang.blockStart) : 0;
        size_t beLen = lang.blockEnd ? strlen(lang.blockEnd) : 0;

        for (size_t lineIdx = 0; lineIdx < buffer.lines.size(); lineIdx++) {
            const std::string& line = buffer.lines[lineIdx];
            buffer.tokenTypes[lineIdx].assign(line.size(), TokenType::Default);
            auto& tok = buffer.tokenTypes[lineIdx];

            size_t i = 0;
            while (i < line.size()) {
                // Block comment continuation
                if (inBlock) {
                    if (beLen && i + beLen <= line.size() && strncmp(&line[i], lang.blockEnd, beLen) == 0) {
                        for (size_t j = 0; j < beLen; j++) tok[i++] = TokenType::Comment;
                        inBlock = false;
                    } else {
                        tok[i++] = TokenType::Comment;
                    }
                    continue;
                }

                unsigned char c = (unsigned char)line[i];
                if (c >= 0x80) { i++; continue; }  // Skip UTF-8 continuation bytes

                // Preprocessor
                if (lang.hasPreprocessor && c == '#' && i == line.find_first_not_of(" \t")) {
                    while (i < line.size()) tok[i++] = TokenType::Preprocessor;
                    continue;
                }

                // Block comment start
                if (bsLen && i + bsLen <= line.size() && strncmp(&line[i], lang.blockStart, bsLen) == 0) {
                    inBlock = true;
                    for (size_t j = 0; j < bsLen; j++) tok[i++] = TokenType::Comment;
                    continue;
                }

                // Line comment
                if (lcLen && i + lcLen <= line.size() && strncmp(&line[i], lang.lineComment, lcLen) == 0) {
                    while (i < line.size()) tok[i++] = TokenType::Comment;
                    continue;
                }

                // Strings (", ', `)
                if (c == '"' || c == '\'' || (lang.backtickStrings && c == '`')) {
                    // Check for triple-quote (Python)
                    if (bsLen == 3 && i + 3 <= line.size() && line[i] == '"' && line[i+1] == '"' && line[i+2] == '"') {
                        inBlock = true;
                        tok[i++] = tok[i++] = tok[i++] = TokenType::String;
                        continue;
                    }
                    char quote = c;
                    tok[i++] = TokenType::String;
                    while (i < line.size()) {
                        tok[i] = TokenType::String;
                        if (line[i] == quote && (i == 0 || line[i-1] != '\\')) { i++; break; }
                        i++;
                    }
                    continue;
                }

                // Numbers
                if (isdigit(c) || (c == '.' && i + 1 < line.size() && isdigit((unsigned char)line[i+1]))) {
                    while (i < line.size() && (isalnum((unsigned char)line[i]) || line[i] == '.' || line[i] == '_')) {
                        tok[i++] = TokenType::Number;
                    }
                    continue;
                }

                // Identifiers
                if (isalpha(c) || c == '_') {
                    size_t start = i;
                    while (i < line.size() && (isalnum((unsigned char)line[i]) || line[i] == '_')) i++;
                    size_t len = i - start;

                    TokenType type = lang.keywords.Lookup(line.c_str() + start, len);
                    if (type == TokenType::Default) {
                        // Check for function call
                        size_t j = i;
                        while (j < line.size() && line[j] == ' ') j++;
                        if (j < line.size() && line[j] == '(') type = TokenType::Function;
                    }
                    if (start + len <= tok.size()) std::fill_n(&tok[start], len, type);
                    continue;
                }

                // Operators
                if (strchr("+-*/%^&|~!=<>?:.;,(){}[]@#$\\", c)) {
                    tok[i++] = TokenType::Operator;
                    continue;
                }

                i++;
            }
        }
    }

    inline MinimalD3D11::Color Context::GetTokenColor(TokenType type) {
        switch (type) {
            case TokenType::Keyword:      return m_skin.luaKeyword;
            case TokenType::String:       return m_skin.luaString;
            case TokenType::Number:       return m_skin.luaNumber;
            case TokenType::Comment:      return m_skin.luaComment;
            case TokenType::Function:     return m_skin.luaFunction;
            case TokenType::Operator:     return m_skin.luaOperator;
            case TokenType::Builtin:      return m_skin.luaBuiltin;
            case TokenType::Preprocessor: return MinimalD3D11::Color(155, 112, 184, 255);  // Purple
            case TokenType::Type:         return MinimalD3D11::Color(78, 201, 176, 255);   // Teal
            default:                      return m_skin.editorText;
        }
    }

    inline void Context::ClampCursor(TextBuffer& buffer) {
        if (buffer.cursorLine < 0) buffer.cursorLine = 0;
        if (buffer.cursorLine >= (int)buffer.lines.size())
            buffer.cursorLine = (int)buffer.lines.size() - 1;
        if (buffer.cursorCol < 0) buffer.cursorCol = 0;
        // Clamp to codepoint count, not byte count
        int maxCol = CountCodepoints(buffer.lines[buffer.cursorLine]);
        if (buffer.cursorCol > maxCol)
            buffer.cursorCol = maxCol;
    }

    inline void Context::GetOrderedSelection(const TextBuffer& buffer, int& startLine, int& startCol, int& endLine, int& endCol) {
        if (buffer.selStartLine < buffer.selEndLine ||
            (buffer.selStartLine == buffer.selEndLine && buffer.selStartCol < buffer.selEndCol)) {
            startLine = buffer.selStartLine;
            startCol = buffer.selStartCol;
            endLine = buffer.selEndLine;
            endCol = buffer.selEndCol;
        } else {
            startLine = buffer.selEndLine;
            startCol = buffer.selEndCol;
            endLine = buffer.selStartLine;
            endCol = buffer.selStartCol;
        }
    }

    inline std::string Context::GetSelectedText(const TextBuffer& buffer) {
        if (!buffer.hasSelection) return "";

        int startLine, startCol, endLine, endCol;
        GetOrderedSelection(buffer, startLine, startCol, endLine, endCol);

        std::string result;
        for (int line = startLine; line <= endLine; line++) {
            const std::string& lineStr = buffer.lines[line];
            // Convert visual columns to byte offsets
            int byteStart = (line == startLine) ? ColumnToByteOffset(lineStr, startCol) : 0;
            int byteEnd = (line == endLine) ? ColumnToByteOffset(lineStr, endCol) : (int)lineStr.size();
            if (byteEnd > byteStart) {
                result += lineStr.substr(byteStart, byteEnd - byteStart);
            }
            if (line < endLine) result += '\n';
        }
        return result;
    }

    inline void Context::DeleteSelection(TextBuffer& buffer) {
        if (!buffer.hasSelection) return;

        int startLine, startCol, endLine, endCol;
        GetOrderedSelection(buffer, startLine, startCol, endLine, endCol);

        // Convert visual columns to byte offsets
        int startByte = ColumnToByteOffset(buffer.lines[startLine], startCol);
        int endByte = ColumnToByteOffset(buffer.lines[endLine], endCol);

        if (startLine == endLine) {
            // Single line selection
            buffer.lines[startLine].erase(startByte, endByte - startByte);
        } else {
            // Multi-line selection
            // Combine the part before selection on startLine with part after selection on endLine
            std::string newLine = buffer.lines[startLine].substr(0, startByte) +
                                 buffer.lines[endLine].substr(endByte);
            buffer.lines[startLine] = newLine;

            // Erase lines from startLine+1 to endLine (inclusive)
            // Make sure the range is valid
            int eraseStart = startLine + 1;
            int eraseEnd = endLine + 1;  // One past the last line to erase
            if (eraseStart < (int)buffer.lines.size() && eraseStart <= eraseEnd) {
                eraseEnd = (std::min)(eraseEnd, (int)buffer.lines.size());
                buffer.lines.erase(buffer.lines.begin() + eraseStart,
                                  buffer.lines.begin() + eraseEnd);
            }
            if (eraseStart < (int)buffer.tokenTypes.size()) {
                eraseEnd = (std::min)(eraseEnd, (int)buffer.tokenTypes.size());
                buffer.tokenTypes.erase(buffer.tokenTypes.begin() + eraseStart,
                                       buffer.tokenTypes.begin() + eraseEnd);
            }
        }

        // Ensure we always have at least one line
        if (buffer.lines.empty()) {
            buffer.lines.push_back("");
            buffer.tokenTypes.push_back({});
        }

        buffer.cursorLine = (std::min)(startLine, (int)buffer.lines.size() - 1);
        buffer.cursorCol = (std::min)(startCol, (int)buffer.lines[buffer.cursorLine].size());
        buffer.hasSelection = false;
        buffer.dirty = true;
    }

    inline void Context::SetClipboardText(const std::string& text) {
        if (OpenClipboard(m_hwnd)) {
            EmptyClipboard();
            // Convert UTF-8 to UTF-16 for clipboard
            int wlen = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
            HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, wlen * sizeof(wchar_t));
            if (hMem) {
                wchar_t* pMem = (wchar_t*)GlobalLock(hMem);
                MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, pMem, wlen);
                GlobalUnlock(hMem);
                SetClipboardData(CF_UNICODETEXT, hMem);
            }
            CloseClipboard();
        }
    }

    inline std::string Context::GetClipboardText() {
        std::string result;
        if (OpenClipboard(m_hwnd)) {
            // Get Unicode text from clipboard and convert to UTF-8
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                wchar_t* pText = (wchar_t*)GlobalLock(hData);
                if (pText) {
                    int utf8len = WideCharToMultiByte(CP_UTF8, 0, pText, -1, nullptr, 0, nullptr, nullptr);
                    if (utf8len > 0) {
                        result.resize(utf8len - 1);  // -1 to exclude null terminator
                        WideCharToMultiByte(CP_UTF8, 0, pText, -1, &result[0], utf8len, nullptr, nullptr);
                    }
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
        return result;
    }

    // Convert byte offset to visual column (codepoint count)
    inline int Context::ByteOffsetToColumn(const std::string& str, int byteOffset) {
        int col = 0;
        int i = 0;
        while (i < byteOffset && i < (int)str.size()) {
            unsigned char c = (unsigned char)str[i];
            if (c < 0x80) i += 1;           // ASCII
            else if ((c & 0xE0) == 0xC0) i += 2;  // 2-byte
            else if ((c & 0xF0) == 0xE0) i += 3;  // 3-byte
            else if ((c & 0xF8) == 0xF0) i += 4;  // 4-byte
            else i += 1;  // Invalid, skip
            col++;
        }
        return col;
    }

    // Convert visual column (codepoint index) to byte offset
    inline int Context::ColumnToByteOffset(const std::string& str, int column) {
        int col = 0;
        int i = 0;
        while (col < column && i < (int)str.size()) {
            unsigned char c = (unsigned char)str[i];
            if (c < 0x80) i += 1;           // ASCII
            else if ((c & 0xE0) == 0xC0) i += 2;  // 2-byte
            else if ((c & 0xF0) == 0xE0) i += 3;  // 3-byte
            else if ((c & 0xF8) == 0xF0) i += 4;  // 4-byte
            else i += 1;  // Invalid, skip
            col++;
        }
        return (std::min)(i, (int)str.size());
    }

    // Count total codepoints in string
    inline int Context::CountCodepoints(const std::string& str) {
        return ByteOffsetToColumn(str, (int)str.size());
    }

    // Find column (codepoint index) from pixel X position using actual glyph widths
    inline int Context::PixelXToColumn(const std::string& str, float pixelX, const char* fontName, float fontSize) {
        if (pixelX <= 0 || str.empty()) return 0;
        (void)fontName; (void)fontSize;  // Unused - using monospace charWidth

        // Use monospace charWidth for O(1) calculation
        float charW = m_skin.charWidth;
        int col = (int)((pixelX + charW * 0.5f) / charW);  // Round to nearest column

        // Clamp to actual string length (count codepoints)
        int maxCol = CountCodepoints(str);
        return (col > maxCol) ? maxCol : col;
    }

    inline void Context::HandleTextInput(TextBuffer& buffer, char c) {
        // Reset cursor blink on any input
        QueryPerformanceCounter(&m_lastBlinkTime);
        m_cursorVisible = true;

        if (buffer.hasSelection) {
            DeleteSelection(buffer);
        }

        int bytePos = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
        buffer.lines[buffer.cursorLine].insert(bytePos, 1, c);
        buffer.cursorCol++;  // ASCII char = 1 codepoint
        buffer.dirty = true;
        buffer.needsScrollToCursor = true;  // Scroll to cursor after typing
    }

    inline void Context::HandleKeyDown(TextBuffer& buffer, int key) {
        // Reset cursor blink on any input
        QueryPerformanceCounter(&m_lastBlinkTime);
        m_cursorVisible = true;

        bool shift = m_input.shift;
        bool ctrl = m_input.ctrl;

        // Start selection if shift is pressed
        auto startSel = [&]() {
            if (shift && !buffer.hasSelection) {
                buffer.hasSelection = true;
                buffer.selStartLine = buffer.cursorLine;
                buffer.selStartCol = buffer.cursorCol;
            } else if (!shift) {
                buffer.hasSelection = false;
            }
        };

        auto updateSelEnd = [&]() {
            if (shift) {
                buffer.selEndLine = buffer.cursorLine;
                buffer.selEndCol = buffer.cursorCol;
            }
        };

        switch (key) {
            case VK_LEFT:
                startSel();
                if (ctrl) {
                    // Word jump left - work with bytes for character inspection
                    int bytePos = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                    while (bytePos > 0 && buffer.lines[buffer.cursorLine][bytePos-1] == ' ')
                        bytePos--;
                    while (bytePos > 0 && buffer.lines[buffer.cursorLine][bytePos-1] != ' ')
                        bytePos--;
                    buffer.cursorCol = ByteOffsetToColumn(buffer.lines[buffer.cursorLine], bytePos);
                } else {
                    if (buffer.cursorCol > 0) {
                        buffer.cursorCol--;
                    } else if (buffer.cursorLine > 0) {
                        buffer.cursorLine--;
                        buffer.cursorCol = CountCodepoints(buffer.lines[buffer.cursorLine]);
                    }
                }
                updateSelEnd();
                break;

            case VK_RIGHT:
                startSel();
                if (ctrl) {
                    // Word jump right - work with bytes for character inspection
                    const std::string& line = buffer.lines[buffer.cursorLine];
                    int bytePos = ColumnToByteOffset(line, buffer.cursorCol);
                    int lineLen = (int)line.size();
                    while (bytePos < lineLen && line[bytePos] != ' ')
                        bytePos++;
                    while (bytePos < lineLen && line[bytePos] == ' ')
                        bytePos++;
                    buffer.cursorCol = ByteOffsetToColumn(line, bytePos);
                } else {
                    int lineLen = CountCodepoints(buffer.lines[buffer.cursorLine]);
                    if (buffer.cursorCol < lineLen) {
                        buffer.cursorCol++;
                    } else if (buffer.cursorLine < (int)buffer.lines.size() - 1) {
                        buffer.cursorLine++;
                        buffer.cursorCol = 0;
                    }
                }
                updateSelEnd();
                break;

            case VK_UP:
                startSel();
                if (buffer.cursorLine > 0) {
                    buffer.cursorLine--;
                    ClampCursor(buffer);
                }
                updateSelEnd();
                break;

            case VK_DOWN:
                startSel();
                if (buffer.cursorLine < (int)buffer.lines.size() - 1) {
                    buffer.cursorLine++;
                    ClampCursor(buffer);
                }
                updateSelEnd();
                break;

            case VK_HOME:
                startSel();
                if (ctrl) {
                    buffer.cursorLine = 0;
                }
                buffer.cursorCol = 0;
                updateSelEnd();
                break;

            case VK_END:
                startSel();
                if (ctrl) {
                    buffer.cursorLine = (int)buffer.lines.size() - 1;
                }
                buffer.cursorCol = CountCodepoints(buffer.lines[buffer.cursorLine]);
                updateSelEnd();
                break;

            case VK_RETURN:
                if (buffer.hasSelection) DeleteSelection(buffer);
                {
                    int bytePos = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                    std::string remainder = buffer.lines[buffer.cursorLine].substr(bytePos);
                    buffer.lines[buffer.cursorLine] = buffer.lines[buffer.cursorLine].substr(0, bytePos);
                    buffer.lines.insert(buffer.lines.begin() + buffer.cursorLine + 1, remainder);
                    buffer.tokenTypes.insert(buffer.tokenTypes.begin() + buffer.cursorLine + 1, {});
                    buffer.cursorLine++;
                    buffer.cursorCol = 0;
                    buffer.dirty = true;
                }
                break;

            case VK_BACK:
                if (buffer.hasSelection) {
                    DeleteSelection(buffer);
                } else if (buffer.cursorCol > 0) {
                    // Delete the character (codepoint) before cursor
                    int byteEnd = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                    int byteStart = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol - 1);
                    buffer.lines[buffer.cursorLine].erase(byteStart, byteEnd - byteStart);
                    buffer.cursorCol--;
                    buffer.dirty = true;
                } else if (buffer.cursorLine > 0) {
                    // Merging current line into previous line
                    int lineToRemove = buffer.cursorLine;
                    buffer.cursorCol = CountCodepoints(buffer.lines[buffer.cursorLine - 1]);
                    buffer.lines[buffer.cursorLine - 1] += buffer.lines[buffer.cursorLine];
                    buffer.cursorLine--;
                    buffer.lines.erase(buffer.lines.begin() + lineToRemove);
                    if (lineToRemove < (int)buffer.tokenTypes.size()) {
                        buffer.tokenTypes.erase(buffer.tokenTypes.begin() + lineToRemove);
                    }
                    buffer.dirty = true;
                }
                break;

            case VK_DELETE:
                if (buffer.hasSelection) {
                    DeleteSelection(buffer);
                } else {
                    int lineCodepoints = CountCodepoints(buffer.lines[buffer.cursorLine]);
                    if (buffer.cursorCol < lineCodepoints) {
                        // Delete the character (codepoint) at cursor
                        int byteStart = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                        int byteEnd = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol + 1);
                        buffer.lines[buffer.cursorLine].erase(byteStart, byteEnd - byteStart);
                        buffer.dirty = true;
                    } else if (buffer.cursorLine < (int)buffer.lines.size() - 1) {
                        buffer.lines[buffer.cursorLine] += buffer.lines[buffer.cursorLine + 1];
                        buffer.lines.erase(buffer.lines.begin() + buffer.cursorLine + 1);
                        buffer.tokenTypes.erase(buffer.tokenTypes.begin() + buffer.cursorLine + 1);
                        buffer.dirty = true;
                    }
                }
                break;

            case VK_TAB:
                if (buffer.hasSelection) DeleteSelection(buffer);
                {
                    int bytePos = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                    buffer.lines[buffer.cursorLine].insert(bytePos, "    ");
                    buffer.cursorCol += 4;
                    buffer.dirty = true;
                }
                break;

            case 'A':
                if (ctrl) {
                    // Select all
                    buffer.hasSelection = true;
                    buffer.selStartLine = 0;
                    buffer.selStartCol = 0;
                    buffer.selEndLine = (int)buffer.lines.size() - 1;
                    buffer.selEndCol = CountCodepoints(buffer.lines[buffer.selEndLine]);
                    buffer.cursorLine = buffer.selEndLine;
                    buffer.cursorCol = buffer.selEndCol;
                }
                break;

            case 'C':
                if (ctrl && buffer.hasSelection) {
                    SetClipboardText(GetSelectedText(buffer));
                }
                break;

            case 'X':
                if (ctrl && buffer.hasSelection) {
                    SetClipboardText(GetSelectedText(buffer));
                    DeleteSelection(buffer);
                }
                break;

            case 'V':
                if (ctrl) {
                    if (buffer.hasSelection) DeleteSelection(buffer);
                    std::string text = GetClipboardText();
                    // Process paste line by line to handle UTF-8 correctly
                    size_t i = 0;
                    while (i < text.size()) {
                        if (text[i] == '\n') {
                            int bytePos = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                            std::string remainder = buffer.lines[buffer.cursorLine].substr(bytePos);
                            buffer.lines[buffer.cursorLine] = buffer.lines[buffer.cursorLine].substr(0, bytePos);
                            buffer.lines.insert(buffer.lines.begin() + buffer.cursorLine + 1, remainder);
                            buffer.tokenTypes.insert(buffer.tokenTypes.begin() + buffer.cursorLine + 1, {});
                            buffer.cursorLine++;
                            buffer.cursorCol = 0;
                            i++;
                        } else if (text[i] == '\r') {
                            i++;  // Skip CR
                        } else {
                            // Find the end of this UTF-8 character with validation
                            unsigned char c = (unsigned char)text[i];
                            int charLen = 1;
                            if ((c & 0x80) == 0x00) charLen = 1;       // ASCII (0xxxxxxx)
                            else if ((c & 0xE0) == 0xC0) charLen = 2;  // 2-byte (110xxxxx)
                            else if ((c & 0xF0) == 0xE0) charLen = 3;  // 3-byte (1110xxxx)
                            else if ((c & 0xF8) == 0xF0) charLen = 4;  // 4-byte (11110xxx)
                            else { i++; continue; }  // Invalid start byte, skip

                            // Validate continuation bytes (must be 10xxxxxx)
                            bool valid = true;
                            for (int j = 1; j < charLen && i + j < text.size(); j++) {
                                if (((unsigned char)text[i + j] & 0xC0) != 0x80) {
                                    valid = false;
                                    break;
                                }
                            }
                            if (!valid || i + charLen > text.size()) { i++; continue; }  // Skip invalid

                            // Insert the full UTF-8 character
                            int bytePos = ColumnToByteOffset(buffer.lines[buffer.cursorLine], buffer.cursorCol);
                            buffer.lines[buffer.cursorLine].insert(bytePos, text.substr(i, charLen));
                            buffer.cursorCol++;  // One codepoint
                            i += charLen;
                        }
                    }
                    buffer.dirty = true;
                }
                break;
        }

        // Scroll to cursor after any key action that might move it
        buffer.needsScrollToCursor = true;
    }

    // ============================================================================
    // TEXT EDITOR WIDGET
    // ============================================================================

    inline bool Context::TextEditor(const char* id, TextBuffer& buffer, float height) {
        if (!m_currentWindow) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Editor area - use layoutY to respect widgets placed before the editor
        float editorX = ws.x + s.borderWidth;
        float editorTopPad = 4.0f;  // Small padding at top
        float editorY = ws.layoutY + editorTopPad;
        float editorW = ws.w - s.borderWidth * 2 - s.scrollbarWidth;
        // Calculate available height from current position to bottom of window
        float availableHeight = ws.y + ws.h - editorY - s.borderWidth;
        float editorH = (height > 0) ? height : availableHeight;

        // Content area (excluding line numbers)
        float textX = editorX + s.lineNumberWidth;
        float textW = editorW - s.lineNumberWidth;

        // Scrollbar calculations (needed for input handling)
        float scrollbarX = editorX + editorW;
        float contentHeight = buffer.lines.size() * s.lineHeight;
        float maxScroll = (std::max)(0.0f, contentHeight - editorH);
        float thumbHeight = (contentHeight > editorH) ? (std::max)(20.0f, editorH * editorH / contentHeight) : 0;
        float thumbY = (maxScroll > 0) ? editorY + (editorH - thumbHeight) * (buffer.scrollY / maxScroll) : editorY;

        // Tokenize if dirty
        Tokenize(buffer);

        // Handle input if window is focused and not dragging/resizing (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overEditor = !inputBlocked && mx >= textX && mx < textX + textW && my >= editorY && my < editorY + editorH;
        bool overScrollbar = !inputBlocked && mx >= scrollbarX && mx < scrollbarX + s.scrollbarWidth && my >= editorY && my < editorY + editorH;
        bool overThumb = overScrollbar && my >= thumbY && my < thumbY + thumbHeight && contentHeight > editorH;

        // Make sure we're not in the title bar area
        bool overTitleBar = mx >= ws.x && mx < ws.x + ws.w && my >= ws.y && my < ws.y + s.titleBarHeight;

        if (ws.focused && !ws.dragging && !ws.resizing && !overTitleBar && !IsClickConsumed(0)) {
            // Scrollbar click to start dragging
            if (m_input.mousePressed[0] && overScrollbar && contentHeight > editorH) {
                if (overThumb) {
                    buffer.scrollbarDragging = true;
                    buffer.scrollbarDragOffset = my - thumbY;
                } else {
                    // Click on track - jump to position
                    float clickRatio = (my - editorY) / editorH;
                    buffer.scrollTargetY = clickRatio * maxScroll;
                    buffer.scrollTargetY = (std::max)(0.0f, (std::min)(buffer.scrollTargetY, maxScroll));
                }
            }

            // Continue scrollbar dragging
            if (buffer.scrollbarDragging) {
                if (m_input.mouseDown[0]) {
                    float newThumbY = my - buffer.scrollbarDragOffset;
                    float scrollRatio = (newThumbY - editorY) / (editorH - thumbHeight);
                    scrollRatio = (std::max)(0.0f, (std::min)(scrollRatio, 1.0f));
                    buffer.scrollY = scrollRatio * maxScroll;
                    buffer.scrollTargetY = buffer.scrollY;
                } else {
                    buffer.scrollbarDragging = false;
                }
            }

            // Mouse click in editor - set cursor position (NOT on scrollbar)
            if (m_input.mousePressed[0] && overEditor && !buffer.scrollbarDragging) {
                int clickLine = (int)((my - editorY + buffer.scrollY) / s.lineHeight);
                clickLine = (std::max)(0, (std::min)(clickLine, (int)buffer.lines.size() - 1));

                // Use actual glyph widths to find column from pixel position
                float clickPixelX = mx - textX + buffer.scrollX;
                int clickCol = PixelXToColumn(buffer.lines[clickLine], clickPixelX, s.fontName, s.fontSize);
                int maxCol = CountCodepoints(buffer.lines[clickLine]);
                clickCol = (std::max)(0, (std::min)(clickCol, maxCol));

                // Clear selection on click without shift
                if (!m_input.shift) {
                    buffer.hasSelection = false;
                }

                // Start potential drag selection
                buffer.textDragging = true;
                buffer.dragStartLine = clickLine;
                buffer.dragStartCol = clickCol;

                buffer.cursorLine = clickLine;
                buffer.cursorCol = clickCol;

                // Shift-click extends selection
                if (m_input.shift) {
                    if (!buffer.hasSelection) {
                        buffer.hasSelection = true;
                        buffer.selStartLine = buffer.cursorLine;
                        buffer.selStartCol = buffer.cursorCol;
                    }
                    buffer.selEndLine = clickLine;
                    buffer.selEndCol = clickCol;
                }

                // Reset blink
                QueryPerformanceCounter(&m_lastBlinkTime);
                m_cursorVisible = true;
            }

            // Mouse drag - extend selection (only if we started dragging in editor)
            if (buffer.textDragging && m_input.mouseDown[0] && !m_input.mousePressed[0]) {
                int dragLine = (int)((my - editorY + buffer.scrollY) / s.lineHeight);
                dragLine = (std::max)(0, (std::min)(dragLine, (int)buffer.lines.size() - 1));

                // Use actual glyph widths to find column from pixel position
                float dragPixelX = mx - textX + buffer.scrollX;
                int dragCol = PixelXToColumn(buffer.lines[dragLine], dragPixelX, s.fontName, s.fontSize);
                int maxDragCol = CountCodepoints(buffer.lines[dragLine]);
                dragCol = (std::max)(0, (std::min)(dragCol, maxDragCol));

                // Only start selection if mouse moved from initial click position
                if (dragLine != buffer.dragStartLine || dragCol != buffer.dragStartCol) {
                    if (!buffer.hasSelection) {
                        buffer.hasSelection = true;
                        buffer.selStartLine = buffer.dragStartLine;
                        buffer.selStartCol = buffer.dragStartCol;
                    }
                    buffer.selEndLine = dragLine;
                    buffer.selEndCol = dragCol;
                }

                buffer.cursorLine = dragLine;
                buffer.cursorCol = dragCol;
            }

            // Release text dragging when mouse is up
            if (!m_input.mouseDown[0]) {
                buffer.textDragging = false;
            }

            // Scroll wheel
            if ((overEditor || overScrollbar) && m_input.scrollDelta != 0) {
                buffer.scrollTargetY -= m_input.scrollDelta * s.lineHeight * 3;
                buffer.scrollTargetY = (std::max)(0.0f, (std::min)(buffer.scrollTargetY, maxScroll));
            }

            // Text input
            for (int i = 0; i < m_input.textInputLen; i++) {
                HandleTextInput(buffer, m_input.textInput[i]);
            }

            // Key handling
            if (m_input.keyPressed[VK_LEFT]) HandleKeyDown(buffer, VK_LEFT);
            if (m_input.keyPressed[VK_RIGHT]) HandleKeyDown(buffer, VK_RIGHT);
            if (m_input.keyPressed[VK_UP]) HandleKeyDown(buffer, VK_UP);
            if (m_input.keyPressed[VK_DOWN]) HandleKeyDown(buffer, VK_DOWN);
            if (m_input.keyPressed[VK_HOME]) HandleKeyDown(buffer, VK_HOME);
            if (m_input.keyPressed[VK_END]) HandleKeyDown(buffer, VK_END);
            if (m_input.keyPressed[VK_RETURN]) HandleKeyDown(buffer, VK_RETURN);
            if (m_input.keyPressed[VK_BACK]) HandleKeyDown(buffer, VK_BACK);
            if (m_input.keyPressed[VK_DELETE]) HandleKeyDown(buffer, VK_DELETE);
            if (m_input.keyPressed[VK_TAB]) HandleKeyDown(buffer, VK_TAB);
            if (m_input.keyPressed['A']) HandleKeyDown(buffer, 'A');
            if (m_input.keyPressed['C']) HandleKeyDown(buffer, 'C');
            if (m_input.keyPressed['X']) HandleKeyDown(buffer, 'X');
            if (m_input.keyPressed['V']) HandleKeyDown(buffer, 'V');
        }

        // Clamp scroll target first
        buffer.scrollTargetY = (std::max)(0.0f, (std::min)(buffer.scrollTargetY, maxScroll));

        // Smooth scroll interpolation
        float scrollDiff = buffer.scrollTargetY - buffer.scrollY;
        if (fabsf(scrollDiff) > 0.5f) {
            buffer.scrollY += scrollDiff * (std::min)(1.0f, SCROLL_SPEED * 0.016f);
        } else {
            buffer.scrollY = buffer.scrollTargetY;  // Snap when close
        }

        // Final clamp of actual scroll position
        buffer.scrollY = (std::max)(0.0f, (std::min)(buffer.scrollY, maxScroll));

        // Auto-scroll to keep cursor visible (only when user typed or navigated)
        if (buffer.needsScrollToCursor) {
            buffer.needsScrollToCursor = false;
            float cursorScreenY = buffer.cursorLine * s.lineHeight - buffer.scrollY;
            if (cursorScreenY < 0) {
                buffer.scrollTargetY = (float)(buffer.cursorLine * s.lineHeight);
            } else if (cursorScreenY + s.lineHeight > editorH) {
                buffer.scrollTargetY = (float)(buffer.cursorLine * s.lineHeight - editorH + s.lineHeight);
            }
        }

        // Queue all editor drawing
        // Capture needed state by value (avoid capturing buffer reference directly in lambda)
        {
            // Capture all skin colors and metrics
            auto edBg = s.editorBg;
            auto lineNumBg = s.editorLineNumberBg;
            auto currentLineBg = s.editorCurrentLine;
            auto selectionBg = s.editorSelection;
            auto lineNumCol = s.editorLineNumbers;
            auto cursorCol = s.editorCursor;
            auto sbBg = s.scrollbarBg;
            auto sbThumb = s.scrollbarThumb;
            auto sbThumbHover = s.scrollbarThumbHover;
            auto sbThumbActive = s.scrollbarThumbActive;
            auto borderCol = s.windowBorder;
            float lineH = s.lineHeight;
            float charW = s.charWidth;
            float fontSz = s.ScaledFontSize(s.fontSize);
            float editorTextH = m_draw->MeasureTextHeight(s.fontName, fontSz);
            float lineNumW = s.lineNumberWidth;
            float sbW = s.scrollbarWidth;
            std::string fontNm = s.fontName;

            // Capture editor geometry
            float eX = editorX, eY = editorY, eW = editorW, eH = editorH;
            float eTopPad = editorTopPad;  // Capture padding for background fill
            float tX = textX, tW = textW;
            float sbX = scrollbarX;
            float cH = contentHeight;
            float mS = maxScroll;
            float thH = thumbHeight;

            // Capture buffer state (copy what we need for rendering)
            float bufScrollY = buffer.scrollY;
            float bufScrollX = buffer.scrollX;
            int bufCursorLine = buffer.cursorLine;
            int bufCursorCol = buffer.cursorCol;
            bool bufHasSel = buffer.hasSelection;
            int bufSelStartLine = buffer.selStartLine;
            int bufSelStartCol = buffer.selStartCol;
            int bufSelEndLine = buffer.selEndLine;
            int bufSelEndCol = buffer.selEndCol;
            bool bufSbDragging = buffer.scrollbarDragging;

            // Copy visible lines and tokens to pre-allocated cache
            int firstLine = (int)(bufScrollY / lineH);
            int lastLine = (int)((bufScrollY + eH) / lineH) + 1;
            firstLine = (std::max)(0, firstLine);
            lastLine = (std::min)(lastLine, (int)buffer.lines.size());
            int visLineCount = (std::min)(lastLine - firstLine, MAX_VISIBLE_LINES);

            for (int i = 0; i < visLineCount; i++) {
                m_visibleLinesCache[i] = buffer.lines[firstLine + i];
                m_visibleTokensCache[i] = buffer.tokenTypes[firstLine + i];
            }
            m_visibleLineCount = visLineCount;
            int firstLineIdx = firstLine;

            // Create local references for lambda capture
            std::string* visibleLines = m_visibleLinesCache;
            std::vector<TokenType>* visibleTokens = m_visibleTokensCache;
            int visibleLinesCnt = visLineCount;

            // Capture cursor visibility and input state
            bool cursorVis = m_cursorVisible && ws.focused;
            float mxCopy = mx, myCopy = my;

            // Token color helper - capture skin colors for each type
            auto luaKeyword = s.luaKeyword;
            auto luaString = s.luaString;
            auto luaNumber = s.luaNumber;
            auto luaComment = s.luaComment;
            auto luaFunction = s.luaFunction;
            auto luaOperator = s.luaOperator;
            auto luaBuiltin = s.luaBuiltin;
            auto editorText = s.editorText;

            QueueDraw([=]() {
                // Draw editor background (including top padding area)
                m_draw->DrawRect(eX, eY - eTopPad, eW + sbW, eH + eTopPad, edBg);
                m_draw->DrawRect(eX, eY - eTopPad, lineNumW, eH + eTopPad, lineNumBg);

                // Push clip rect for editor content area (text will be clipped at boundaries)
                m_draw->PushClipRect(eX, eY, eW, eH);

                float textRightEdge = tX + tW;
                float editorBottomY = eY + eH;

                // Draw current line highlight (GPU clip handles partial visibility)
                float currentLineY = eY + bufCursorLine * lineH - bufScrollY;
                m_draw->DrawRect(tX, currentLineY, tW, lineH, currentLineBg);

                // Helper lambda to count codepoints in a string
                auto countCodepoints = [](const std::string& str) -> int {
                    int count = 0;
                    size_t i = 0;
                    while (i < str.size()) {
                        unsigned char c = (unsigned char)str[i];
                        if (c < 0x80) i += 1;
                        else if ((c & 0xE0) == 0xC0) i += 2;
                        else if ((c & 0xF0) == 0xE0) i += 3;
                        else if ((c & 0xF8) == 0xF0) i += 4;
                        else i += 1;
                        count++;
                    }
                    return count;
                };

                // Helper to measure text width up to a codepoint index
                // Optimized: scans only up to column, switches to accurate measurement on first multi-byte char
                auto measureToColumn = [&](const std::string& str, int col) -> float {
                    if (col <= 0 || str.empty()) return 0.0f;
                    // Scan up to col bytes (ASCII chars) - if we hit multi-byte, switch to accurate mode
                    const char* p = str.c_str();
                    int cpIdx = 0;
                    while (*p && cpIdx < col) {
                        if ((unsigned char)*p >= 0x80) {
                            // Multi-byte char found - use accurate measurement for the whole thing
                            return m_draw->MeasureTextToColumn(str.c_str(), fontNm.c_str(), fontSz, col);
                        }
                        p++;
                        cpIdx++;
                    }
                    // All ASCII up to col - use fast O(1) calculation
                    return (float)col * charW;
                };

                // Draw selection (GPU clip handles edge clipping)
                if (bufHasSel) {
                    int startLine = bufSelStartLine, startCol = bufSelStartCol;
                    int endLine = bufSelEndLine, endCol = bufSelEndCol;
                    if (startLine > endLine || (startLine == endLine && startCol > endCol)) {
                        std::swap(startLine, endLine);
                        std::swap(startCol, endCol);
                    }

                    for (int line = (std::max)(startLine, firstLineIdx); line <= (std::min)(endLine, firstLineIdx + visibleLinesCnt - 1); line++) {
                        float lineY = eY + line * lineH - bufScrollY;
                        // Skip only if completely outside visible area (GPU clips partial)
                        if (lineY + lineH < eY || lineY > editorBottomY) continue;

                        int visIdx = line - firstLineIdx;
                        if (visIdx < 0 || visIdx >= visibleLinesCnt) continue;

                        int colStart = (line == startLine) ? startCol : 0;
                        int lineCodepoints = countCodepoints(visibleLines[visIdx]);
                        int colEnd = (line == endLine) ? endCol : lineCodepoints;

                        // Use actual measured widths for selection
                        float selX = tX + measureToColumn(visibleLines[visIdx], colStart) - bufScrollX;
                        float selEndX = tX + measureToColumn(visibleLines[visIdx], colEnd) - bufScrollX;
                        if (line < endLine) selEndX += charW;  // Extend to end of line

                        float selW = selEndX - selX;
                        // Let GPU clip handle horizontal boundaries
                        if (selW > 0) m_draw->DrawRect(selX, lineY, selW, lineH, selectionBg);
                    }
                }

                // Visible column range (in codepoints)
                int firstVisibleCol = (int)(bufScrollX / charW);
                int lastVisibleCol = firstVisibleCol + (int)(tW / charW) + 2;

                // Helper to get UTF-8 char length from lead byte
                auto utf8CharLen = [](unsigned char c) -> int {
                    if (c < 0x80) return 1;
                    else if ((c & 0xE0) == 0xC0) return 2;
                    else if ((c & 0xF0) == 0xE0) return 3;
                    else if ((c & 0xF8) == 0xF0) return 4;
                    return 1;
                };

                // Draw lines (GPU clip handles partial lines at edges)
                for (int i = 0; i < visibleLinesCnt; i++) {
                    int line = firstLineIdx + i;
                    float lineY = eY + line * lineH - bufScrollY;
                    // Skip only if completely outside (GPU clips partial visibility)
                    if (lineY + lineH < eY || lineY > editorBottomY) continue;
                    float textY = lineY + (lineH - editorTextH) * 0.5f;

                    char lineNum[16];
                    _snprintf_s(lineNum, sizeof(lineNum), "%4d", line + 1);
                    m_draw->DrawText(lineNum, eX + 5, textY, fontNm.c_str(), fontSz, lineNumCol);

                    const std::string& lineText = visibleLines[i];
                    const std::vector<TokenType>& tokens = visibleTokens[i];

                    if (!lineText.empty()) {
                        // Iterate through codepoints, not bytes
                        size_t byteIdx = 0;
                        int cpIdx = 0;  // codepoint index
                        float charX = tX - bufScrollX;

                        while (byteIdx < lineText.size() && cpIdx < lastVisibleCol) {
                            // Skip codepoints before visible range
                            if (cpIdx < firstVisibleCol) {
                                int len = utf8CharLen((unsigned char)lineText[byteIdx]);
                                byteIdx += len;
                                cpIdx++;
                                charX += charW;
                                continue;
                            }

                            // Get token type for this codepoint (tokens are indexed by byte)
                            TokenType currentType = (byteIdx < tokens.size()) ? tokens[byteIdx] : TokenType::Default;
                            size_t segmentStart = byteIdx;
                            int segmentCpStart = cpIdx;

                            // Batch codepoints with the same token type
                            while (byteIdx < lineText.size() && cpIdx < lastVisibleCol) {
                                TokenType type = (byteIdx < tokens.size()) ? tokens[byteIdx] : TokenType::Default;
                                if (type != currentType) break;
                                int len = utf8CharLen((unsigned char)lineText[byteIdx]);
                                byteIdx += len;
                                cpIdx++;
                            }

                            std::string segment = lineText.substr(segmentStart, byteIdx - segmentStart);

                            MinimalD3D11::Color color;
                            switch (currentType) {
                                case TokenType::Keyword:      color = luaKeyword; break;
                                case TokenType::String:       color = luaString; break;
                                case TokenType::Number:       color = luaNumber; break;
                                case TokenType::Comment:      color = luaComment; break;
                                case TokenType::Function:     color = luaFunction; break;
                                case TokenType::Operator:     color = luaOperator; break;
                                case TokenType::Builtin:      color = luaBuiltin; break;
                                case TokenType::Preprocessor: color = MinimalD3D11::Color(155, 112, 184, 255); break;
                                case TokenType::Type:         color = MinimalD3D11::Color(78, 201, 176, 255); break;
                                default:                      color = editorText; break;
                            }

                            if (charX < textRightEdge) {
                                // Use combined draw+measure for efficiency (single glyph iteration)
                                charX += m_draw->DrawTextReturnWidth(segment.c_str(), charX, textY, fontNm.c_str(), fontSz, color);
                            } else {
                                // Off-screen - just measure without drawing
                                charX += m_draw->MeasureText(segment.c_str(), fontNm.c_str(), fontSz);
                            }
                        }
                    }
                }

                // Draw cursor (GPU clip handles partial visibility)
                if (cursorVis) {
                    int visIdx = bufCursorLine - firstLineIdx;
                    float cursorX = tX - bufScrollX;
                    if (visIdx >= 0 && visIdx < visibleLinesCnt) {
                        cursorX += measureToColumn(visibleLines[visIdx], bufCursorCol);
                    } else {
                        cursorX += bufCursorCol * charW;  // Fallback
                    }
                    float cursorYDraw = eY + bufCursorLine * lineH - bufScrollY;
                    // GPU clip handles edge cases
                    m_draw->DrawRect(cursorX, cursorYDraw, 2.0f, lineH, cursorCol);
                }

                // Separator line
                m_draw->DrawLine(eX + lineNumW - 1, eY, eX + lineNumW - 1, eY + eH, 1.0f, borderCol);

                // Pop editor content clip rect
                m_draw->PopClipRect();

                // Draw scrollbar (outside clip area)
                if (cH > eH) {
                    m_draw->DrawRect(sbX, eY, sbW, eH, sbBg);
                    float currentThumbY = (mS > 0) ? eY + (eH - thH) * (bufScrollY / mS) : eY;
                    bool thumbHover = mxCopy >= sbX && mxCopy < sbX + sbW &&
                                     myCopy >= currentThumbY && myCopy < currentThumbY + thH;
                    MinimalD3D11::Color thumbColor = bufSbDragging ? sbThumbActive : (thumbHover ? sbThumbHover : sbThumb);
                    m_draw->DrawRoundedRect(sbX + 2, currentThumbY, sbW - 4, thH, 3.0f, thumbColor);
                }
            });
        }

        return buffer.dirty;
    }

    // ============================================================================
    // WIDGET VISIBILITY HELPER
    // ============================================================================

    inline bool Context::IsWidgetVisible(float y, float height) {
        if (!m_currentWindow) return true;  // No window = always visible
        // Use cached visibility bounds (computed once in BeginWindow)
        // NOTE: With GPU clipping, we allow partial visibility - only skip if COMPLETELY outside
        // This lets the GPU handle edge cases while still optimizing for off-screen widgets
        WindowState& ws = *m_currentWindow;
        float widgetBottom = y + height;
        float widgetTop = y;
        // Skip only if widget is entirely above or below visible area
        return !(widgetBottom < ws.visibleTop || widgetTop > ws.visibleBottom);
    }

    // ============================================================================
    // BUTTON WIDGET
    // ============================================================================

    inline bool Context::Button(const char* label, float width) {
        if (!m_currentWindow) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate position using per-window layout state
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;  // SameLine() already reverts layoutY
        float btnHeight = s.widgetHeight;

        // Check visibility BEFORE measuring text (optimization)
        bool visible = IsWidgetVisible(y, btnHeight);

        // Only measure text and compute precise width if visible
        float btnFontSize = s.ScaledFontSize(s.buttonFontSize);
        float textWidth = 0;
        float btnWidth = width;
        if (visible) {
            textWidth = m_draw->MeasureText(label, "Segoe UI", btnFontSize);
            if (width <= 0) btnWidth = textWidth + s.widgetPadding * 2;
        } else if (width <= 0) {
            // Use estimated width for layout when not visible
            btnWidth = s.widgetPadding * 4;  // Reasonable default for layout
        }

        // Input handling (only if visible - use cached blockedByHigherWindow)
        bool clicked = false;
        if (visible) {
            float mx = m_input.mouseX, my = m_input.mouseY;
            bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
            bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
            bool hovered = inContentArea && !inputBlocked && mx >= x && mx < x + btnWidth && my >= y && my < y + btnHeight;
            bool held = hovered && m_input.mouseDown[0];
            clicked = hovered && m_input.mousePressed[0] && !IsClickConsumed(0);

            // Queue button draw
            MinimalD3D11::Color bgColor = held ? s.buttonBgActive : (hovered ? s.buttonBgHover : s.buttonBg);
            MinimalD3D11::Color borderCol = s.buttonBorder;
            MinimalD3D11::Color textCol = s.buttonText;
            float bx = x, by = y, bw = btnWidth, bh = btnHeight;
            float tx = x + (btnWidth - textWidth) * 0.5f;
            float textH = m_draw->MeasureTextHeight("Segoe UI", btnFontSize);
            float ty = y + (btnHeight - textH) * 0.5f;
            std::string lbl = label;
            float fontSz = btnFontSize;

            QueueDraw([=]() {
                m_draw->DrawRoundedRect(bx, by, bw, bh, 4.0f, bgColor);
                m_draw->DrawRoundedRectOutline(bx, by, bw, bh, 4.0f, 1.0f, borderCol);
                m_draw->DrawText(lbl.c_str(), tx, ty, "Segoe UI", fontSz, textCol);
            });
        }

        // Update layout
        ws.sameLineX = x + btnWidth + s.widgetSpacing;
        ws.lastWidgetHeight = btnHeight;
        ws.layoutY += btnHeight + s.widgetSpacing;
        ws.sameLine = false;

        return clicked;
    }

    // ============================================================================
    // CHECKBOX WIDGET
    // ============================================================================

    inline bool Context::Checkbox(const char* label, bool* value) {
        if (!m_currentWindow || !value) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate position using per-window layout state
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;  // SameLine() already reverts layoutY

        float boxSize = s.checkboxSize;
        float totalHeight = s.widgetHeight;

        // Check visibility BEFORE measuring text (optimization)
        bool visible = IsWidgetVisible(y, totalHeight);

        // Only measure text if visible
        float textWidth = 0;
        float totalWidth = boxSize;
        if (visible) {
            textWidth = m_draw->MeasureText(label, "Segoe UI", s.ScaledFontSize(s.widgetFontSize));
            totalWidth = boxSize + s.widgetSpacing + textWidth;
        } else {
            totalWidth = boxSize + s.widgetSpacing * 2;  // Estimated for layout
        }

        // Center the checkbox box vertically
        float boxY = y + (totalHeight - boxSize) * 0.5f;

        // Input and draw (only if visible - use cached blockedByHigherWindow)
        bool changed = false;
        if (visible) {
            float mx = m_input.mouseX, my = m_input.mouseY;
            bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
            bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
            bool hovered = inContentArea && !inputBlocked && mx >= x && mx < x + totalWidth && my >= y && my < y + totalHeight;
            bool clicked = hovered && m_input.mousePressed[0] && !IsClickConsumed(0);

            // Toggle on click
            if (clicked) {
                *value = !*value;
                changed = true;
            }

            // Queue checkbox draw
            MinimalD3D11::Color boxBg = hovered ? s.checkboxBgHover : s.checkboxBg;
            MinimalD3D11::Color borderCol = s.checkboxBorder;
            MinimalD3D11::Color checkCol = s.checkboxCheck;
            MinimalD3D11::Color textCol = s.checkboxText;
            float bx = x, by = boxY, bs = boxSize;
            float tx = x + boxSize + s.widgetSpacing;
            float widgetFontSz = s.ScaledFontSize(s.widgetFontSize);
            float textH = m_draw->MeasureTextHeight("Segoe UI", widgetFontSz);
            float ty = y + (totalHeight - textH) * 0.5f;
            std::string lbl = label;
            bool checked = *value;

            QueueDraw([=]() {
                m_draw->DrawRoundedRect(bx, by, bs, bs, 3.0f, boxBg);
                m_draw->DrawRoundedRectOutline(bx, by, bs, bs, 3.0f, 1.0f, borderCol);

                if (checked) {
                    float cx = bx + bs * 0.5f;
                    float cy = by + bs * 0.5f;
                    float checkScale = bs * 0.3f;
                    float jointX = cx - checkScale * 0.3f;
                    float jointY = cy + checkScale * 0.7f;
                    m_draw->DrawLine(cx - checkScale, cy, jointX, jointY, 2.0f, checkCol);
                    m_draw->DrawLine(jointX, jointY, cx + checkScale, cy - checkScale * 0.5f, 2.0f, checkCol);
                    // Joint circle to fill gap between the two lines
                    m_draw->DrawCircle(jointX, jointY, 1.0f, checkCol, 8);
                }

                m_draw->DrawText(lbl.c_str(), tx, ty, "Segoe UI", widgetFontSz, textCol);
            });
        }

        // Update layout
        ws.sameLineX = x + totalWidth + s.widgetSpacing;
        ws.lastWidgetHeight = totalHeight;
        ws.layoutY += totalHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    // ============================================================================
    // SWITCH WIDGET (Toggle Slider)
    // ============================================================================

    inline bool Context::Switch(const char* label, bool* value) {
        if (!m_currentWindow || !value) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate position using per-window layout state
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;

        // Switch dimensions (fixed size)
        float switchWidth = 44.0f;
        float switchHeight = 22.0f;
        float thumbRadius = 9.0f;
        float totalHeight = s.widgetHeight;

        // Use full layout width for proper alignment
        float availableWidth = ws.layoutW;
        float totalWidth = availableWidth;

        // Check visibility BEFORE measuring text (optimization)
        bool visible = IsWidgetVisible(y, totalHeight);

        // Center the switch vertically, position on right side
        float switchY = y + (totalHeight - switchHeight) * 0.5f;
        float switchX = x + availableWidth - switchWidth;  // Right-aligned

        // Input and draw (only if visible - use cached blockedByHigherWindow)
        bool changed = false;
        if (visible) {
            float mx = m_input.mouseX, my = m_input.mouseY;
            bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
            bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
            bool hovered = inContentArea && !inputBlocked && mx >= x && mx < x + totalWidth && my >= y && my < y + totalHeight;
            bool clicked = hovered && m_input.mousePressed[0] && !IsClickConsumed(0);

            // Toggle on click
            if (clicked) {
                *value = !*value;
                changed = true;
            }

            // Queue switch draw
            MinimalD3D11::Color trackColor = *value ? s.switchTrackOn : s.switchTrackOff;
            MinimalD3D11::Color thumbColor = hovered ? s.switchThumbHover : s.switchThumb;
            MinimalD3D11::Color borderColor = s.switchBorder;
            MinimalD3D11::Color textColor = s.checkboxText;
            float sx = switchX, sy = switchY, sw = switchWidth, sh = switchHeight;
            float tr = thumbRadius;
            std::string lbl = label;
            bool isOn = *value;
            float textX = x;
            float widgetFontSz = s.ScaledFontSize(s.widgetFontSize);
            float textH = m_draw->MeasureTextHeight("Segoe UI", widgetFontSz);
            float textY = y + (totalHeight - textH) * 0.5f;

            QueueDraw([=]() {
                // Draw label on the left
                m_draw->DrawText(lbl.c_str(), textX, textY, "Segoe UI", widgetFontSz, textColor);

                // Draw track (pill shape) on the right
                float trackRadius = sh * 0.5f;
                m_draw->DrawRoundedRect(sx, sy, sw, sh, trackRadius, trackColor);
                m_draw->DrawRoundedRectOutline(sx, sy, sw, sh, trackRadius, 1.0f, borderColor);

                // Draw thumb
                float thumbX = isOn ? (sx + sw - trackRadius) : (sx + trackRadius);
                float thumbY = sy + sh * 0.5f;
                m_draw->DrawCircle(thumbX, thumbY, tr, thumbColor);
            });
        }

        // Update layout
        ws.sameLineX = x + totalWidth + s.widgetSpacing;
        ws.lastWidgetHeight = totalHeight;
        ws.layoutY += totalHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    // ============================================================================
    // SLIDER WIDGETS
    // ============================================================================

    inline bool Context::SliderFloat(const char* label, float* value, float minVal, float maxVal) {
        if (!m_currentWindow || !value) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate position using per-window layout state
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;  // SameLine() already reverts layoutY

        // Layout: [Label: 100px] [Slider: remaining] [Value: 50px]
        float labelWidth = 100.0f;
        float valueWidth = 50.0f;
        float sliderWidth = ws.layoutW - labelWidth - valueWidth - s.widgetSpacing * 2;
        if (sliderWidth < 50.0f) sliderWidth = 50.0f;

        float sliderX = x + labelWidth + s.widgetSpacing;
        float sliderHeight = s.widgetHeight;
        float trackHeight = 6.0f;
        float trackY = y + (sliderHeight - trackHeight) * 0.5f;

        // Check visibility
        bool visible = IsWidgetVisible(y, sliderHeight);

        // Get/create slider state
        SliderState& state = m_sliderState[label];

        // Input handling (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overSlider = visible && inContentArea && !inputBlocked && mx >= sliderX && mx < sliderX + sliderWidth && my >= y && my < y + sliderHeight;

        // Calculate normalized value
        float range = maxVal - minVal;
        float normalized = (range > 0) ? (*value - minVal) / range : 0;
        normalized = (std::max)(0.0f, (std::min)(normalized, 1.0f));

        float thumbX = sliderX + normalized * (sliderWidth - s.sliderThumbSize);
        float thumbY = y + (sliderHeight - s.sliderThumbSize) * 0.5f;
        bool overThumb = visible && inContentArea && !inputBlocked && mx >= thumbX && mx < thumbX + s.sliderThumbSize &&
                        my >= thumbY && my < thumbY + s.sliderThumbSize;

        bool changed = false;

        // Start dragging (only if click not consumed)
        if (m_input.mousePressed[0] && overSlider && !IsClickConsumed(0)) {
            state.dragging = true;
        }

        // Continue dragging
        if (state.dragging) {
            if (m_input.mouseDown[0]) {
                float newNorm = (mx - sliderX - s.sliderThumbSize * 0.5f) / (sliderWidth - s.sliderThumbSize);
                newNorm = (std::max)(0.0f, (std::min)(newNorm, 1.0f));
                float newValue = minVal + newNorm * range;
                if (newValue != *value) {
                    *value = newValue;
                    changed = true;
                }
            } else {
                state.dragging = false;
            }
        }

        // Queue slider draw (only if visible)
        if (visible) {
            MinimalD3D11::Color trackCol = s.sliderTrack;
            MinimalD3D11::Color fillCol = s.sliderFill;
            MinimalD3D11::Color thumbColor = state.dragging ? s.sliderThumbActive :
                                            (overThumb ? s.sliderThumbHover : s.sliderThumb);
            MinimalD3D11::Color textCol = s.textPrimary;
            MinimalD3D11::Color valCol = s.textSecondary;

            float sx = sliderX, ty = trackY, sw = sliderWidth, th = trackHeight;
            float fw = normalized * sliderWidth;
            float txPos = thumbX + s.sliderThumbSize * 0.5f;
            float tyPos = y + sliderHeight * 0.5f;
            float thumbRad = s.sliderThumbSize * 0.5f;
            float widgetFontSz = s.ScaledFontSize(s.widgetFontSize);
            float sliderTextH = m_draw->MeasureTextHeight("Segoe UI", widgetFontSz);
            float lx = x, textYPos = y + (sliderHeight - sliderTextH) * 0.5f;
            float valX = sliderX + sliderWidth + s.widgetSpacing;
            std::string lbl = label;
            char valueBuf[32];
            _snprintf_s(valueBuf, sizeof(valueBuf), "%.2f", *value);
            std::string valStr = valueBuf;

            QueueDraw([=]() {
                m_draw->DrawRoundedRect(sx, ty, sw, th, th * 0.5f, trackCol);
                if (fw > 0) {
                    m_draw->DrawRoundedRect(sx, ty, fw, th, th * 0.5f, fillCol);
                }
                m_draw->DrawCircle(txPos, tyPos, thumbRad, thumbColor);
                m_draw->DrawText(lbl.c_str(), lx, textYPos, "Segoe UI", widgetFontSz, textCol);
                m_draw->DrawText(valStr.c_str(), valX, textYPos, "Segoe UI", widgetFontSz, valCol);
            });
        }

        // Update layout
        ws.sameLineX = x + labelWidth + sliderWidth + valueWidth + s.widgetSpacing * 3;
        ws.lastWidgetHeight = sliderHeight;

        // Always advance Y (SameLine already reverted it)
        ws.layoutY += sliderHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    inline bool Context::SliderInt(const char* label, int* value, int minVal, int maxVal) {
        if (!value) return false;

        float fVal = (float)*value;
        bool changed = SliderFloat(label, &fVal, (float)minVal, (float)maxVal);
        if (changed) {
            *value = (int)(fVal + 0.5f);  // Round to nearest int
        }
        return changed;
    }

    // ============================================================================
    // PROGRESS BAR WIDGET
    // ============================================================================

    inline void Context::ProgressBar(float fraction, float width, float height, const char* overlay) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate position using per-window layout state
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;  // SameLine() already reverts layoutY

        float barWidth = (width > 0) ? width : ws.layoutW;
        float barHeight = (height > 0) ? height : s.widgetHeight;

        // Check visibility
        bool visible = IsWidgetVisible(y, barHeight);

        // Clamp fraction
        fraction = (std::max)(0.0f, (std::min)(fraction, 1.0f));

        if (visible) {
            MinimalD3D11::Color bgCol = s.progressBg;
            MinimalD3D11::Color borderCol = s.progressBorder;
            MinimalD3D11::Color fillCol = s.progressFill;
            MinimalD3D11::Color textCol = s.textPrimary;
            float bx = x, by = y, bw = barWidth, bh = barHeight;
            float fw = fraction * (barWidth - 4);
            float fontSz = s.ScaledFontSize(s.progressBarFontSize);
            std::string fontNm = s.widgetFontName;

            // Prepare text
            std::string displayText;
            if (overlay) {
                displayText = overlay;
            } else {
                char percentBuf[16];
                _snprintf_s(percentBuf, sizeof(percentBuf), "%.0f%%", fraction * 100);
                displayText = percentBuf;
            }
            float textWidth = m_draw->MeasureText(displayText.c_str(), fontNm.c_str(), fontSz);
            float tx = x + (barWidth - textWidth) * 0.5f;
            float progressTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);
            float ty = y + (barHeight - progressTextH) * 0.5f;

            QueueDraw([=]() {
                m_draw->DrawRoundedRect(bx, by, bw, bh, 4.0f, bgCol);
                m_draw->DrawRoundedRectOutline(bx, by, bw, bh, 4.0f, 1.0f, borderCol);
                if (fw > 0) {
                    m_draw->DrawRoundedRect(bx + 2, by + 2, fw, bh - 4, 3.0f, fillCol);
                }
                m_draw->DrawText(displayText.c_str(), tx, ty, fontNm.c_str(), fontSz, textCol);
            });
        }

        // Update layout
        ws.sameLineX = x + barWidth + s.widgetSpacing;
        ws.lastWidgetHeight = barHeight;

        // Always advance Y (SameLine already reverted it)
        ws.layoutY += barHeight + s.widgetSpacing;
        ws.sameLine = false;
    }

    // ============================================================================
    // LABEL WIDGETS
    // ============================================================================

    inline void Context::Label(const char* text) {
        LabelColored(text, m_skin.textPrimary);
    }

    inline void Context::LabelColored(const char* text, MinimalD3D11::Color color) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate position using per-window layout state
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;  // SameLine() already reverts layoutY

        float fontSz = s.ScaledFontSize(s.widgetFontSize);
        float textHeight = (float)fontSz + 2.0f;

        // Check visibility BEFORE measuring text (optimization)
        bool visible = IsWidgetVisible(y, textHeight);

        // Only measure and draw if visible
        float textWidth = s.widgetPadding;  // Default for layout when not visible
        if (visible) {
            textWidth = m_draw->MeasureText(text, s.widgetFontName, fontSz);
            float tx = x, ty = y;
            std::string txt = text;
            std::string fontNm = s.widgetFontName;
            MinimalD3D11::Color col = color;
            QueueDraw([=]() {
                m_draw->DrawText(txt.c_str(), tx, ty, fontNm.c_str(), fontSz, col);
            });
        }

        // Update layout
        ws.sameLineX = x + textWidth + s.widgetSpacing;
        ws.lastWidgetHeight = textHeight;
        ws.layoutY += textHeight + s.widgetSpacing;
        ws.sameLine = false;
    }

    // ============================================================================
    // SEPARATOR WIDGET
    // ============================================================================

    inline void Context::Separator() {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.layoutX;
        float y = ws.layoutY + s.widgetSpacing * 0.5f;

        // Queue separator draw (only if visible)
        if (IsWidgetVisible(y, 1.0f)) {
            float lx = x, ly = y, lw = ws.layoutW;
            MinimalD3D11::Color col = s.separator;
            QueueDraw([=]() {
                m_draw->DrawLine(lx, ly, lx + lw, ly, 1.0f, col);
            });
        }

        // Update layout
        ws.layoutY += s.widgetSpacing * 2;
        ws.sameLine = false;
        ws.lastWidgetHeight = 1.0f;
    }

    // ============================================================================
    // SPACING WIDGET
    // ============================================================================

    inline void Context::Spacing(float height) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        float h = (height > 0) ? height : m_skin.widgetSpacing;
        ws.layoutY += h;
        ws.sameLine = false;
        ws.lastWidgetHeight = h;
    }

    // ============================================================================
    // SAME LINE
    // ============================================================================

    inline void Context::SameLine(float spacing) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;

        // Only revert Y if not already in same-line mode
        if (!ws.sameLine) {
            ws.layoutY -= ws.lastWidgetHeight + m_skin.widgetSpacing;
        }
        ws.sameLine = true;
        if (spacing > 0) {
            ws.sameLineX += spacing;
        }
    }

    // ============================================================================
    // PANEL/GROUP WIDGET
    // ============================================================================

    inline bool Context::BeginPanel(const char* title, bool* expanded) {
        if (!m_currentWindow) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Get/create expansion state
        bool* isExpanded = expanded;
        if (!isExpanded) {
            auto it = m_panelExpanded.find(title);
            if (it == m_panelExpanded.end()) {
                m_panelExpanded[title] = true;
            }
            isExpanded = &m_panelExpanded[title];
        }

        float x = ws.layoutX;
        float y = ws.layoutY;
        float headerHeight = s.widgetHeight;

        // Check visibility
        bool visible = IsWidgetVisible(y, headerHeight);

        // Input handling for header (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool hovered = visible && inContentArea && !inputBlocked && mx >= x && mx < x + ws.layoutW && my >= y && my < y + headerHeight;
        bool clicked = hovered && m_input.mousePressed[0] && !IsClickConsumed(0);

        if (clicked) {
            *isExpanded = !*isExpanded;
        }

        if (visible) {
            MinimalD3D11::Color headerBg = hovered ? s.panelHeader : s.panelBg;
            MinimalD3D11::Color borderCol = s.panelBorder;
            MinimalD3D11::Color textCol = s.textPrimary;
            float px = x, py = y, pw = ws.layoutW, ph = headerHeight;
            float triX = x + s.widgetPadding;
            float triY = y + headerHeight * 0.5f;
            float triSize = 6.0f;
            bool exp = *isExpanded;
            std::string titleStr = title;
            float textX = x + s.widgetPadding * 2 + triSize;
            float widgetFontSz = s.ScaledFontSize(s.widgetFontSize);
            float panelTextH = m_draw->MeasureTextHeight("Segoe UI", widgetFontSz);
            float textY = y + (headerHeight - panelTextH) * 0.5f;

            QueueDraw([=]() {
                m_draw->DrawRoundedRect(px, py, pw, ph, 4.0f, headerBg);
                m_draw->DrawRoundedRectOutline(px, py, pw, ph, 4.0f, 1.0f, borderCol);

                if (exp) {
                    m_draw->DrawLine(triX, triY - triSize * 0.3f, triX + triSize, triY - triSize * 0.3f, 2.0f, textCol);
                    m_draw->DrawLine(triX, triY - triSize * 0.3f, triX + triSize * 0.5f, triY + triSize * 0.5f, 2.0f, textCol);
                    m_draw->DrawLine(triX + triSize, triY - triSize * 0.3f, triX + triSize * 0.5f, triY + triSize * 0.5f, 2.0f, textCol);
                } else {
                    m_draw->DrawLine(triX, triY - triSize * 0.5f, triX, triY + triSize * 0.5f, 2.0f, textCol);
                    m_draw->DrawLine(triX, triY - triSize * 0.5f, triX + triSize * 0.7f, triY, 2.0f, textCol);
                    m_draw->DrawLine(triX, triY + triSize * 0.5f, triX + triSize * 0.7f, triY, 2.0f, textCol);
                }

                m_draw->DrawText(titleStr.c_str(), textX, textY, "Segoe UI", widgetFontSz, textCol);
            });
        }

        // Update layout
        ws.layoutY += headerHeight + s.widgetSpacing;

        if (*isExpanded) {
            // Indent content
            ws.layoutX += s.widgetPadding;
            ws.layoutW -= s.widgetPadding * 2;
        }

        ws.sameLine = false;
        ws.lastWidgetHeight = headerHeight;

        return *isExpanded;
    }

    inline void Context::EndPanel() {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Restore indent
        ws.layoutX -= s.widgetPadding;
        ws.layoutW += s.widgetPadding * 2;

        // Add some spacing after panel
        ws.layoutY += s.widgetSpacing;
    }

    // ============================================================================
    // COMBOBOX WIDGET
    // ============================================================================

    inline bool Context::ComboBox(const char* label, int* selectedIndex, const char* const* items, int itemCount) {
        if (!m_currentWindow || !selectedIndex || !items || itemCount <= 0) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;

        // Layout: [Label: 100px] [ComboBox: remaining]
        float labelWidth = 100.0f;
        float comboWidth = ws.layoutW - labelWidth - s.widgetSpacing;
        if (comboWidth < 80.0f) comboWidth = 80.0f;

        float comboX = x + labelWidth + s.widgetSpacing;
        float comboHeight = s.widgetHeight;

        bool visible = IsWidgetVisible(y, comboHeight);

        // Get combo state
        std::string comboId = label;
        bool& isOpen = m_comboOpen[comboId];

        // Input handling (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overCombo = visible && inContentArea && !inputBlocked && mx >= comboX && mx < comboX + comboWidth && my >= y && my < y + comboHeight;

        // Check if mouse is over the dropdown area (for blocking and item selection)
        float dropdownHeight = itemCount * comboHeight;
        bool overDropdown = mx >= comboX && mx < comboX + comboWidth &&
                           my >= y + comboHeight && my < y + comboHeight + dropdownHeight;

        bool changed = false;

        // Handle dropdown item selection FIRST (before toggle) - this is important for click consumption
        if (isOpen && m_input.mousePressed[0] && overDropdown && !IsClickConsumed(0)) {
            for (int i = 0; i < itemCount; i++) {
                float itemY = y + comboHeight + i * comboHeight;
                bool overItem = mx >= comboX && mx < comboX + comboWidth &&
                               my >= itemY && my < itemY + comboHeight;
                if (overItem) {
                    if (*selectedIndex != i) {
                        *selectedIndex = i;
                        changed = true;
                    }
                    isOpen = false;
                    ConsumeClick(0);  // CONSUME the click so widgets below don't process it
                    break;
                }
            }
        }

        // Toggle dropdown on click (only if not already consumed by dropdown selection)
        if (m_input.mousePressed[0] && overCombo && !IsClickConsumed(0)) {
            isOpen = !isOpen;
            ConsumeClick(0);  // Consume click when toggling
        }

        // Close if clicked outside (check dropdown area too)
        if (m_input.mousePressed[0] && !overCombo && isOpen && !IsClickConsumed(0)) {
            if (!overDropdown) {
                isOpen = false;
                // Don't consume - let the click go to whatever is underneath
            }
        }

        // Queue draws for the main combo button
        if (visible) {
            MinimalD3D11::Color bgCol = overCombo ? s.comboBgHover : s.comboBg;
            MinimalD3D11::Color borderCol = s.comboBorder;
            MinimalD3D11::Color textCol = s.textPrimary;
            MinimalD3D11::Color arrowCol = s.textSecondary;

            float cx = comboX, cy = y, cw = comboWidth, ch = comboHeight;
            float widgetFontSz = s.ScaledFontSize(s.widgetFontSize);
            float comboTextH = m_draw->MeasureTextHeight("Segoe UI", widgetFontSz);
            float lx = x, ty = y + (comboHeight - comboTextH) * 0.5f;
            std::string lbl = label;
            std::string selectedText = (*selectedIndex >= 0 && *selectedIndex < itemCount) ? items[*selectedIndex] : "";

            QueueDraw([=]() {
                // Draw label
                m_draw->DrawText(lbl.c_str(), lx, ty, "Segoe UI", widgetFontSz, textCol);

                // Draw combo box
                m_draw->DrawRoundedRect(cx, cy, cw, ch, 4.0f, bgCol);
                m_draw->DrawRoundedRectOutline(cx, cy, cw, ch, 4.0f, 1.0f, borderCol);

                // Draw selected text
                m_draw->DrawText(selectedText.c_str(), cx + 8, ty, "Segoe UI", widgetFontSz, textCol);

                // Draw dropdown arrow
                float arrowX = cx + cw - 16;
                float arrowY = cy + ch * 0.5f;
                m_draw->DrawLine(arrowX - 4, arrowY - 2, arrowX, arrowY + 3, 2.0f, arrowCol);
                m_draw->DrawLine(arrowX, arrowY + 3, arrowX + 4, arrowY - 2, 2.0f, arrowCol);
            });
        }

        // Queue dropdown as overlay (draws on top of everything)
        if (isOpen && visible) {
            float cx = comboX, cy = y, cw = comboWidth, ch = comboHeight;
            float dropdownHeight = itemCount * comboHeight;

            // Register overlay region to block input on widgets underneath
            RegisterOverlayRegion(cx, cy + ch, cw, dropdownHeight);

            MinimalD3D11::Color dropBg = s.comboDropdownBg;
            MinimalD3D11::Color borderCol = s.comboBorder;
            MinimalD3D11::Color textCol = s.textPrimary;
            MinimalD3D11::Color hoverCol = s.comboItemHover;
            MinimalD3D11::Color selCol = s.comboItemSelected;
            int selIdx = *selectedIndex;
            float mouseX = mx, mouseY = my;
            float dropFontSz = s.ScaledFontSize(s.widgetFontSize);

            // Capture dropdown items
            std::vector<std::string> itemsCopy;
            for (int i = 0; i < itemCount; i++) {
                itemsCopy.push_back(items[i]);
            }

            QueueOverlayDraw([=]() {
                float dropY = cy + ch;
                float totalDropH = (float)itemsCopy.size() * ch;

                // Draw dropdown background with shadow
                m_draw->DrawRect(cx + 2, dropY + 2, cw, totalDropH, MinimalD3D11::Color(0, 0, 0, 80));
                m_draw->DrawRect(cx, dropY, cw, totalDropH, dropBg);
                m_draw->DrawRectOutline(cx, dropY, cw, totalDropH, 1.0f, borderCol);

                // Draw items
                for (int i = 0; i < (int)itemsCopy.size(); i++) {
                    float itemY = dropY + i * ch;

                    // Check hover
                    bool hovered = mouseX >= cx && mouseX < cx + cw &&
                                   mouseY >= itemY && mouseY < itemY + ch;

                    MinimalD3D11::Color itemBg = (i == selIdx) ? selCol : (hovered ? hoverCol : dropBg);
                    if (i == selIdx || hovered) {
                        m_draw->DrawRect(cx + 1, itemY, cw - 2, ch, itemBg);
                    }
                    m_draw->DrawText(itemsCopy[i].c_str(), cx + 8, itemY + (ch - dropFontSz) * 0.5f, "Segoe UI", dropFontSz, textCol);
                }
            });
        }

        // Update layout - dropdown does NOT push layout anymore
        float totalHeight = comboHeight;

        ws.sameLineX = comboX + comboWidth + s.widgetSpacing;
        ws.lastWidgetHeight = totalHeight;
        ws.layoutY += totalHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    // ============================================================================
    // COLOR PICKER WIDGET - Simple RGB sliders with color preview
    // ============================================================================

    inline bool Context::ColorPicker(const char* label, float* r, float* g, float* b, float* a) {
        if (!m_currentWindow || !r || !g || !b) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;

        float labelWidth = 100.0f;
        float previewSize = s.widgetHeight;
        float pickerX = x + labelWidth + s.widgetSpacing;
        float sliderW = ws.layoutW - labelWidth - previewSize - s.widgetSpacing * 3;
        if (sliderW < 100.0f) sliderW = 100.0f;

        bool visible = IsWidgetVisible(y, previewSize);

        std::string pickerId = label;
        bool& isOpen = m_colorPickerOpen[pickerId];

        // Input handling (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overPreview = visible && inContentArea && !inputBlocked && mx >= pickerX && mx < pickerX + previewSize && my >= y && my < y + previewSize;

        // Toggle picker on preview click
        if (m_input.mousePressed[0] && overPreview && !IsClickConsumed(0)) {
            isOpen = !isOpen;
        }

        bool changed = false;

        // RGB sliders when expanded
        float sliderH = s.widgetHeight - 4;
        float sliderSpacing = 4.0f;
        float sliderStartX = pickerX + previewSize + s.widgetSpacing;

        if (isOpen) {
            // Red slider
            float rSliderY = y;
            bool overRSlider = !inputBlocked && mx >= sliderStartX && mx < sliderStartX + sliderW &&
                               my >= rSliderY && my < rSliderY + sliderH;

            // Green slider
            float gSliderY = y + sliderH + sliderSpacing;
            bool overGSlider = !inputBlocked && mx >= sliderStartX && mx < sliderStartX + sliderW &&
                               my >= gSliderY && my < gSliderY + sliderH;

            // Blue slider
            float bSliderY = y + (sliderH + sliderSpacing) * 2;
            bool overBSlider = !inputBlocked && mx >= sliderStartX && mx < sliderStartX + sliderW &&
                               my >= bSliderY && my < bSliderY + sliderH;

            // Slider interaction
            static std::string activeColorSlider;
            static int activeColorChannel = -1; // 0=R, 1=G, 2=B

            if (m_input.mousePressed[0] && !IsClickConsumed(0)) {
                if (overRSlider) { activeColorSlider = pickerId; activeColorChannel = 0; }
                else if (overGSlider) { activeColorSlider = pickerId; activeColorChannel = 1; }
                else if (overBSlider) { activeColorSlider = pickerId; activeColorChannel = 2; }
            }
            if (!m_input.mouseDown[0]) {
                activeColorSlider.clear();
                activeColorChannel = -1;
            }

            if (activeColorSlider == pickerId && activeColorChannel >= 0) {
                float t = (mx - sliderStartX) / sliderW;
                t = (std::max)(0.0f, (std::min)(1.0f, t));
                switch (activeColorChannel) {
                    case 0: *r = t; break;
                    case 1: *g = t; break;
                    case 2: *b = t; break;
                }
                changed = true;
            }
        }

        // Queue draws
        if (visible) {
            MinimalD3D11::Color textCol = s.textPrimary;
            MinimalD3D11::Color borderCol = s.colorPickerBorder;
            MinimalD3D11::Color bgCol = s.colorPickerBg;
            uint8_t pr = (uint8_t)(*r * 255), pg = (uint8_t)(*g * 255), pb = (uint8_t)(*b * 255);
            uint8_t pa = a ? (uint8_t)(*a * 255) : 255;
            MinimalD3D11::Color previewCol(pr, pg, pb, pa);

            float px = pickerX, py = y, ps = previewSize;
            float widgetFontSz = s.ScaledFontSize(s.widgetFontSize);
            float smallFontSz = s.ScaledFontSize(14);  // For RGB labels
            float colorTextH = m_draw->MeasureTextHeight("Segoe UI", widgetFontSz);
            float lx = x, ty = y + (previewSize - colorTextH) * 0.5f;
            std::string lbl = label;
            bool openCopy = isOpen;
            float rCopy = *r, gCopy = *g, bCopy = *b;
            float sx = sliderStartX, sw = sliderW, sh = sliderH;

            QueueDraw([=]() {
                // Draw label
                m_draw->DrawText(lbl.c_str(), lx, ty, "Segoe UI", widgetFontSz, textCol);

                // Draw color preview (always visible)
                m_draw->DrawRoundedRect(px, py, ps, ps, 4.0f, previewCol);
                m_draw->DrawRoundedRectOutline(px, py, ps, ps, 4.0f, 1.0f, borderCol);

                if (openCopy) {
                    float sliderSpacing = 4.0f;

                    // Red slider
                    float rSliderY = py;
                    m_draw->DrawRoundedRect(sx, rSliderY, sw, sh, 3.0f, bgCol);
                    // Red gradient (black to red)
                    m_draw->DrawRectGradientH(sx + 2, rSliderY + 2, sw - 4, sh - 4,
                                             MinimalD3D11::Color(0, 0, 0, 255),
                                             MinimalD3D11::Color(255, 0, 0, 255));
                    // Red thumb
                    float rThumbX = sx + rCopy * sw;
                    m_draw->DrawCircle(rThumbX, rSliderY + sh * 0.5f, sh * 0.4f, MinimalD3D11::Color(255, 255, 255, 255));
                    m_draw->DrawCircleOutline(rThumbX, rSliderY + sh * 0.5f, sh * 0.4f, 1.0f, borderCol);
                    // R label
                    char rText[16]; _snprintf_s(rText, sizeof(rText), "R: %d", (int)(rCopy * 255));
                    m_draw->DrawText(rText, sx + sw + 8, rSliderY + (sh - smallFontSz) * 0.5f, "Segoe UI", smallFontSz, MinimalD3D11::Color(255, 100, 100, 255));

                    // Green slider
                    float gSliderY = py + sh + sliderSpacing;
                    m_draw->DrawRoundedRect(sx, gSliderY, sw, sh, 3.0f, bgCol);
                    m_draw->DrawRectGradientH(sx + 2, gSliderY + 2, sw - 4, sh - 4,
                                             MinimalD3D11::Color(0, 0, 0, 255),
                                             MinimalD3D11::Color(0, 255, 0, 255));
                    float gThumbX = sx + gCopy * sw;
                    m_draw->DrawCircle(gThumbX, gSliderY + sh * 0.5f, sh * 0.4f, MinimalD3D11::Color(255, 255, 255, 255));
                    m_draw->DrawCircleOutline(gThumbX, gSliderY + sh * 0.5f, sh * 0.4f, 1.0f, borderCol);
                    char gText[16]; _snprintf_s(gText, sizeof(gText), "G: %d", (int)(gCopy * 255));
                    m_draw->DrawText(gText, sx + sw + 8, gSliderY + (sh - smallFontSz) * 0.5f, "Segoe UI", smallFontSz, MinimalD3D11::Color(100, 255, 100, 255));

                    // Blue slider
                    float bSliderY = py + (sh + sliderSpacing) * 2;
                    m_draw->DrawRoundedRect(sx, bSliderY, sw, sh, 3.0f, bgCol);
                    m_draw->DrawRectGradientH(sx + 2, bSliderY + 2, sw - 4, sh - 4,
                                             MinimalD3D11::Color(0, 0, 0, 255),
                                             MinimalD3D11::Color(0, 0, 255, 255));
                    float bThumbX = sx + bCopy * sw;
                    m_draw->DrawCircle(bThumbX, bSliderY + sh * 0.5f, sh * 0.4f, MinimalD3D11::Color(255, 255, 255, 255));
                    m_draw->DrawCircleOutline(bThumbX, bSliderY + sh * 0.5f, sh * 0.4f, 1.0f, borderCol);
                    char bText[16]; _snprintf_s(bText, sizeof(bText), "B: %d", (int)(bCopy * 255));
                    m_draw->DrawText(bText, sx + sw + 8, bSliderY + (sh - smallFontSz) * 0.5f, "Segoe UI", smallFontSz, MinimalD3D11::Color(100, 100, 255, 255));
                }
            });
        }

        // Update layout
        float totalHeight = previewSize;
        if (isOpen) {
            totalHeight = (sliderH + 4.0f) * 3 - 4.0f;  // 3 sliders with spacing
        }

        ws.sameLineX = pickerX + previewSize + s.widgetSpacing;
        ws.lastWidgetHeight = totalHeight;
        ws.layoutY += totalHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    inline bool Context::ColorPickerU8(const char* label, uint8_t* r, uint8_t* g, uint8_t* b, uint8_t* a) {
        float rf = *r / 255.0f, gf = *g / 255.0f, bf = *b / 255.0f;
        float af = a ? (*a / 255.0f) : 1.0f;
        bool changed = ColorPicker(label, &rf, &gf, &bf, a ? &af : nullptr);
        if (changed) {
            // Clamp and round properly to avoid overflow/underflow
            auto toU8 = [](float f) -> uint8_t {
                int v = (int)(f * 255.0f + 0.5f);
                return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v));
            };
            *r = toU8(rf); *g = toU8(gf); *b = toU8(bf);
            if (a) *a = toU8(af);
        }
        return changed;
    }

    // ============================================================================
    // KEYBIND WIDGET
    // ============================================================================

    inline bool Context::KeyBind(const char* label, int* keyCode) {
        if (!m_currentWindow || !keyCode) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;

        float labelWidth = 100.0f;
        float bindWidth = 80.0f;
        float bindX = x + labelWidth + s.widgetSpacing;
        float bindHeight = s.widgetHeight;

        bool visible = IsWidgetVisible(y, bindHeight);

        std::string bindId = label;
        bool isListening = (m_activeKeyBind == bindId);

        // Input handling (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overBind = visible && inContentArea && !inputBlocked && mx >= bindX && mx < bindX + bindWidth && my >= y && my < y + bindHeight;

        bool changed = false;

        // Start listening on left click (only on the bind box, and not already listening)
        if (m_input.mousePressed[0] && overBind && !isListening && !IsClickConsumed(0)) {
            m_activeKeyBind = bindId;
        }

        // Capture input while listening
        if (isListening) {
            // Check for mouse button input first
            if (m_input.mousePressed[1]) {  // Right mouse button
                *keyCode = VK_RBUTTON;
                m_activeKeyBind.clear();
                changed = true;
            } else if (m_input.mousePressed[2]) {  // Middle mouse button
                *keyCode = VK_MBUTTON;
                m_activeKeyBind.clear();
                changed = true;
            } else if (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) {  // Mouse button 4
                *keyCode = VK_XBUTTON1;
                m_activeKeyBind.clear();
                changed = true;
            } else if (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) {  // Mouse button 5
                *keyCode = VK_XBUTTON2;
                m_activeKeyBind.clear();
                changed = true;
            } else if (m_input.mousePressed[0] && !overBind) {
                // Left click outside cancels listening
                m_activeKeyBind.clear();
            } else if (m_input.mousePressed[0] && overBind) {
                // Left click on bind box = bind to left mouse button
                *keyCode = VK_LBUTTON;
                m_activeKeyBind.clear();
                changed = true;
            } else {
                // Check for keyboard input
                for (int k = 1; k < 256; k++) {
                    // Skip mouse virtual keys (handled above)
                    if (k == VK_LBUTTON || k == VK_RBUTTON || k == VK_MBUTTON ||
                        k == VK_XBUTTON1 || k == VK_XBUTTON2) continue;

                    if (m_input.keyPressed[k] && k != VK_ESCAPE) {
                        *keyCode = k;
                        m_activeKeyBind.clear();
                        changed = true;
                        break;
                    }
                }
                // Cancel with escape
                if (m_input.keyPressed[VK_ESCAPE]) {
                    m_activeKeyBind.clear();
                }
            }
        }

        // Queue draws
        if (visible) {
            MinimalD3D11::Color bgCol = isListening ? s.keyBindBgActive : (overBind ? s.keyBindBgHover : s.keyBindBg);
            MinimalD3D11::Color borderCol = s.keyBindBorder;
            MinimalD3D11::Color textCol = isListening ? MinimalD3D11::Color(255, 255, 255, 255) : s.textPrimary;

            float bx = bindX, by = y, bw = bindWidth, bh = bindHeight;
            float fontSz = s.ScaledFontSize(s.keyBindFontSize);
            std::string fontNm = s.widgetFontName;
            float keyBindTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);
            float lx = x, ty = y + (bindHeight - keyBindTextH) * 0.5f;
            std::string lbl = label;
            bool listening = isListening;
            int kc = *keyCode;
            float labelFontSz = s.ScaledFontSize(s.widgetFontSize);

            QueueDraw([=]() {
                // Draw label
                m_draw->DrawText(lbl.c_str(), lx, ty, fontNm.c_str(), labelFontSz, textCol);

                // Draw bind box
                m_draw->DrawRoundedRect(bx, by, bw, bh, 4.0f, bgCol);
                m_draw->DrawRoundedRectOutline(bx, by, bw, bh, 4.0f, 1.0f, borderCol);

                // Draw key name or "Press key..."
                const char* keyName = "None";
                char keyBuf[32] = {0};

                if (listening) {
                    keyName = "...";
                } else if (kc > 0) {
                    // Convert virtual key to string
                    UINT scanCode = MapVirtualKey(kc, MAPVK_VK_TO_VSC);
                    GetKeyNameTextA(scanCode << 16, keyBuf, sizeof(keyBuf));
                    if (keyBuf[0]) keyName = keyBuf;
                    else {
                        // Fallback for special keys
                        switch (kc) {
                            case VK_LBUTTON: keyName = "LMB"; break;
                            case VK_RBUTTON: keyName = "RMB"; break;
                            case VK_MBUTTON: keyName = "MMB"; break;
                            case VK_XBUTTON1: keyName = "MB4"; break;
                            case VK_XBUTTON2: keyName = "MB5"; break;
                            default: _snprintf_s(keyBuf, sizeof(keyBuf), "0x%02X", kc); keyName = keyBuf; break;
                        }
                    }
                }

                float tw = m_draw->MeasureText(keyName, fontNm.c_str(), fontSz);
                m_draw->DrawText(keyName, bx + (bw - tw) * 0.5f, ty, fontNm.c_str(), fontSz, textCol);
            });
        }

        // Update layout
        ws.sameLineX = bindX + bindWidth + s.widgetSpacing;
        ws.lastWidgetHeight = bindHeight;
        ws.layoutY += bindHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    // ============================================================================
    // FILE PICKER WIDGET
    // ============================================================================

    // Thread function for file dialog (must be static/global)
    inline DWORD WINAPI FilePickerThreadProc(LPVOID lpParam) {
        auto* state = reinterpret_cast<Context::FilePickerState*>(lpParam);

        OPENFILENAMEA ofn;
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = state->hwnd;
        ofn.lpstrFile = state->path;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = state->filter[0] ? state->filter : "All Files\0*.*\0";
        ofn.nFilterIndex = 1;

        BOOL result;
        if (state->save) {
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
            result = GetSaveFileNameA(&ofn);
        } else {
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
            result = GetOpenFileNameA(&ofn);
        }

        InterlockedExchange(&state->result, result ? 1 : 0);
        InterlockedExchange(&state->busy, 0);
        return 0;
    }

    inline bool Context::FilePicker(const char* label, char* pathBuffer, int bufferSize, const char* filter, bool save) {
        if (!m_currentWindow || !pathBuffer || bufferSize < MAX_PATH) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;
        float widgetHeight = s.widgetHeight;

        // Layout: [Label] [Path display] [Browse button]
        float labelWidth = m_draw->MeasureText(label, s.widgetFontName, s.ScaledFontSize(s.widgetFontSize)) + s.widgetSpacing;
        float browseWidth = 70.0f;
        float pathWidth = ws.layoutW - labelWidth - browseWidth - s.widgetSpacing;
        if (pathWidth < 100.0f) pathWidth = 100.0f;

        bool visible = IsWidgetVisible(y, widgetHeight);

        // Check if file picker dialog is currently open (blocks all input)
        bool dialogBusy = (InterlockedCompareExchange(&m_filePickerState.busy, 0, 0) == 1);

        // Input handling for browse button (use cached blockedByHigherWindow)
        float browseX = x + labelWidth + pathWidth + s.widgetSpacing;
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow || dialogBusy;
        bool hovered = visible && inContentArea && !inputBlocked &&
                       mx >= browseX && mx < browseX + browseWidth &&
                       my >= y && my < y + widgetHeight;
        bool clicked = hovered && m_input.mousePressed[0] && !IsClickConsumed(0);

        bool changed = false;

        // Check if dialog just finished
        if (!dialogBusy && m_filePickerState.thread != NULL) {
            // Thread finished, check result
            WaitForSingleObject(m_filePickerState.thread, 0);
            CloseHandle(m_filePickerState.thread);
            m_filePickerState.thread = NULL;

            if (InterlockedCompareExchange(&m_filePickerState.result, 0, 0) == 1) {
                lstrcpynA(pathBuffer, m_filePickerState.path, bufferSize);
                changed = true;
            }
            m_filePickerState.result = 0;
        }

        // Open file dialog on click (spawn thread)
        if (clicked && !dialogBusy) {
            // Setup state for thread
            lstrcpynA(m_filePickerState.path, pathBuffer, MAX_PATH);
            if (filter) {
                // Copy filter including embedded nulls (up to 256 bytes)
                ZeroMemory(m_filePickerState.filter, sizeof(m_filePickerState.filter));
                const char* src = filter;
                char* dst = m_filePickerState.filter;
                int remaining = sizeof(m_filePickerState.filter) - 2;
                while (remaining > 0) {
                    *dst++ = *src;
                    remaining--;
                    if (*src == '\0') {
                        // Check for double-null terminator
                        if (*(src + 1) == '\0') {
                            *dst = '\0';
                            break;
                        }
                    }
                    src++;
                }
            } else {
                m_filePickerState.filter[0] = '\0';
            }
            m_filePickerState.hwnd = m_hwnd;
            m_filePickerState.save = save;
            m_filePickerState.result = 0;

            // Mark as busy and spawn thread
            InterlockedExchange(&m_filePickerState.busy, 1);
            m_filePickerState.thread = CreateThread(NULL, 0, FilePickerThreadProc, &m_filePickerState, 0, NULL);
        }

        // Draw widget
        if (visible) {
            auto textCol = s.textPrimary;
            auto pathBg = s.comboBg;
            auto pathBorder = s.comboBorder;
            auto btnBg = dialogBusy ? s.buttonBgActive : (hovered ? s.buttonBgHover : s.buttonBg);
            auto btnBorder = s.buttonBorder;
            auto btnText = s.buttonText;

            float lx = x, ly = y;
            float px = x + labelWidth, py = y;
            float pw = pathWidth, ph = widgetHeight;
            float bx = browseX, by = y, bw = browseWidth, bh = widgetHeight;
            std::string lbl = label;
            std::string fontNm = s.widgetFontName;
            float fontSz = s.ScaledFontSize(s.widgetFontSize);
            float fileTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);
            bool busy = dialogBusy;

            // Get filename only for display
            char displayPath[MAX_PATH];
            const char* filename = pathBuffer;
            for (const char* p = pathBuffer; *p; p++) {
                if (*p == '\\' || *p == '/') filename = p + 1;
            }
            lstrcpynA(displayPath, filename, MAX_PATH);
            if (displayPath[0] == '\0') lstrcpynA(displayPath, "(none)", MAX_PATH);

            std::string pathStr = displayPath;

            QueueDraw([=]() {
                // Label
                float textY = ly + (ph - fileTextH) * 0.5f;
                m_draw->DrawText(lbl.c_str(), lx, textY, fontNm.c_str(), fontSz, textCol);

                // Path display box
                m_draw->DrawRoundedRect(px, py, pw, ph, 4.0f, pathBg);
                m_draw->DrawRoundedRectOutline(px, py, pw, ph, 4.0f, 1.0f, pathBorder);
                m_draw->DrawText(pathStr.c_str(), px + 8, textY, fontNm.c_str(), fontSz, textCol);

                // Browse button
                m_draw->DrawRoundedRect(bx, by, bw, bh, 4.0f, btnBg);
                m_draw->DrawRoundedRectOutline(bx, by, bw, bh, 4.0f, 1.0f, btnBorder);
                const char* btnLabel = busy ? "..." : "Browse";
                float btnTextW = m_draw->MeasureText(btnLabel, fontNm.c_str(), fontSz);
                m_draw->DrawText(btnLabel, bx + (bw - btnTextW) * 0.5f, textY, fontNm.c_str(), fontSz, btnText);
            });
        }

        // Update layout
        float totalWidth = labelWidth + pathWidth + s.widgetSpacing + browseWidth;
        ws.sameLineX = x + totalWidth + s.widgetSpacing;
        ws.lastWidgetHeight = widgetHeight;
        ws.layoutY += widgetHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    // Check if file picker is blocking input (used by IsInputBlocked)
    inline bool Context::IsFilePickerBusy() const {
        return InterlockedCompareExchange(const_cast<volatile LONG*>(&m_filePickerState.busy), 0, 0) == 1;
    }

    // ============================================================================
    // PROCESS PICKER WIDGET
    // ============================================================================

    inline bool Context::ProcessPicker(const char* label, DWORD* selectedPid, char* processNameBuffer, int nameBufferSize) {
        if (!m_currentWindow || !selectedPid) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;
        float widgetHeight = s.widgetHeight;

        // Layout similar to ComboBox
        float labelWidth = 100.0f;
        float comboWidth = ws.layoutW - labelWidth - s.widgetSpacing;
        if (comboWidth < 150.0f) comboWidth = 150.0f;
        float comboX = x + labelWidth;

        bool visible = IsWidgetVisible(y, widgetHeight);

        std::string pickerId = label;
        bool& isOpen = m_processPickerOpen[pickerId];
        float& scrollOffset = m_processPickerScroll[pickerId];

        // Refresh process list every 2 seconds when dropdown is open, or on first open
        DWORD now = GetTickCount();
        if (isOpen && (m_processListCache.empty() || now - m_processListCacheTime > 2000)) {
            m_processListCache.clear();

            HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snapshot != INVALID_HANDLE_VALUE) {
                PROCESSENTRY32W pe;
                pe.dwSize = sizeof(pe);

                if (Process32FirstW(snapshot, &pe)) {
                    do {
                        ProcessInfo info;
                        info.pid = pe.th32ProcessID;
                        // Convert wide to ANSI
                        WideCharToMultiByte(CP_ACP, 0, pe.szExeFile, -1, info.name, MAX_PATH, NULL, NULL);
                        m_processListCache.push_back(info);
                    } while (Process32NextW(snapshot, &pe));
                }
                CloseHandle(snapshot);
            }
            m_processListCacheTime = now;
        }

        // Find currently selected process name
        const char* selectedName = "(none)";
        for (const auto& proc : m_processListCache) {
            if (proc.pid == *selectedPid) {
                selectedName = proc.name;
                break;
            }
        }

        // Input handling for main combo box (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inContentArea = my >= ws.visibleTop && my < ws.visibleBottom;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool hovered = visible && inContentArea && !inputBlocked &&
                       mx >= comboX && mx < comboX + comboWidth &&
                       my >= y && my < y + widgetHeight;
        bool clicked = hovered && m_input.mousePressed[0] && !IsClickConsumed(0);

        if (clicked) {
            isOpen = !isOpen;
            if (isOpen) {
                // Force refresh when opening, reset scroll
                m_processListCacheTime = 0;
                scrollOffset = 0.0f;
            }
        }

        bool changed = false;

        // Dropdown constants
        const int maxVisibleItems = 12;
        float itemHeight = widgetHeight;
        float scrollbarWidth = 12.0f;

        // Handle dropdown selection and scrolling
        if (isOpen && !m_processListCache.empty()) {
            int totalItems = (int)m_processListCache.size();
            bool needsScrollbar = totalItems > maxVisibleItems;
            int visibleItems = needsScrollbar ? maxVisibleItems : totalItems;
            float dropdownHeight = visibleItems * itemHeight;
            float dropdownY = y + widgetHeight;
            float contentWidth = needsScrollbar ? comboWidth - scrollbarWidth : comboWidth;

            // Calculate max scroll and thumb dimensions
            float totalContentHeight = totalItems * itemHeight;
            float maxScroll = (std::max)(0.0f, totalContentHeight - dropdownHeight);
            float thumbRatio = dropdownHeight / totalContentHeight;
            float thumbH = (std::max)(20.0f, dropdownHeight * thumbRatio);
            float thumbY = dropdownY + (maxScroll > 0 ? (scrollOffset / maxScroll) * (dropdownHeight - thumbH) : 0);
            float scrollbarX = comboX + contentWidth;

            // Handle scrollbar thumb dragging
            bool isDraggingThis = (m_processPickerDragging == pickerId);
            if (isDraggingThis) {
                if (m_input.mouseDown[0]) {
                    // Continue dragging
                    float newThumbY = my - m_processPickerDragOffset;
                    float thumbRange = dropdownHeight - thumbH;
                    if (thumbRange > 0) {
                        float normalizedPos = (newThumbY - dropdownY) / thumbRange;
                        normalizedPos = (std::max)(0.0f, (std::min)(1.0f, normalizedPos));
                        scrollOffset = normalizedPos * maxScroll;
                    }
                } else {
                    // Stop dragging
                    m_processPickerDragging.clear();
                }
            } else if (needsScrollbar && m_input.mousePressed[0]) {
                // Check if clicking on scrollbar thumb to start drag
                bool overThumb = mx >= scrollbarX && mx < scrollbarX + scrollbarWidth &&
                                my >= thumbY && my < thumbY + thumbH;
                if (overThumb) {
                    m_processPickerDragging = pickerId;
                    m_processPickerDragOffset = my - thumbY;
                }
                // Check if clicking on scrollbar track (not thumb) to jump
                else {
                    bool overTrack = mx >= scrollbarX && mx < scrollbarX + scrollbarWidth &&
                                    my >= dropdownY && my < dropdownY + dropdownHeight;
                    if (overTrack) {
                        // Jump to clicked position
                        float clickPos = (my - dropdownY - thumbH * 0.5f) / (dropdownHeight - thumbH);
                        clickPos = (std::max)(0.0f, (std::min)(1.0f, clickPos));
                        scrollOffset = clickPos * maxScroll;
                    }
                }
            }

            // Handle mouse wheel scrolling when hovering dropdown
            bool overDropdown = mx >= comboX && mx < comboX + comboWidth &&
                               my >= dropdownY && my < dropdownY + dropdownHeight;
            if (overDropdown && m_input.scrollDelta != 0) {
                scrollOffset -= m_input.scrollDelta * itemHeight * 3;
                scrollOffset = (std::max)(0.0f, (std::min)(scrollOffset, maxScroll));
            }

            // Register overlay region
            RegisterOverlayRegion(comboX, dropdownY, comboWidth, dropdownHeight);

            // Calculate which items are visible based on scroll
            int firstVisibleItem = (int)(scrollOffset / itemHeight);
            float itemOffset = fmodf(scrollOffset, itemHeight);

            // Check for item clicks (only visible items) - but not if dragging scrollbar
            if (!isDraggingThis) {
                for (int i = 0; i <= visibleItems && (firstVisibleItem + i) < totalItems; i++) {
                    int itemIndex = firstVisibleItem + i;
                    float itemY = dropdownY + i * itemHeight - itemOffset;

                    // Skip if item is outside visible area
                    if (itemY + itemHeight < dropdownY || itemY >= dropdownY + dropdownHeight) continue;

                    bool itemHovered = mx >= comboX && mx < comboX + contentWidth &&
                                       my >= (std::max)(itemY, dropdownY) &&
                                       my < (std::min)(itemY + itemHeight, dropdownY + dropdownHeight);

                    if (itemHovered && m_input.mousePressed[0]) {
                        *selectedPid = m_processListCache[itemIndex].pid;
                        if (processNameBuffer && nameBufferSize > 0) {
                            lstrcpynA(processNameBuffer, m_processListCache[itemIndex].name, nameBufferSize);
                        }
                        isOpen = false;
                        changed = true;
                        break;
                    }
                }
            }

            // Close on click outside (but not if clicking scrollbar or dragging)
            if (m_input.mousePressed[0] && !hovered && !overDropdown && !isDraggingThis) {
                isOpen = false;
            }
        } else {
            // Clear drag state if dropdown closed
            if (m_processPickerDragging == pickerId) {
                m_processPickerDragging.clear();
            }
        }

        // Draw main widget
        if (visible) {
            auto textCol = s.textPrimary;
            auto comboBg = hovered ? s.comboBgHover : s.comboBg;
            auto comboBorder = s.comboBorder;

            float cx = comboX, cy = y, cw = comboWidth, ch = widgetHeight;
            std::string lbl = label;
            std::string selName = selectedName;
            DWORD selPid = *selectedPid;
            std::string fontNm = s.widgetFontName;
            float fontSz = s.ScaledFontSize(s.widgetFontSize);
            float procTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);

            QueueDraw([=]() {
                // Label
                float textY = cy + (ch - procTextH) * 0.5f;
                m_draw->DrawText(lbl.c_str(), x, textY, fontNm.c_str(), fontSz, textCol);

                // Combo box
                m_draw->DrawRoundedRect(cx, cy, cw, ch, 4.0f, comboBg);
                m_draw->DrawRoundedRectOutline(cx, cy, cw, ch, 4.0f, 1.0f, comboBorder);

                // Display "name (PID)" format
                char displayText[MAX_PATH + 32];
                if (selPid > 0) {
                    wsprintfA(displayText, "%s (%lu)", selName.c_str(), selPid);
                } else {
                    lstrcpynA(displayText, "(select process)", MAX_PATH);
                }
                m_draw->DrawText(displayText, cx + 8, textY, fontNm.c_str(), fontSz, textCol);

                // Arrow
                float arrowX = cx + cw - 20;
                float arrowY = cy + ch * 0.5f;
                m_draw->DrawTriangle(arrowX, arrowY - 3, arrowX + 6, arrowY - 3, arrowX + 3, arrowY + 3, textCol);
            });
        }

        // Draw dropdown overlay with scrolling
        if (isOpen && !m_processListCache.empty()) {
            int totalItems = (int)m_processListCache.size();
            bool needsScrollbar = totalItems > maxVisibleItems;
            int visibleItems = needsScrollbar ? maxVisibleItems : totalItems;
            float dropdownHeight = visibleItems * itemHeight;
            float dropdownY = y + widgetHeight;
            float contentWidth = needsScrollbar ? comboWidth - scrollbarWidth : comboWidth;
            float totalContentHeight = totalItems * itemHeight;
            float maxScroll = (std::max)(0.0f, totalContentHeight - dropdownHeight);

            auto dropBg = s.comboDropdownBg;
            auto dropBorder = s.comboBorder;
            auto itemHoverBg = s.comboItemHover;
            auto textCol = s.textPrimary;
            auto scrollBg = s.scrollbarBg;
            auto scrollThumb = s.scrollbarThumb;

            float dx = comboX, dy = dropdownY, dw = comboWidth, dh = dropdownHeight;
            std::string fontNm = s.widgetFontName;
            float fontSz = s.ScaledFontSize(s.widgetFontSize);
            float dropItemTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);
            float ih = itemHeight;
            float mouseX = mx, mouseY = my;
            float scroll = scrollOffset;
            float cw = contentWidth;
            float sbw = scrollbarWidth;
            float maxSc = maxScroll;
            float totH = totalContentHeight;

            // Only copy visible items for lambda (optimization: avoid copying entire list)
            int firstVisIdx = (int)(scrollOffset / itemHeight);
            int lastVisIdx = (std::min)(firstVisIdx + maxVisibleItems + 2, totalItems);
            std::vector<ProcessInfo> visibleProcs(
                m_processListCache.begin() + firstVisIdx,
                m_processListCache.begin() + lastVisIdx
            );

            QueueOverlayDraw([=]() {
                // Background
                m_draw->DrawRoundedRect(dx, dy, dw, dh, 4.0f, dropBg);

                // Calculate visible range
                float itemOff = fmodf(scroll, ih);

                // Draw visible items (clip to dropdown bounds)
                for (int i = 0; i < (int)visibleProcs.size(); i++) {
                    float itemY = dy + i * ih - itemOff;

                    // Skip if completely outside
                    if (itemY + ih <= dy || itemY >= dy + dh) continue;

                    // Check hover
                    bool itemHov = mouseX >= dx && mouseX < dx + cw &&
                                   mouseY >= itemY && mouseY < itemY + ih &&
                                   mouseY >= dy && mouseY < dy + dh;

                    // Clip item drawing to dropdown bounds
                    float drawY = (std::max)(itemY, dy);
                    float drawH = (std::min)(itemY + ih, dy + dh) - drawY;

                    if (itemHov && drawH > 0) {
                        m_draw->DrawRect(dx + 2, drawY, cw - 4, drawH, itemHoverBg);
                    }

                    // Only draw text if mostly visible
                    if (itemY >= dy - ih * 0.5f && itemY + ih <= dy + dh + ih * 0.5f) {
                        char itemText[MAX_PATH + 32];
                        wsprintfA(itemText, "%s (%lu)", visibleProcs[i].name, visibleProcs[i].pid);
                        m_draw->DrawText(itemText, dx + 8, itemY + (ih - dropItemTextH) * 0.5f, fontNm.c_str(), fontSz, textCol);
                    }
                }

                // Draw scrollbar if needed
                if (needsScrollbar) {
                    float sbX = dx + cw;
                    m_draw->DrawRect(sbX, dy, sbw, dh, scrollBg);

                    // Thumb
                    float thumbRatio = dh / totH;
                    float thumbH = (std::max)(20.0f, dh * thumbRatio);
                    float thumbY = dy + (scroll / maxSc) * (dh - thumbH);
                    m_draw->DrawRoundedRect(sbX + 2, thumbY, sbw - 4, thumbH, 3.0f, scrollThumb);
                }

                // Border on top
                m_draw->DrawRoundedRectOutline(dx, dy, dw, dh, 4.0f, 1.0f, dropBorder);
            });
        }

        // Update layout
        float totalWidth = labelWidth + comboWidth;
        ws.sameLineX = x + totalWidth + s.widgetSpacing;
        ws.lastWidgetHeight = widgetHeight;
        ws.layoutY += widgetHeight + s.widgetSpacing;
        ws.sameLine = false;

        return changed;
    }

    // ============================================================================
    // VERTICAL SEPARATOR
    // ============================================================================

    inline void Context::SeparatorVertical(float height) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;
        float h = (height > 0) ? height : ws.lastWidgetHeight;

        if (IsWidgetVisible(y, h)) {
            float sx = x;
            float sy = y;
            auto sepCol = s.separator;

            QueueDraw([=]() {
                m_draw->DrawRect(sx, sy, 1.0f, h, sepCol);
            });
        }

        // Update layout - vertical separator is used with SameLine
        ws.sameLineX = x + s.widgetSpacing;
        ws.sameLine = true;  // Keep same line mode
    }

    // ============================================================================
    // TAB BAR SYSTEM
    // ============================================================================

    inline bool Context::BeginTabBar(const char* id) {
        if (!m_currentWindow) return false;

        m_currentTabBar = id;
        m_currentTabIndex = 0;
        m_tabBarStartY = m_currentWindow->layoutY;  // Remember where tab bar starts
        m_tabBarNextX = 0.0f;  // Reset horizontal position for tab buttons

        // Initialize selected tab if not exists
        if (m_tabBarSelected.find(id) == m_tabBarSelected.end()) {
            m_tabBarSelected[id] = 0;
        }

        return true;
    }

    inline void Context::EndTabBar() {
        if (!m_currentWindow || m_currentTabBar.empty()) return;

        // Ensure layout Y is positioned after tab bar (in case no tab was selected)
        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;
        if (ws.layoutY < m_tabBarStartY + s.tabHeight + s.widgetSpacing) {
            ws.layoutY = m_tabBarStartY + s.tabHeight + s.widgetSpacing;
        }
        ws.sameLine = false;

        m_currentTabBar.clear();
    }

    inline bool Context::BeginTabItem(const char* label) {
        if (!m_currentWindow || m_currentTabBar.empty()) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        int tabIndex = m_currentTabIndex++;
        int selectedTab = m_tabBarSelected[m_currentTabBar];
        bool isSelected = (tabIndex == selectedTab);

        // Calculate tab position - always at the tab bar row
        float x = ws.layoutX + m_tabBarNextX;
        float y = m_tabBarStartY;

        // Measure text
        float textW = m_draw->MeasureText(label, s.widgetFontName, s.ScaledFontSize(s.widgetFontSize));
        float tabW = textW + s.tabPadding * 2;

        // Check visibility - with GPU clipping, partial visibility is OK
        // Only skip if tab is completely outside visible area
        bool visibleV = IsWidgetVisible(y, s.tabHeight);
        float contentRight = ws.x + ws.w - s.scrollbarWidth - s.borderWidth;
        bool visibleH = (x + tabW > ws.layoutX) && (x < contentRight);  // Tab overlaps visible area
        bool visible = visibleV && visibleH;

        // Input handling (use cached blockedByHigherWindow)
        float mx = m_input.mouseX, my = m_input.mouseY;
        bool inputBlocked = IsInputBlocked() || ws.mouseBlockedByHigherWindow;
        bool overTab = visible && !inputBlocked && mx >= x && mx < x + tabW && my >= y && my < y + s.tabHeight;

        // Handle click
        if (m_input.mousePressed[0] && overTab && !IsClickConsumed(0)) {
            m_tabBarSelected[m_currentTabBar] = tabIndex;
            isSelected = true;
        }

        // Draw tab button (only if horizontally visible)
        if (visible) {
            auto bgCol = isSelected ? s.tabBgActive : (overTab ? s.tabBgHover : s.tabBg);
            auto textCol = isSelected ? s.tabTextActive : s.tabText;
            auto underlineCol = s.tabUnderline;
            float tx = x, ty = y, tw = tabW, th = s.tabHeight;
            float ulH = s.tabUnderlineHeight;
            std::string lbl = label;
            std::string fontNm = s.widgetFontName;
            float fontSz = s.ScaledFontSize(s.widgetFontSize);
            float tabTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);
            bool selected = isSelected;

            QueueDraw([=]() {
                m_draw->DrawRect(tx, ty, tw, th, bgCol);
                float textY = ty + (th - tabTextH) * 0.5f;
                float textX = tx + (tw - m_draw->MeasureText(lbl.c_str(), fontNm.c_str(), fontSz)) * 0.5f;
                m_draw->DrawText(lbl.c_str(), textX, textY, fontNm.c_str(), fontSz, textCol);
                if (selected) {
                    m_draw->DrawRect(tx, ty + th - ulH, tw, ulH, underlineCol);
                }
            });
        }

        // Advance horizontal position for next tab button
        m_tabBarNextX += tabW + s.tabSpacing;

        // If this tab is selected, position content below the tab bar
        if (isSelected) {
            ws.layoutY = m_tabBarStartY + s.tabHeight + s.widgetSpacing;
            ws.sameLine = false;
        }

        m_currentTabVisible = isSelected;
        return isSelected;
    }

    inline void Context::EndTabItem() {
        // Nothing needed - content is conditionally rendered by caller
    }

    // ============================================================================
    // CHILD CONTAINER (Scrollable sub-region)
    // ============================================================================

    inline bool Context::BeginChild(const char* id, float width, float height, bool border) {
        if (!m_currentWindow) return false;
        if (m_childStackSize >= MAX_CHILD_DEPTH) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Calculate child region first (before saving state)
        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;
        float w = (width > 0) ? width : ws.layoutW;
        float h = (height > 0) ? height : 150.0f;  // Default height

        // Check visibility - only skip if child is COMPLETELY outside visible area
        // With GPU clipping, partial visibility is fine
        bool visible = IsWidgetVisible(y, h);
        if (!visible) {
            // Don't push to stack, just advance layout and return false
            ws.layoutY += h + s.widgetSpacing;
            ws.sameLine = false;
            return false;  // Signal caller to skip child content
        }

        // Save parent state
        m_childStack[m_childStackSize++] = ws;

        // Get/create child scroll state
        std::string childId = std::string(m_currentWindowName) + "##" + id;
        if (m_childState.find(childId) == m_childState.end()) {
            m_childState[childId] = { 0, 0, false, 0 };
        }
        ChildState& cs = m_childState[childId];

        // Draw background and border, then push clip rect for child content
        auto bgCol = s.childBg;
        auto borderCol = s.childBorder;
        float cx = x, cy = y, cw = w, ch = h;
        bool drawBorder = border;
        float padding = s.childPadding;

        QueueDraw([=]() {
            m_draw->DrawRect(cx, cy, cw, ch, bgCol);
            if (drawBorder) {
                m_draw->DrawRectOutline(cx, cy, cw, ch, 1.0f, borderCol);
            }
            // Push clip rect for child content (intersects with parent clip automatically)
            m_draw->PushClipRect(cx + padding, cy + padding, cw - padding * 2, ch - padding * 2);
        });

        // Set up child as current layout context
        ws.layoutX = x + s.childPadding;
        ws.layoutY = y + s.childPadding - cs.scrollY;
        ws.layoutW = w - s.childPadding * 2 - (border ? s.scrollbarWidth : 0);
        ws.contentStartY = y + s.childPadding;
        ws.visibleTop = y + s.childPadding;  // Update visibility bounds for child
        ws.visibleBottom = y + h - s.childPadding;
        ws.sameLine = false;

        return true;
    }

    inline void Context::EndChild() {
        if (!m_currentWindow || m_childStackSize == 0) return;

        const Skin& s = m_skin;

        // Pop child clip rect
        QueueDraw([=]() {
            m_draw->PopClipRect();
        });

        // Restore parent state
        WindowState& ws = *m_currentWindow;
        WindowState parent = m_childStack[--m_childStackSize];

        // Restore parent layout and advance past child
        ws = parent;
        ws.layoutY += 150.0f + s.widgetSpacing;  // Advance past child (fixed height for now)
        ws.sameLine = false;
    }

    // ============================================================================
    // COLUMNS LAYOUT
    // ============================================================================

    inline void Context::BeginColumns(int count, const char* id, bool border) {
        if (!m_currentWindow || count < 1 || count > 16) return;
        if (m_columnStackSize >= MAX_COLUMN_DEPTH) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        ColumnState& cs = m_columnStack[m_columnStackSize++];
        cs.count = count;
        cs.current = 0;
        cs.startX = ws.layoutX;
        cs.startY = ws.layoutY;  // Remember starting Y
        cs.maxY = ws.layoutY;    // Track max Y
        cs.width = ws.layoutW;
        memset(cs.widths, 0, sizeof(cs.widths));  // Auto-width

        // Set first column width
        ws.layoutW = cs.width / count - s.widgetSpacing;
    }

    inline void Context::NextColumn() {
        if (!m_currentWindow || m_columnStackSize == 0) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;
        ColumnState& cs = m_columnStack[m_columnStackSize - 1];

        // Track max Y before moving to next column
        if (ws.layoutY > cs.maxY) {
            cs.maxY = ws.layoutY;
        }

        cs.current = (cs.current + 1) % cs.count;

        // Calculate column position
        float colW = cs.widths[cs.current] > 0 ? cs.widths[cs.current] : (cs.width / cs.count);
        float colX = cs.startX;
        for (int i = 0; i < cs.current; i++) {
            colX += (cs.widths[i] > 0 ? cs.widths[i] : (cs.width / cs.count));
        }

        ws.layoutX = colX;
        ws.layoutW = colW - s.widgetSpacing;
        ws.layoutY = cs.startY;  // Reset Y to column start
        ws.sameLine = false;
    }

    inline void Context::EndColumns() {
        if (!m_currentWindow || m_columnStackSize == 0) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;
        ColumnState& cs = m_columnStack[m_columnStackSize - 1];

        // Track final column's max Y
        if (ws.layoutY > cs.maxY) {
            cs.maxY = ws.layoutY;
        }

        // Restore full width and position Y after tallest column
        ws.layoutX = cs.startX;
        ws.layoutW = cs.width;
        ws.layoutY = cs.maxY + s.widgetSpacing;
        ws.sameLine = false;

        m_columnStackSize--;
    }

    inline void Context::SetColumnWidth(int index, float width) {
        if (m_columnStackSize == 0) return;
        ColumnState& cs = m_columnStack[m_columnStackSize - 1];
        if (index >= 0 && index < 16) {
            cs.widths[index] = width;
        }
    }

    // ============================================================================
    // INDENTATION
    // ============================================================================

    inline void Context::Indent(float width) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float indent = (width > 0) ? width : s.indentWidth;
        ws.layoutX += indent;
        ws.layoutW -= indent;
        m_indentLevel++;
    }

    inline void Context::Unindent(float width) {
        if (!m_currentWindow || m_indentLevel <= 0) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float indent = (width > 0) ? width : s.indentWidth;
        ws.layoutX -= indent;
        ws.layoutW += indent;
        m_indentLevel--;
    }

    // ============================================================================
    // GROUP BOX
    // ============================================================================

    inline bool Context::BeginGroup(const char* title) {
        if (!m_currentWindow) return false;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;
        float y = ws.layoutY;
        float w = ws.layoutW;
        float titleH = s.widgetHeight;

        // Draw group header
        if (IsWidgetVisible(y, titleH)) {
            auto titleBgCol = s.groupTitleBg;
            auto borderCol = s.groupBorder;
            auto textCol = s.textPrimary;
            float gx = x, gy = y, gw = w;
            std::string lbl = title;
            std::string fontNm = s.widgetFontName;
            float fontSz = s.ScaledFontSize(s.widgetFontSize);
            float groupTextH = m_draw->MeasureTextHeight(fontNm.c_str(), fontSz);

            QueueDraw([=]() {
                m_draw->DrawRoundedRect(gx, gy, gw, titleH, 4.0f, titleBgCol);
                m_draw->DrawRoundedRectOutline(gx, gy, gw, titleH, 4.0f, 1.0f, borderCol);
                float textY = gy + (titleH - groupTextH) * 0.5f;
                m_draw->DrawText(lbl.c_str(), gx + s.groupPadding, textY, fontNm.c_str(), fontSz, textCol);
            });
        }

        // Save state for EndGroup
        if (m_childStackSize >= MAX_CHILD_DEPTH) return false;
        m_childStack[m_childStackSize++] = ws;

        // Update layout for group content
        ws.layoutX = x + s.groupPadding;
        ws.layoutY = y + titleH + s.groupPadding;
        ws.layoutW = w - s.groupPadding * 2;
        ws.sameLine = false;

        return true;
    }

    inline void Context::EndGroup() {
        if (!m_currentWindow || m_childStackSize == 0) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        // Get saved state
        WindowState saved = m_childStack[--m_childStackSize];

        // Calculate group height
        float groupBottom = ws.layoutY + s.groupPadding;
        float groupTop = saved.layoutY;
        float groupH = groupBottom - groupTop;

        // Draw group border (excluding title which was already drawn)
        float x = saved.layoutX;
        float y = saved.layoutY + s.widgetHeight;
        float w = saved.layoutW;
        float h = groupH - s.widgetHeight;

        if (h > 0) {
            auto borderCol = s.groupBorder;

            QueueDraw([=]() {
                // Draw only border outline (no background fill)
                m_draw->DrawRect(x, y, 1.0f, h, borderCol);  // Left
                m_draw->DrawRect(x + w - 1, y, 1.0f, h, borderCol);  // Right
                m_draw->DrawRect(x, y + h - 1, w, 1.0f, borderCol);  // Bottom
            });
        }

        // Restore layout
        ws.layoutX = saved.layoutX;
        ws.layoutW = saved.layoutW;
        ws.layoutY = groupBottom + s.widgetSpacing;
        ws.sameLine = false;
    }

    // ============================================================================
    // TOOLTIP
    // ============================================================================

    inline void Context::SetTooltip(const char* text) {
        m_tooltipText = text;
    }

    // ============================================================================
    // DUMMY/SPACER
    // ============================================================================

    inline void Context::Dummy(float width, float height) {
        if (!m_currentWindow) return;

        WindowState& ws = *m_currentWindow;
        const Skin& s = m_skin;

        float x = ws.sameLine ? ws.sameLineX : ws.layoutX;

        // Update layout
        ws.sameLineX = x + width + s.widgetSpacing;
        ws.lastWidgetHeight = height;
        ws.layoutY += height + s.widgetSpacing;
        ws.sameLine = false;
    }

    // ============================================================================
    // LAYOUT HELPERS
    // ============================================================================

    inline float Context::GetContentRegionAvailWidth() const {
        if (!m_currentWindow) return 0;
        return m_currentWindow->layoutW;
    }

    inline float Context::GetContentRegionAvailHeight() const {
        if (!m_currentWindow) return 0;
        const Skin& s = m_skin;
        return m_currentWindow->y + m_currentWindow->h - m_currentWindow->layoutY - s.widgetPadding;
    }

    inline float Context::GetCursorPosX() const {
        if (!m_currentWindow) return 0;
        return m_currentWindow->layoutX;
    }

    inline float Context::GetCursorPosY() const {
        if (!m_currentWindow) return 0;
        return m_currentWindow->layoutY;
    }

    inline void Context::SetCursorPosX(float x) {
        if (!m_currentWindow) return;
        m_currentWindow->layoutX = x;
    }

    inline void Context::SetCursorPosY(float y) {
        if (!m_currentWindow) return;
        m_currentWindow->layoutY = y;
    }

} // namespace D3D11GUI
