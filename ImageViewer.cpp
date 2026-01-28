// ImageViewer.cpp - Minimal D3D11 Image Viewer using d3d11wlib.h
// Supports PNG/JPEG/BMP/WEBP/GIF (animated) via drag-drop or file dialog

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <fstream>
#include <vector>
#include <string>

#include "d3d11wlib.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")

// Globals
HWND g_hwnd = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swapChain = nullptr;

uint32_t g_textureId = 0;
uint32_t g_animatedId = 0;
bool g_isAnimated = false;
float g_imageWidth = 0;
float g_imageHeight = 0;

// Read file into memory
std::vector<uint8_t> ReadFile(const wchar_t* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return {};

    size_t size = (size_t)file.tellg();
    file.seekg(0);

    std::vector<uint8_t> data(size);
    file.read((char*)data.data(), size);
    return data;
}

// Check if file is GIF by extension
bool IsGifFile(const wchar_t* path) {
    size_t len = wcslen(path);
    if (len < 4) return false;
    return _wcsicmp(path + len - 4, L".gif") == 0;
}

// Load image from path
void LoadImage(const wchar_t* path) {
    // Clear previous and reset atlas for clean stats
    g_draw->ClearTextureAtlas();
    g_textureId = 0;
    g_animatedId = 0;
    g_isAnimated = false;
    g_imageWidth = 0;
    g_imageHeight = 0;

    std::vector<uint8_t> data = ReadFile(path);
    if (data.empty()) {
        MessageBoxW(g_hwnd, L"Failed to read file", L"Error", MB_ICONERROR);
        return;
    }

    if (IsGifFile(path)) {
        // Try animated first
        g_animatedId = g_draw->RegisterAnimatedTextureFromMemory(data.data(), data.size());
        if (g_animatedId && g_draw->GetAnimationFrameCount(g_animatedId) > 1) {
            g_isAnimated = true;
            g_draw->GetAnimatedTextureSize(g_animatedId, g_imageWidth, g_imageHeight);
        } else if (g_animatedId) {
            // Single frame GIF - treat as static
            g_draw->UnregisterAnimatedTexture(g_animatedId);
            g_animatedId = 0;
        }
    }

    if (!g_isAnimated) {
        g_textureId = g_draw->RegisterTextureFromMemory(data.data(), data.size());
        if (!g_textureId) {
            MessageBoxW(g_hwnd, L"Failed to decode image", L"Error", MB_ICONERROR);
            return;
        }
        g_draw->GetTextureSize(g_textureId, g_imageWidth, g_imageHeight);
    }

    // Update window title
    SetWindowTextW(g_hwnd, path);
}

