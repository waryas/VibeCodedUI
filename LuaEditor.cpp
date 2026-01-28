//
// Ultra-Optimized Lua Editor
// Built on d3d11wlib.h + d3d11gui.h
// Single draw call per frame, 144+ FPS target
//

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_5.h>
#include <cassert>
#include <dwmapi.h>
#include "d3d11wlib.h"
#include "d3d11gui.h"

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

// Globals
static HWND                     g_hwnd = nullptr;
static ID3D11Device*            g_device = nullptr;
static ID3D11DeviceContext*     g_ctx = nullptr;
static IDXGISwapChain*          g_swap = nullptr;
static bool                     g_minimized = false;
static bool                     g_running = true;

// Drawing & GUI Context
//static MinimalD3D11::Context*   g_draw = nullptr;
static D3D11GUI::Context        g_gui;
static D3D11GUI::TextBuffer     g_editorBuffer;

// Demo widget state
static bool g_checkboxValue = false;
static bool g_checkboxValue2 = true;
static bool g_switchValue = false;
static bool g_switchValue2 = true;
static float g_sliderValue = 0.5f;
static float g_sliderValue2 = 25.0f;
static int g_sliderIntValue = 50;
static float g_progressValue = 0.0f;
static bool g_panelExpanded = true;

// New widget demo state
static int g_comboIndex = 0;
static const char* g_comboItems[] = { "Option 1", "Option 2", "Option 3", "Option 4" };
static float g_colorR = 0.2f, g_colorG = 0.6f, g_colorB = 1.0f;
static int g_keyBind = VK_F1;
static char g_filePath[MAX_PATH] = "";
static DWORD g_selectedPid = 0;
static char g_selectedProcessName[MAX_PATH] = "";

// Skin selector state
static int g_skinIndex = 0;
static const char* g_skinNames[] = {
    "Dark", "Light", "Blue", "Gaming", "High Contrast", "Hello Kitty", "Pastel Pink", "Kawaii",
    "Dracula", "Nord", "Tokyo Night", "Catppuccin", "Gruvbox", "One Dark", "Monokai", "Solarized", "Material Dark", "Ayu Dark"
};

// Skin editor state
static bool g_showSkinEditor = false;
static D3D11GUI::Skin g_editSkin;

// Language selector state
static int g_langIndex = 1;  // Default to Lua
static const char* g_langNames[] = { "None", "Lua", "C/C++", "Python", "JavaScript", "Rust", "Go", "C#", "Java" };

// FPS tracking (moved to globals for window access)
static double g_currentFps = 0.0;

// Helper for color editing
inline void ColorToFloats(const MinimalD3D11::Color& c, float& r, float& g, float& b) {
    r = c.r / 255.0f; g = c.g / 255.0f; b = c.b / 255.0f;
}
inline MinimalD3D11::Color FloatsToColor(float r, float g, float b, uint8_t a = 255) {
    return MinimalD3D11::Color((uint8_t)(r * 255), (uint8_t)(g * 255), (uint8_t)(b * 255), a);
}

// Sample Lua code
static const char* g_sampleCode = R"(-- Ultra-Optimized Lua Editor Demo
-- Syntax highlighting, selection, copy/paste

local function fibonacci(n)
    if n <= 1 then
        return n
    end
    return fibonacci(n - 1) + fibonacci(n - 2)
end

-- Calculate first 20 Fibonacci numbers
local results = {}
for i = 0, 20 do
    results[i] = fibonacci(i)
    print("Fib(" .. i .. ") = " .. results[i])
end

--[[
    Multi-line comment block
    This editor supports:
    - Full syntax highlighting
    - Mouse selection
    - Keyboard navigation
    - Copy/Cut/Paste (Ctrl+C/X/V)
    - Select All (Ctrl+A)
    - Word jump (Ctrl+Left/Right)
    - Smooth scrolling
]]

local Player = {
    name = "Hero",
    health = 100,
    mana = 50,
    position = { x = 0, y = 0, z = 0 }
}

function Player:takeDamage(amount)
    self.health = math.max(0, self.health - amount)
    if self.health == 0 then
        print(self.name .. " has been defeated!")
    end
end

function Player:heal(amount)
    self.health = math.min(100, self.health + amount)
end

-- String literals and numbers
local greeting = "Hello, World!"
local path = 'C:\\Users\\Test\\file.lua'
local hex = 0xFF00FF
local float = 3.14159
local scientific = 1.5e-10

-- Table operations
local data = {
    [1] = "first",
    [2] = "second",
    nested = {
        deep = {
            value = 42
        }
    }
}

for key, value in pairs(data) do
    print(tostring(key) .. " = " .. tostring(value))
end

-- Coroutine example
local co = coroutine.create(function()
    for i = 1, 10 do
        print("Coroutine iteration: " .. i)
        coroutine.yield(i)
    end
end)

while coroutine.status(co) ~= "dead" do
    local success, value = coroutine.resume(co)
    if success then
        print("Yielded: " .. tostring(value))
    end
end

-- Error handling
local function riskyOperation()
    error("Something went wrong!")
end

local success, err = pcall(riskyOperation)
if not success then
    print("Caught error: " .. err)
end

-- Metatable magic
local Vector = {}
Vector.__index = Vector

function Vector.new(x, y)
    return setmetatable({ x = x or 0, y = y or 0 }, Vector)
end

function Vector:__add(other)
    return Vector.new(self.x + other.x, self.y + other.y)
end

function Vector:__tostring()
    return string.format(\"Vector(%d, %d)\", self.x, self.y)
end

local v1 = Vector.new(10, 20)
local v2 = Vector.new(5, 15)
local v3 = v1 + v2
print(tostring(v3))

print("Editor demo complete!")
)";