// Open file dialog
void OpenFileDialog() {
    wchar_t filename[MAX_PATH] = {0};

    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.webp;*.tiff\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        LoadImage(filename);
    }
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_DROPFILES: {
        HDROP hDrop = (HDROP)wParam;
        wchar_t path[MAX_PATH];
        if (DragQueryFileW(hDrop, 0, path, MAX_PATH)) {
            LoadImage(path);
        }
        DragFinish(hDrop);
        return 0;
    }

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
        } else if (wParam == 'O' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            OpenFileDialog();
        } else if (wParam == VK_SPACE) {
            // Toggle pause for animated GIF
            if (g_isAnimated && g_animatedId) {
                static bool paused = false;
                paused = !paused;
                g_draw->SetAnimationPlaying(g_animatedId, !paused);
            }
        } else if (wParam == 'R') {
            // Reset animation
            if (g_isAnimated && g_animatedId) {
                g_draw->ResetAnimation(g_animatedId);
            }
        }
        return 0;

    case WM_LBUTTONDBLCLK:
        OpenFileDialog();
        return 0;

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

    D3D_FEATURE_LEVEL featureLevel;
    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        nullptr, 0, D3D11_SDK_VERSION,
        &scd, &g_swapChain, &g_device, &featureLevel, &g_context);

    if (FAILED(hr)) {
        // Try without flip model
        scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
            nullptr, 0, D3D11_SDK_VERSION,
            &scd, &g_swapChain, &g_device, &featureLevel, &g_context);
    }

    return SUCCEEDED(hr);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    // Get screen size
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);

    // Register window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"ImageViewerClass";
    RegisterClassExW(&wc);

    // Create fullscreen borderless window
    g_hwnd = CreateWindowExW(
        WS_EX_ACCEPTFILES,
        L"ImageViewerClass",
        L"Image Viewer - Drag & Drop or Ctrl+O to open, ESC to exit, Space to pause GIF",
        WS_POPUP | WS_VISIBLE,
        0, 0, screenW, screenH,
        nullptr, nullptr, hInstance, nullptr);

    if (!g_hwnd) return 1;

    // Initialize D3D11
    if (!InitD3D11(g_hwnd, screenW, screenH)) {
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

    // Load image from command line if provided
    if (lpCmdLine && *lpCmdLine) {
        // Remove quotes if present
        std::wstring path = lpCmdLine;
        if (path.front() == L'"') path = path.substr(1);
        if (path.back() == L'"') path.pop_back();
        LoadImage(path.c_str());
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

        // Begin frame
        g_draw->SetShapeAntialiasing(true);
        g_draw->SetTextAntialiasing(false);
        g_draw->SetTextPixelSnapping(true);
        //g_draw->SetShapeAntialiasing(true);

        g_draw->BeginFrame(MinimalD3D11::Color(30, 30, 30));

        // Draw image centered
        if (g_isAnimated && g_animatedId) {
            // Calculate centered position with aspect ratio preserved
            float scale = 1.0f;
            if (g_imageWidth > screenW * 0.9f || g_imageHeight > screenH * 0.9f) {
                float scaleX = (screenW * 0.9f) / g_imageWidth;
                float scaleY = (screenH * 0.9f) / g_imageHeight;
                scale = (scaleX < scaleY) ? scaleX : scaleY;
            }

            float drawW = g_imageWidth * scale;
            float drawH = g_imageHeight * scale;
            float drawX = (screenW - drawW) / 2.0f;
            float drawY = (screenH - drawH) / 2.0f;

            g_draw->DrawAnimatedTexture(g_animatedId, drawX, drawY, drawW, drawH, deltaTime);
        } else if (g_textureId) {
            // Calculate centered position with aspect ratio preserved (use 60% of screen for main image)
            float scale = 1.0f;
            if (g_imageWidth > screenW * 0.6f || g_imageHeight > screenH * 0.6f) {
                float scaleX = (screenW * 0.6f) / g_imageWidth;
                float scaleY = (screenH * 0.6f) / g_imageHeight;
                scale = (scaleX < scaleY) ? scaleX : scaleY;
            }

            float drawW = g_imageWidth * scale;
            float drawH = g_imageHeight * scale;
            float drawX = (screenW - drawW) / 2.0f;
            float drawY = (screenH - drawH) / 2.0f - 80;  // Offset up to make room for icons

            // Draw main image
            g_draw->DrawTexture(g_textureId, drawX, drawY, drawW, drawH);

            // === MASK DEMO: Using images as colorable icons ===
            // Icon size (64x64 or proportional)
            float iconSize = 68.0f;
            float iconH = iconSize;
            float iconW = iconSize * (g_imageWidth / g_imageHeight);  // Preserve aspect ratio
            if (iconW > iconSize) { iconW = iconSize; iconH = iconSize * (g_imageHeight / g_imageWidth); }

            float iconY = drawY + drawH + 40;  // Below main image
            float startX = screenW / 2.0f - (iconW * 3 + 60) / 2.0f;  // Center the row

            // Label
            g_draw->DrawText("Mask Demo (image as colorable icon):", startX - 20, iconY - 25, "Segoe UI", 14,
                           MinimalD3D11::Color(200, 200, 200));

            // Icon 1: White background + red mask (alpha)
            
            g_draw->DrawMaskAlpha(g_textureId, startX, iconY, iconW, iconH,
                MinimalD3D11::Color(210, 0, 0, 255));      // Black fill
                
            

            // Icon 2: Black background + cyan mask (alpha)
            float x2 = startX + iconW + 30;
            g_draw->DrawRect(x2, iconY, iconW, iconH, MinimalD3D11::Color(0, 0, 0));
            g_draw->DrawMaskAlpha(g_textureId, x2, iconY, iconW, iconH, MinimalD3D11::Color(255, 255, 255));
            g_draw->DrawText("Alpha\nCyan", x2, iconY + iconH + 5, "Segoe UI", 11, MinimalD3D11::Color(150, 150, 150));

            // Icon 3: White background + green mask (luminance - uses brightness as alpha)
            float x3 = x2 + iconW + 30;
            g_draw->DrawRect(x3, iconY, iconW, iconH, MinimalD3D11::Color(255, 255, 255));
            g_draw->DrawMaskLuminance(g_textureId, x3, iconY, iconW, iconH, MinimalD3D11::Color(50, 200, 50));
            g_draw->DrawText("Luma\nGreen", x3, iconY + iconH + 5, "Segoe UI", 11, MinimalD3D11::Color(150, 150, 150));
        } else {
            // Draw instructions
            g_draw->DrawText("Drag & Drop an image or press Ctrl+O to open",
                           screenW/2.0f - 200, screenH/2.0f - 20, "Segoe UI", 20,
                           MinimalD3D11::Color(150, 150, 150));
            g_draw->DrawText("ESC to exit | Space to pause GIF | R to reset animation",
                           screenW/2.0f - 220, screenH/2.0f + 20, "Segoe UI", 16,
                           MinimalD3D11::Color(100, 100, 100));
        }

        // Draw stats (top left)
        char statsBuffer[512];
        float textAtlas = g_draw->GetTextAtlasUsagePercent();
        float texAtlas = g_draw->GetTextureAtlasUsagePercent();
        float vertices = g_draw->GetVertexUsagePercent();
        uint32_t vertCount = g_draw->GetLastFrameVertexCount();
        uint32_t texCount = g_draw->GetTextureCount();
        uint32_t animCount = g_draw->GetAnimatedTextureCount();

        snprintf(statsBuffer, sizeof(statsBuffer),
            "Text Atlas: %.1f%%\n"
            "Texture Atlas: %.1f%%\n"
            "Vertices: %u (%.2f%%)\n"
            "Textures: %u | Animated: %u\n"
            "Image: %.0fx%.0f%s",
            textAtlas, texAtlas, vertCount, vertices,
            texCount, animCount,
            g_imageWidth, g_imageHeight,
            g_isAnimated ? " (animated)" : "");

        // Background for readability
        g_draw->DrawRect(8, 8, 220, 95, MinimalD3D11::Color(0, 0, 0, 180));
        g_draw->DrawText(statsBuffer, 12, 12, "Consolas", 14, MinimalD3D11::Color(0, 255, 128));

        // Flush and present
        g_draw->Flush();
        g_swapChain->Present(1, 0);  // VSync on
    }

    // Cleanup
    g_draw->Shutdown();
    delete g_draw;
    g_draw = nullptr;
    if (g_swapChain) g_swapChain->Release();
    if (g_context) g_context->Release();
    if (g_device) g_device->Release();

    CoUninitialize();
    return 0;
}