// Window procedure
LRESULT CALLBACK WndProcHey(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    // Pass messages to GUI
    g_gui.ProcessMessage(msg, wParam, lParam);

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            g_minimized = true;
        } else {
            g_minimized = false;
            if (g_swap) {
                UINT w = LOWORD(lParam);
                UINT h = HIWORD(lParam);
                g_swap->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING);
            }
        }
        return 0;

    case WM_CLOSE:
    case WM_DESTROY:
        g_running = false;
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            g_running = false;
            PostQuitMessage(0);
        }
        break;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int)
{
    // Enable DPI awareness - ensures 1:1 pixel mapping regardless of Windows scaling
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // Get native screen resolution
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Register window class
    WNDCLASS wc{};
    wc.lpfnWndProc = WndProcHey;
    wc.hInstance = hInst;
    wc.lpszClassName = L"LuaEditorWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClass(&wc);

    // Create borderless fullscreen window
    g_hwnd = CreateWindowEx(
        0,
        wc.lpszClassName,
        L"Lua Editor - D3D11 GUI Demo",
        WS_POPUP,
        0, 0,
        screenWidth, screenHeight,
        nullptr, nullptr, hInst, nullptr
    );

    ShowWindow(g_hwnd, SW_SHOW);

    // Select high-performance GPU
    IDXGIFactory1* factory = nullptr;
    CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&factory);

    IDXGIAdapter1* selectedAdapter = nullptr;
    IDXGIAdapter1* adapter = nullptr;
    SIZE_T maxDedicatedVideoMemory = 0;

    for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);

        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) {
            adapter->Release();
            continue;
        }

        if (desc.DedicatedVideoMemory > maxDedicatedVideoMemory) {
            if (selectedAdapter) selectedAdapter->Release();
            selectedAdapter = adapter;
            maxDedicatedVideoMemory = desc.DedicatedVideoMemory;
        } else {
            adapter->Release();
        }
    }

    // Create device and swap chain
    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferCount = 2;
    scd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scd.BufferDesc.RefreshRate.Numerator = 0;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = g_hwnd;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    scd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#if defined(_DEBUG)
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    D3D_FEATURE_LEVEL fl;
    [[maybe_unused]] HRESULT hr = D3D11CreateDeviceAndSwapChain(
        selectedAdapter,
        D3D_DRIVER_TYPE_UNKNOWN,
        nullptr,
        flags,
        nullptr, 0,
        D3D11_SDK_VERSION,
        &scd,
        &g_swap,
        &g_device,
        &fl,
        &g_ctx
    );
    assert(SUCCEEDED(hr));

    if (selectedAdapter) selectedAdapter->Release();
    if (factory) factory->Release();

    // Initialize drawing library
    g_draw = new MinimalD3D11::Context();
    g_draw->Init(g_device, g_ctx, g_swap);
    g_draw->SetTextAntialiasing(false);
    g_draw->SetShapeAntialiasing(true);
    g_draw->SetTextPixelSnapping(false);
    // Initialize GUI
    g_gui.Init(g_draw, g_hwnd);
    D3D11GUI::Skin skin = D3D11GUI::CreateDarkSkin();
    // Apply DPI scaling for fonts (96 DPI = 100% = 1.0 scale)
    skin.dpiScale = GetDpiForWindow(g_hwnd) / 96.0f;
    g_gui.SetSkin(skin);

    // Load sample code
    g_editorBuffer.SetText(g_sampleCode);
    g_editorBuffer.language = D3D11GUI::Language::Lua;
    // FPS tracking with 5-second rolling window
    LARGE_INTEGER freq, startCounter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&startCounter);

    LARGE_INTEGER fpsWindowStart;
    QueryPerformanceCounter(&fpsWindowStart);
    uint64_t fpsWindowFrames = 0;
    float lastTime = 0.0f;

    // Main loop
    MSG msg{};
    while (g_running)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) g_running = false;
        }

        if (!g_running) break;

        if (g_minimized) {
            Sleep(10);
            continue;
        }

        // Calculate delta time
        LARGE_INTEGER currentCounter;
        QueryPerformanceCounter(&currentCounter);
        float time = (float)(currentCounter.QuadPart - startCounter.QuadPart) / (float)freq.QuadPart;
        float deltaTime = time - lastTime;
        lastTime = time;

        // FPS calculation (5-second rolling window for accuracy)
        fpsWindowFrames++;
        LARGE_INTEGER fpsNow;
        QueryPerformanceCounter(&fpsNow);
        double fpsElapsed = (double)(fpsNow.QuadPart - fpsWindowStart.QuadPart) / (double)freq.QuadPart;
        if (fpsElapsed >= 5.0) {
            // Update FPS and reset window
            g_currentFps = (double)fpsWindowFrames / fpsElapsed;
            fpsWindowStart = fpsNow;
            fpsWindowFrames = 0;
        } else if (fpsElapsed > 0.5 && fpsWindowFrames > 0) {
            // Show interim FPS after first 0.5s (for responsiveness on startup)
            g_currentFps = (double)fpsWindowFrames / fpsElapsed;
        }

        // Begin frame
        g_draw->BeginFrame(MinimalD3D11::Color(20, 20, 25, 255));
        g_gui.BeginFrame();

        float sw = g_draw->GetScreenWidth();
        float sh = g_draw->GetScreenHeight();

        // Calculate centered window position
        float windowW = (std::min)(1400.0f, sw - 100.0f);
        float windowH = (std::min)(900.0f, sh - 100.0f);
        float windowX = (sw - windowW) * 0.5f;
        float windowY = (sh - windowH) * 0.5f;

        // Draw editor window (on the left side)
        float editorW = windowW * 0.6f;
        if (g_gui.BeginWindow("Code Editor", windowX, windowY, editorW, windowH)) {
            // Language selector
            if (g_gui.ComboBox("Language", &g_langIndex, g_langNames, 9)) {
                g_editorBuffer.language = (D3D11GUI::Language)g_langIndex;
                g_editorBuffer.dirty = true;  // Force re-tokenize
            }
            g_gui.Spacing();
            g_gui.TextEditor("main_editor", g_editorBuffer);
            g_gui.EndWindow();
        }

        // Draw widget demo window (on the right side)
        float demoW = windowW * 0.38f;
        float demoX = windowX + editorW + 20;
        if (g_gui.BeginWindow("Widget Demo", demoX, windowY, demoW, windowH)) {

            g_gui.Label("D3D11GUI Widget Demo");
            g_gui.Separator();

            // ============ TAB BAR DEMO ============
            if (g_gui.BeginTabBar("DemoTabs")) {
                // Widgets Tab
                if (g_gui.BeginTabItem("Widgets")) {
                    // Buttons section
                    if (g_gui.Button("Click Me")) {
                        g_checkboxValue = !g_checkboxValue;
                    }
                    g_gui.SameLine();
                    if (g_gui.Button("Reset All")) {
                        g_checkboxValue = false;
                        g_checkboxValue2 = true;
                        g_sliderValue = 0.5f;
                        g_sliderValue2 = 25.0f;
                        g_sliderIntValue = 50;
                        g_progressValue = 0.0f;
                    }

                    g_gui.Spacing();

                    // Checkboxes
                    g_gui.Checkbox("Enable Feature", &g_checkboxValue);
                    g_gui.Checkbox("Auto-Save", &g_checkboxValue2);

                    // Switches (toggle sliders)
                    g_gui.Switch("Dark Mode", &g_switchValue);
                    g_gui.Switch("Notifications", &g_switchValue2);

                    g_gui.Separator();

                    // Sliders
                    g_gui.SliderFloat("Alpha", &g_sliderValue, 0.0f, 1.0f);
                    g_gui.SliderFloat("Speed", &g_sliderValue2, 0.0f, 100.0f);
                    g_gui.SliderInt("Volume", &g_sliderIntValue, 0, 100);

                    g_gui.Separator();

                    // Progress bar (animated)
                    g_progressValue += deltaTime * 0.1f;
                    if (g_progressValue > 1.0f) g_progressValue = 0.0f;
                    g_gui.ProgressBar(g_progressValue);

                    g_gui.Separator();

                    // Other widgets
                    g_gui.ComboBox("Preset", &g_comboIndex, g_comboItems, 4);
                    g_gui.ColorPicker("Accent", &g_colorR, &g_colorG, &g_colorB);
                    g_gui.KeyBind("Toggle Key", &g_keyBind);

                    g_gui.Separator();

                    // File and Process pickers
                    g_gui.FilePicker("File", g_filePath, MAX_PATH, "All Files\0*.*\0Text Files\0*.txt\0");
                    g_gui.ProcessPicker("Process", &g_selectedPid, g_selectedProcessName, MAX_PATH);

                    g_gui.EndTabItem();
                }

                // Layout Tab
                if (g_gui.BeginTabItem("Layout")) {
                    // Group Box Demo
                    if (g_gui.BeginGroup("Group Box Demo")) {
                        g_gui.Label("Content inside a group");
                        static bool groupCheck = true;
                        g_gui.Checkbox("Group Option", &groupCheck);
                        g_gui.EndGroup();
                    }

                    // Columns Demo
                    g_gui.Label("Columns Layout:");
                    g_gui.BeginColumns(2);
                    g_gui.Label("Left Column");
                    static bool colCheck1 = false;
                    g_gui.Checkbox("Option A", &colCheck1);
                    g_gui.NextColumn();
                    g_gui.Label("Right Column");
                    static bool colCheck2 = true;
                    g_gui.Checkbox("Option B", &colCheck2);
                    g_gui.EndColumns();

                    g_gui.Separator();

                    // Indent Demo
                    g_gui.Label("Indentation:");
                    g_gui.Label("Level 0");
                    g_gui.Indent();
                    g_gui.Label("Level 1");
                    g_gui.Indent();
                    g_gui.Label("Level 2");
                    g_gui.Unindent();
                    g_gui.Unindent();

                    g_gui.Separator();

                    // Vertical Separator with SameLine
                    g_gui.Label("Vertical Separator:");
                    if (g_gui.Button("Left", 60)) {}
                    g_gui.SameLine();
                    g_gui.SeparatorVertical(28);
                    g_gui.SameLine();
                    if (g_gui.Button("Right", 60)) {}

                    g_gui.Separator();

                    // Dummy/Spacer
                    g_gui.Label("Dummy Spacer (50x20):");
                    g_gui.Dummy(50, 20);
                    g_gui.Label("After spacer");

                    g_gui.EndTabItem();
                }

                // Style Tab Content
                if (g_gui.BeginTabItem("Style")) {
                    // Panel/Collapsible group
                    if (g_gui.BeginPanel("Advanced Settings", &g_panelExpanded)) {
                        g_gui.Label("Hidden by default");
                        static bool advOption1 = false;
                        static bool advOption2 = true;
                        g_gui.Checkbox("Debug Mode", &advOption1);
                        g_gui.Checkbox("Verbose Logging", &advOption2);
                        g_gui.EndPanel();
                    }

                    static bool panel2Expanded = false;
                    if (g_gui.BeginPanel("More Options", &panel2Expanded)) {
                        g_gui.Label("Additional config");
                        static float advSlider = 50.0f;
                        g_gui.SliderFloat("Quality", &advSlider, 0.0f, 100.0f);
                        g_gui.EndPanel();
                    }

                    g_gui.Separator();

                    // Nested Tabs Demo
                    g_gui.Label("Nested Tabs:");
                    if (g_gui.BeginTabBar("NestedTabs")) {
                        if (g_gui.BeginTabItem("Sub A")) {
                            g_gui.Label("Content A");
                            g_gui.EndTabItem();
                        }
                        if (g_gui.BeginTabItem("Sub B")) {
                            g_gui.Label("Content B");
                            g_gui.EndTabItem();
                        }
                        g_gui.EndTabBar();
                    }

                    g_gui.Spacing(10);
                    g_gui.LabelColored("Status: Ready", MinimalD3D11::Color(100, 255, 100, 255));

                    g_gui.EndTabItem();
                }

                g_gui.EndTabBar();
            }

            g_gui.EndWindow();
        }

        // Skin selector window
        if (g_gui.BeginWindow("Skin Selector", 10, 160, 280, 130)) {
            if (g_gui.ComboBox("Theme", &g_skinIndex, g_skinNames, 18)) {
                // Apply new skin and reload editor
                switch (g_skinIndex) {
                    case 0: g_gui.SetSkin(D3D11GUI::CreateDarkSkin()); break;
                    case 1: g_gui.SetSkin(D3D11GUI::CreateLightSkin()); break;
                    case 2: g_gui.SetSkin(D3D11GUI::CreateBlueSkin()); break;
                    case 3: g_gui.SetSkin(D3D11GUI::CreateGamingSkin()); break;
                    case 4: g_gui.SetSkin(D3D11GUI::CreateHighContrastSkin()); break;
                    case 5: g_gui.SetSkin(D3D11GUI::CreateHelloKittySkin()); break;
                    case 6: g_gui.SetSkin(D3D11GUI::CreatePastelPinkSkin()); break;
                    case 7: g_gui.SetSkin(D3D11GUI::CreateKawaiiSkin()); break;
                    case 8: g_gui.SetSkin(D3D11GUI::CreateDraculaSkin()); break;
                    case 9: g_gui.SetSkin(D3D11GUI::CreateNordSkin()); break;
                    case 10: g_gui.SetSkin(D3D11GUI::CreateTokyoNightSkin()); break;
                    case 11: g_gui.SetSkin(D3D11GUI::CreateCatppuccinSkin()); break;
                    case 12: g_gui.SetSkin(D3D11GUI::CreateGruvboxSkin()); break;
                    case 13: g_gui.SetSkin(D3D11GUI::CreateOneDarkSkin()); break;
                    case 14: g_gui.SetSkin(D3D11GUI::CreateMonokaiSkin()); break;
                    case 15: g_gui.SetSkin(D3D11GUI::CreateSolarizedSkin()); break;
                    case 16: g_gui.SetSkin(D3D11GUI::CreateMaterialDarkSkin()); break;
                    case 17: g_gui.SetSkin(D3D11GUI::CreateAyuDarkSkin()); break;
                }
                g_editSkin = g_gui.GetSkin();  // Reload editor with new skin
            }
            if (g_gui.Button("Edit Skin", 100)) {
                g_showSkinEditor = !g_showSkinEditor;
                if (g_showSkinEditor) {
                    g_editSkin = g_gui.GetSkin();  // Load current skin into editor
                }
            }
            g_gui.EndWindow();
        }

        // Skin Editor window
        if (g_showSkinEditor) {
            if (g_gui.BeginWindow("Skin Editor", 300, 10, 540, 560, &g_showSkinEditor)) {
                // Helper macro for color picker with live update
                #define SKIN_COLOR(label, member) do { \
                    static float r##member, g##member, b##member; \
                    ColorToFloats(g_editSkin.member, r##member, g##member, b##member); \
                    if (g_gui.ColorPicker(label, &r##member, &g##member, &b##member)) { \
                        g_editSkin.member = FloatsToColor(r##member, g##member, b##member, g_editSkin.member.a); \
                        g_gui.SetSkin(g_editSkin); \
                    } \
                } while(0)

                if (g_gui.BeginTabBar("SkinTabs")) {
                    // Window colors
                    if (g_gui.BeginTabItem("Window")) {
                        SKIN_COLOR("Background", windowBg);
                        SKIN_COLOR("Bg Gradient", windowBgGradient);
                        SKIN_COLOR("Border", windowBorder);
                        SKIN_COLOR("Border Focus", windowBorderFocused);
                        SKIN_COLOR("Title Bar", titleBarBg);
                        SKIN_COLOR("Title Grad", titleBarBgGradient);
                        SKIN_COLOR("Title Text", titleText);
                        SKIN_COLOR("Scrollbar", scrollbarBg);
                        SKIN_COLOR("Scroll Thumb", scrollbarThumb);
                        g_gui.EndTabItem();
                    }

                    // Button colors
                    if (g_gui.BeginTabItem("Button")) {
                        SKIN_COLOR("Background", buttonBg);
                        SKIN_COLOR("Hover", buttonBgHover);
                        SKIN_COLOR("Active", buttonBgActive);
                        SKIN_COLOR("Border", buttonBorder);
                        SKIN_COLOR("Text", buttonText);
                        g_gui.EndTabItem();
                    }

                    // Checkbox/Switch
                    if (g_gui.BeginTabItem("Toggle")) {
                        g_gui.Label("Checkbox:");
                        SKIN_COLOR("CB Background", checkboxBg);
                        SKIN_COLOR("CB Hover", checkboxBgHover);
                        SKIN_COLOR("CB Border", checkboxBorder);
                        SKIN_COLOR("CB Check", checkboxCheck);
                        SKIN_COLOR("CB Text", checkboxText);
                        g_gui.Separator();
                        g_gui.Label("Switch:");
                        SKIN_COLOR("Track Off", switchTrackOff);
                        SKIN_COLOR("Track On", switchTrackOn);
                        SKIN_COLOR("Thumb", switchThumb);
                        SKIN_COLOR("Thumb Hover", switchThumbHover);
                        SKIN_COLOR("SW Border", switchBorder);
                        g_gui.EndTabItem();
                    }

                    // Slider/Progress
                    if (g_gui.BeginTabItem("Slider")) {
                        g_gui.Label("Slider:");
                        SKIN_COLOR("Track", sliderTrack);
                        SKIN_COLOR("Fill", sliderFill);
                        SKIN_COLOR("Thumb", sliderThumb);
                        SKIN_COLOR("Thumb Hover", sliderThumbHover);
                        SKIN_COLOR("Thumb Active", sliderThumbActive);
                        g_gui.Separator();
                        g_gui.Label("Progress Bar:");
                        SKIN_COLOR("Prog Bg", progressBg);
                        SKIN_COLOR("Prog Fill", progressFill);
                        SKIN_COLOR("Prog Border", progressBorder);
                        g_gui.EndTabItem();
                    }

                    // Combo/Panel
                    if (g_gui.BeginTabItem("Combo")) {
                        SKIN_COLOR("Background", comboBg);
                        SKIN_COLOR("Hover", comboBgHover);
                        SKIN_COLOR("Border", comboBorder);
                        SKIN_COLOR("Dropdown", comboDropdownBg);
                        SKIN_COLOR("Item Hover", comboItemHover);
                        SKIN_COLOR("Item Select", comboItemSelected);
                        g_gui.Separator();
                        g_gui.Label("Panel:");
                        SKIN_COLOR("Panel Bg", panelBg);
                        SKIN_COLOR("Panel Border", panelBorder);
                        SKIN_COLOR("Panel Header", panelHeader);
                        g_gui.EndTabItem();
                    }

                    // Editor colors
                    if (g_gui.BeginTabItem("Editor")) {
                        SKIN_COLOR("Background", editorBg);
                        SKIN_COLOR("Selection", editorSelection);
                        SKIN_COLOR("Current Line", editorCurrentLine);
                        SKIN_COLOR("Line Numbers", editorLineNumbers);
                        SKIN_COLOR("Cursor", editorCursor);
                        g_gui.EndTabItem();
                    }

                    // Syntax colors
                    if (g_gui.BeginTabItem("Syntax")) {
                        SKIN_COLOR("Default", editorText);
                        SKIN_COLOR("Keyword", luaKeyword);
                        SKIN_COLOR("String", luaString);
                        SKIN_COLOR("Number", luaNumber);
                        SKIN_COLOR("Comment", luaComment);
                        SKIN_COLOR("Function", luaFunction);
                        SKIN_COLOR("Operator", luaOperator);
                        SKIN_COLOR("Builtin", luaBuiltin);
                        g_gui.EndTabItem();
                    }

                    // Tabs
                    if (g_gui.BeginTabItem("Tabs")) {
                        SKIN_COLOR("Tab Bg", tabBg);
                        SKIN_COLOR("Tab Hover", tabBgHover);
                        SKIN_COLOR("Tab Active", tabBgActive);
                        SKIN_COLOR("Tab Border", tabBorder);
                        SKIN_COLOR("Tab Text", tabText);
                        SKIN_COLOR("Tab Text Act", tabTextActive);
                        SKIN_COLOR("Underline", tabUnderline);
                        g_gui.EndTabItem();
                    }

                    // Misc colors
                    if (g_gui.BeginTabItem("Misc")) {
                        g_gui.Label("Text:");
                        SKIN_COLOR("Primary", textPrimary);
                        SKIN_COLOR("Secondary", textSecondary);
                        SKIN_COLOR("Disabled", textDisabled);
                        g_gui.Separator();
                        SKIN_COLOR("Separator", separator);
                        g_gui.Separator();
                        g_gui.Label("Tooltip:");
                        SKIN_COLOR("Tooltip Bg", tooltipBg);
                        SKIN_COLOR("Tooltip Border", tooltipBorder);
                        SKIN_COLOR("Tooltip Text", tooltipText);
                        g_gui.EndTabItem();
                    }

                    // Metrics/Font sizes
                    if (g_gui.BeginTabItem("Metrics")) {
                        g_gui.Label("Font Sizes:");
                        if (g_gui.SliderFloat("Title Font", &g_editSkin.titleFontSize, 10.0f, 20.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Button Font", &g_editSkin.buttonFontSize, 10.0f, 20.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Widget Font", &g_editSkin.widgetFontSize, 8.0f, 20.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Editor Font", &g_editSkin.fontSize, 8.0f, 24.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("KeyBind Font", &g_editSkin.keyBindFontSize, 8.0f, 18.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Progress Font", &g_editSkin.progressBarFontSize, 8.0f, 18.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }

                        g_gui.Separator();
                        g_gui.Label("Widget Sizes:");
                        if (g_gui.SliderFloat("Widget Height", &g_editSkin.widgetHeight, 16.0f, 40.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Checkbox Size", &g_editSkin.checkboxSize, 12.0f, 28.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Slider Thumb", &g_editSkin.sliderThumbSize, 8.0f, 24.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }

                        g_gui.Separator();
                        g_gui.Label("Spacing:");
                        if (g_gui.SliderFloat("Widget Space", &g_editSkin.widgetSpacing, 2.0f, 16.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Widget Pad", &g_editSkin.widgetPadding, 2.0f, 16.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }

                        g_gui.Separator();
                        g_gui.Label("Window:");
                        if (g_gui.SliderFloat("Title Bar", &g_editSkin.titleBarHeight, 20.0f, 40.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Border Width", &g_editSkin.borderWidth, 1.0f, 6.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Border Radius", &g_editSkin.borderRadius, 0.0f, 16.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }
                        if (g_gui.SliderFloat("Scrollbar W", &g_editSkin.scrollbarWidth, 8.0f, 20.0f)) {
                            g_gui.SetSkin(g_editSkin);
                        }

                        g_gui.EndTabItem();
                    }

                    g_gui.EndTabBar();
                }

                #undef SKIN_COLOR

                g_gui.Separator();
                if (g_gui.Button("Reset to Preset", 120)) {
                    // Reload from current preset
                    switch (g_skinIndex) {
                        case 0: g_editSkin = D3D11GUI::CreateDarkSkin(); break;
                        case 1: g_editSkin = D3D11GUI::CreateLightSkin(); break;
                        case 2: g_editSkin = D3D11GUI::CreateBlueSkin(); break;
                        case 3: g_editSkin = D3D11GUI::CreateGamingSkin(); break;
                        case 4: g_editSkin = D3D11GUI::CreateHighContrastSkin(); break;
                        case 5: g_editSkin = D3D11GUI::CreateHelloKittySkin(); break;
                        case 6: g_editSkin = D3D11GUI::CreatePastelPinkSkin(); break;
                        case 7: g_editSkin = D3D11GUI::CreateKawaiiSkin(); break;
                        case 8: g_editSkin = D3D11GUI::CreateDraculaSkin(); break;
                        case 9: g_editSkin = D3D11GUI::CreateNordSkin(); break;
                        case 10: g_editSkin = D3D11GUI::CreateTokyoNightSkin(); break;
                        case 11: g_editSkin = D3D11GUI::CreateCatppuccinSkin(); break;
                        case 12: g_editSkin = D3D11GUI::CreateGruvboxSkin(); break;
                        case 13: g_editSkin = D3D11GUI::CreateOneDarkSkin(); break;
                        case 14: g_editSkin = D3D11GUI::CreateMonokaiSkin(); break;
                        case 15: g_editSkin = D3D11GUI::CreateSolarizedSkin(); break;
                        case 16: g_editSkin = D3D11GUI::CreateMaterialDarkSkin(); break;
                        case 17: g_editSkin = D3D11GUI::CreateAyuDarkSkin(); break;
                    }
                    g_gui.SetSkin(g_editSkin);
                }

                g_gui.EndWindow();
            }
        }

        // Performance stats window (rendered LAST so it's always on top)
        // Uses vertex usage from PREVIOUS frame (captured after flush)
        if (g_gui.BeginWindow("Performance", 10, 10, 280, 160)) {
            // FPS with color coding
            char fpsBuf[64];
            _snprintf_s(fpsBuf, sizeof(fpsBuf), "FPS: %.1f", g_currentFps);
            MinimalD3D11::Color fpsColor = g_currentFps >= 144 ? MinimalD3D11::Color(100, 255, 100, 255) :
                                           g_currentFps >= 60  ? MinimalD3D11::Color(255, 255, 100, 255) :
                                                                 MinimalD3D11::Color(255, 100, 100, 255);
            g_gui.LabelColored(fpsBuf, fpsColor);

            // Vertex buffer usage
            char vtxBuf[96];
            _snprintf_s(vtxBuf, sizeof(vtxBuf), "Vertices: %.2f%% (%u)", g_draw->GetVertexUsagePercent(), g_draw->GetLastFrameVertexCount());
            g_gui.Label(vtxBuf);

            // Editor stats
            char editorBuf[96];
            _snprintf_s(editorBuf, sizeof(editorBuf), "Lines: %d | Cursor: %d:%d",
                       g_editorBuffer.GetLineCount(),
                       g_editorBuffer.cursorLine + 1,
                       g_editorBuffer.cursorCol + 1);
            g_gui.Label(editorBuf);

            g_gui.Separator();
            g_gui.Label("ESC to exit | Drag to move");

            g_gui.EndWindow();
        }

        // End frame - renders all windows in Z-order
        g_gui.EndFrame();
        g_draw->Flush();

        // Present and sync to compositor refresh rate
        g_swap->Present(0, DXGI_PRESENT_ALLOW_TEARING);
        //DwmFlush();
    }

    // Cleanup
    g_draw->Shutdown();
    delete g_draw;

    if (g_swap) g_swap->Release();
    if (g_ctx) g_ctx->Release();
    if (g_device) g_device->Release();

    return 0;
}
