// ============================================================================
//                         ESP DEMO APPLICATION
//                    For Game Addon Development ONLY
// ============================================================================
//
// This demo showcases the D3D11ESP library features using the D3D11GUI
// configuration interface. This is intended for educational purposes only.
//
// NOT FOR USE IN ONLINE COMPETITIVE GAMES.
// Respect game Terms of Service and fair play.
//
// ============================================================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_5.h>
#include <dwmapi.h>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include "d3d11wlib.h"
#include "d3d11gui.h"
#include "d3d11esp.h"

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

// Drawing & GUI & ESP Context

static D3D11GUI::Context        g_gui;
static D3D11ESP::ESPContext     g_esp;

// Simulation state
static float g_time = 0.0f;
static float g_playerFacing = 0.0f;
static D3D11ESP::Vec2 g_playerWorldPos(0, 0);

// Demo data
struct DemoPlayer {
    std::string name;
    D3D11ESP::Vec2 worldPos;
    float facing;
    float health;
    float maxHealth;
    float mana;
    float maxMana;
    D3D11ESP::PlayerRelation relation;
};

struct DemoItem {
    std::string name;
    D3D11ESP::Vec2 worldPos;
    D3D11ESP::ItemRarity rarity;
};

static std::vector<DemoPlayer> g_demoPlayers;
static std::vector<DemoItem> g_demoItems;

// Convert world position to screen position (simple perspective for demo)
D3D11ESP::Vec2 WorldToScreen(const D3D11ESP::Vec2& worldPos, float screenW, float screenH) {
    float relX = worldPos.x - g_playerWorldPos.x;
    float relY = worldPos.y - g_playerWorldPos.y;

    // Rotate by player facing
    float cosA = cosf(-g_playerFacing);
    float sinA = sinf(-g_playerFacing);
    float rotX = relX * cosA - relY * sinA;
    float rotY = relX * sinA + relY * cosA;

    // Project to screen (simple perspective)
    float scale = 800.0f / (rotY + 100.0f);
    if (scale < 0.1f || rotY < -50.0f) return D3D11ESP::Vec2(-1000, -1000); // Behind camera

    float screenX = screenW / 2.0f + rotX * scale;
    float screenY = screenH / 2.0f - 50 * scale;

    return D3D11ESP::Vec2(screenX, screenY);
}

// Initialize demo data
void InitDemoData() {
    srand((unsigned int)time(nullptr));

    // Create demo players
    g_demoPlayers.clear();

    // MAIN TEST PLAYER - Centered on screen for inspection
    DemoPlayer pMain;
    pMain.name = "TestTarget";
    pMain.worldPos = D3D11ESP::Vec2(0, 6);  // Positioned to be centered vertically on screen
    pMain.facing = 3.14f;  // Facing towards player
    pMain.health = 65; pMain.maxHealth = 100;
    pMain.mana = 40; pMain.maxMana = 100;
    pMain.relation = D3D11ESP::PlayerRelation::Enemy;
    g_demoPlayers.push_back(pMain);

    // Create demo items - POSITIONED CLOSER for better visibility
    g_demoItems.clear();

    DemoItem i1;
    i1.name = "Health Potion";
    i1.worldPos = D3D11ESP::Vec2(5, 15);  // Closer
    i1.rarity = D3D11ESP::ItemRarity::Common;
    g_demoItems.push_back(i1);

    DemoItem i2;
    i2.name = "Rare Sword";
    i2.worldPos = D3D11ESP::Vec2(-8, 18);  // Closer
    i2.rarity = D3D11ESP::ItemRarity::Rare;
    g_demoItems.push_back(i2);

    DemoItem i3;
    i3.name = "Epic Staff of Flames";
    i3.worldPos = D3D11ESP::Vec2(12, 22);  // Closer
    i3.rarity = D3D11ESP::ItemRarity::Epic;
    g_demoItems.push_back(i3);

    DemoItem i4;
    i4.name = "Legendary Dragon Armor";
    i4.worldPos = D3D11ESP::Vec2(-15, 28);  // Closer
    i4.rarity = D3D11ESP::ItemRarity::Legendary;
    g_demoItems.push_back(i4);

    DemoItem i5;
    i5.name = "Quest: Ancient Scroll";
    i5.worldPos = D3D11ESP::Vec2(18, 32);  // Closer
    i5.rarity = D3D11ESP::ItemRarity::Quest;
    g_demoItems.push_back(i5);

    DemoItem i6;
    i6.name = "Junk: Broken Sword";
    i6.worldPos = D3D11ESP::Vec2(2, 12);  // Closer
    i6.rarity = D3D11ESP::ItemRarity::Junk;
    g_demoItems.push_back(i6);

    DemoItem i7;
    i7.name = "Mythic Orb of Power";
    i7.worldPos = D3D11ESP::Vec2(-10, 35);  // Closer
    i7.rarity = D3D11ESP::ItemRarity::Mythic;
    g_demoItems.push_back(i7);
}

// Update simulation
void UpdateSimulation(float deltaTime) {
    g_time += deltaTime;

    // Keep camera steady for inspection
    g_playerFacing = 0.0f;
}

// Feed ESP data
void FeedESPData(float screenW, float screenH) {
    // Set player state
    g_esp.SetPlayerState(g_playerWorldPos, g_playerFacing);

    // Add players
    for (const auto& p : g_demoPlayers) {
        D3D11ESP::Vec2 screenPos = WorldToScreen(p.worldPos, screenW, screenH);
        if (screenPos.x < 0 || screenPos.x > screenW) continue;

        float dist = p.worldPos.DistanceTo(g_playerWorldPos);
        // Box size based on perspective projection - closer = much bigger
        // At dist=2, size ~= 300px. At dist=20, size ~= 60px
        float boxWidth = 600.0f / (dist + 1.0f);
        float boxHeight = boxWidth * 2.2f;  // Player is taller than wide

        // Clamp to reasonable bounds
        boxWidth = fmaxf(20.0f, fminf(boxWidth, 400.0f));
        boxHeight = fmaxf(40.0f, fminf(boxHeight, 800.0f));

        // Center the box on the screen position (not above it)
        D3D11ESP::Rect box(screenPos.x - boxWidth/2, screenPos.y - boxHeight/2, boxWidth, boxHeight);

        g_esp.AddPlayer(box, p.name.c_str(), p.health, p.maxHealth, p.mana, p.maxMana, p.relation, dist, true);

        // Add to radar
        D3D11ESP::Vec2 relPos(p.worldPos.x - g_playerWorldPos.x, p.worldPos.y - g_playerWorldPos.y);
        MinimalD3D11::Color radarColor;
        switch (p.relation) {
            case D3D11ESP::PlayerRelation::Enemy: radarColor = MinimalD3D11::Color(255, 0, 0, 255); break;
            case D3D11ESP::PlayerRelation::Friendly: radarColor = MinimalD3D11::Color(0, 255, 0, 255); break;
            default: radarColor = MinimalD3D11::Color(255, 255, 0, 255); break;
        }
        g_esp.AddRadarBlip(relPos, radarColor, 5.0f, true, p.facing);
    }

    // Add items
    for (const auto& item : g_demoItems) {
        D3D11ESP::Vec2 screenPos = WorldToScreen(item.worldPos, screenW, screenH);
        if (screenPos.x < 0 || screenPos.x > screenW) continue;

        float dist = item.worldPos.DistanceTo(g_playerWorldPos);
        g_esp.AddItem(screenPos, item.name.c_str(), item.rarity, nullptr, dist, true);

        // Add to radar
        D3D11ESP::Vec2 relPos(item.worldPos.x - g_playerWorldPos.x, item.worldPos.y - g_playerWorldPos.y);
        g_esp.AddRadarBlip(relPos, MinimalD3D11::Color(255, 255, 255, 150), 3.0f, false);
    }
}

// Render ESP settings GUI
void RenderESPSettingsGUI() {
    auto& config = g_esp.GetConfig();

    // Main ESP Control Panel
    if (g_gui.BeginWindow("ESP Control Panel", 10, 10, 300, 500)) {

        g_gui.Switch("ESP Enabled", &config.globalEnabled);
        g_gui.SliderFloat("Global Alpha", &config.globalAlpha, 0.1f, 1.0f);
        g_gui.Switch("Draw Outlines", &config.drawOutlines);

        g_gui.Separator();

        // Tab bar for different sections
        if (g_gui.BeginTabBar("ESPTabs")) {

            // Player ESP Tab
            if (g_gui.BeginTabItem("Players")) {
                auto& pcfg = config.playerESP;

                g_gui.Switch("Player ESP", &pcfg.enabled);
                g_gui.Switch("Box Filled", &pcfg.boxFilled);
                g_gui.Switch("Show Head Dot", &pcfg.showHeadDot);

                g_gui.Separator();
                g_gui.Label("Box Style:");
                static int boxStyleIdx = 1;
                static const char* boxStyles[] = {"Full", "Corners", "Dashed", "Rounded", "None"};
                if (g_gui.ComboBox("Box Style", &boxStyleIdx, boxStyles, 5)) {
                    pcfg.boxStyle = (D3D11ESP::BoxStyle)boxStyleIdx;
                }

                g_gui.Separator();
                g_gui.Label("Name/Distance:");
                g_gui.Switch("Show Name", &pcfg.showName);
                g_gui.Switch("Show Distance", &pcfg.showDistance);
                g_gui.Switch("Distance With Name", &pcfg.distanceWithName);

                static int namePosIdx = 0;
                static const char* textPositions[] = {"Above Box", "Below Box", "Inside Top", "Inside Bottom", "Hidden"};
                if (g_gui.ComboBox("Name Pos", &namePosIdx, textPositions, 5)) {
                    pcfg.namePosition = (D3D11ESP::PlayerTextPosition)namePosIdx;
                }

                static int distPosIdx = 1;
                if (g_gui.ComboBox("Dist Pos", &distPosIdx, textPositions, 5)) {
                    pcfg.distancePosition = (D3D11ESP::PlayerTextPosition)distPosIdx;
                }

                g_gui.Separator();
                g_gui.Label("Health Bar:");
                g_gui.Switch("Show Health Bar", &pcfg.showHealthBar);
                g_gui.Switch("Show HP Text", &pcfg.showHealthText);

                static int hpBarPosIdx = 0;
                static const char* barPositions[] = {"Left", "Right", "Top", "Bottom", "Hidden"};
                if (g_gui.ComboBox("HP Bar Pos", &hpBarPosIdx, barPositions, 5)) {
                    pcfg.healthBarPosition = (D3D11ESP::BarPosition)hpBarPosIdx;
                }
                g_gui.SliderFloat("HP Bar Width", &pcfg.healthBarWidth, 2.0f, 12.0f);

                g_gui.Separator();
                g_gui.Label("Mana Bar:");
                g_gui.Switch("Show Mana Bar", &pcfg.showManaBar);

                static int manaBarPosIdx = 1;
                if (g_gui.ComboBox("Mana Bar Pos", &manaBarPosIdx, barPositions, 5)) {
                    pcfg.manaBarPosition = (D3D11ESP::BarPosition)manaBarPosIdx;
                }
                g_gui.SliderFloat("Mana Bar Width", &pcfg.manaBarWidth, 2.0f, 12.0f);

                g_gui.Separator();
                g_gui.Label("Snaplines:");
                g_gui.Switch("Show Snaplines", &pcfg.showSnaplines);

                static int snapOriginIdx = 1;
                static const char* snapOrigins[] = {"Top", "Center", "Bottom"};
                if (g_gui.ComboBox("Snap Origin", &snapOriginIdx, snapOrigins, 3)) {
                    pcfg.snaplineOrigin = (D3D11ESP::SnaplineOrigin)snapOriginIdx;
                }

                static int snapStyleIdx = 0;
                static const char* snapStyles[] = {"Solid", "Dashed"};
                if (g_gui.ComboBox("Snap Style", &snapStyleIdx, snapStyles, 2)) {
                    pcfg.snaplineStyle = (D3D11ESP::SnaplineStyle)snapStyleIdx;
                }

                g_gui.Separator();
                g_gui.Label("Filters:");
                g_gui.Switch("Show Friendly", &pcfg.showFriendly);
                g_gui.Switch("Show Enemy", &pcfg.showEnemy);
                g_gui.Switch("Show Neutral", &pcfg.showNeutral);

                g_gui.EndTabItem();
            }

            // Item ESP Tab
            if (g_gui.BeginTabItem("Items")) {
                auto& icfg = config.itemESP;

                g_gui.Switch("Item ESP", &icfg.enabled);
                g_gui.Switch("Show Distance", &icfg.showDistance);
                g_gui.Switch("Show Description", &icfg.showDescription);
                g_gui.Switch("Rarity Glow", &icfg.showRarityGlow);

                g_gui.Separator();
                g_gui.Label("Display Mode:");
                static int displayModeIdx = 0;
                static const char* displayModes[] = {"Full", "Name Only", "Icon Only", "Dot + Name", "Line to Name", "Line to Box", "Fancy Box", "Minimal"};
                if (g_gui.ComboBox("Mode", &displayModeIdx, displayModes, 8)) {
                    switch(displayModeIdx) {
                        case 0: icfg.displayMode = D3D11ESP::ItemDisplayMode::Full; break;
                        case 1: icfg.displayMode = D3D11ESP::ItemDisplayMode::NameOnly; break;
                        case 2: icfg.displayMode = D3D11ESP::ItemDisplayMode::IconOnly; break;
                        case 3: icfg.displayMode = D3D11ESP::ItemDisplayMode::DotWithName; break;
                        case 4: icfg.displayMode = D3D11ESP::ItemDisplayMode::LineToName; break;
                        case 5: icfg.displayMode = D3D11ESP::ItemDisplayMode::LineToBox; break;
                        case 6: icfg.displayMode = D3D11ESP::ItemDisplayMode::LineToFancyBox; break;
                        case 7: icfg.displayMode = D3D11ESP::ItemDisplayMode::Minimal; break;
                    }
                }

                // Anti-overlap toggle (works with any display mode)
                g_gui.Switch("Anti-Overlap", &icfg.enableAntiOverlap);
                if (icfg.enableAntiOverlap) {
                    g_gui.SliderFloat("Label Spacing", &icfg.minLabelSpacing, 15.0f, 50.0f);
                }

                g_gui.Separator();
                g_gui.Label("Distance Position:");
                static int distPosIdx = 1;
                static const char* distPositions[] = {"Above Name", "Below Name", "Below Icon", "After Name", "Hidden"};
                if (g_gui.ComboBox("Dist Pos", &distPosIdx, distPositions, 5)) {
                    switch(distPosIdx) {
                        case 0: icfg.distancePosition = D3D11ESP::DistancePosition::AboveName; break;
                        case 1: icfg.distancePosition = D3D11ESP::DistancePosition::BelowName; break;
                        case 2: icfg.distancePosition = D3D11ESP::DistancePosition::BelowIcon; break;
                        case 3: icfg.distancePosition = D3D11ESP::DistancePosition::AfterName; break;
                        case 4: icfg.distancePosition = D3D11ESP::DistancePosition::Hidden; break;
                    }
                }

                g_gui.Separator();
                g_gui.Label("Rarity Filters:");
                g_gui.Switch("Common", &icfg.showCommon);
                g_gui.Switch("Uncommon", &icfg.showUncommon);
                g_gui.Switch("Rare", &icfg.showRare);
                g_gui.Switch("Epic", &icfg.showEpic);
                g_gui.Switch("Legendary", &icfg.showLegendary);
                g_gui.Switch("Mythic", &icfg.showMythic);
                g_gui.Switch("Quest", &icfg.showQuest);
                g_gui.Switch("Junk", &icfg.showJunk);

                g_gui.Separator();
                g_gui.Label("Visual Settings:");
                g_gui.SliderFloat("Icon Size", &icfg.iconSize, 4.0f, 20.0f);
                g_gui.SliderFloat("Line Length", &icfg.lineLength, 30.0f, 150.0f);
                g_gui.SliderInt("Max Items", &icfg.maxVisibleItems, 5, 100);

                g_gui.EndTabItem();
            }

            // Radar Tab
            if (g_gui.BeginTabItem("Radar")) {
                auto& rcfg = config.radar;

                g_gui.Switch("Radar Enabled", &rcfg.enabled);
                g_gui.Switch("Circular", &rcfg.circular);
                g_gui.Switch("Show Background", &rcfg.showBackground);
                g_gui.Switch("Show Border", &rcfg.showBorder);
                g_gui.Switch("Show Cardinals", &rcfg.showCardinals);
                g_gui.Switch("Show Rings", &rcfg.showRings);
                g_gui.Switch("Rotate with Player", &rcfg.rotateWithPlayer);

                g_gui.Separator();
                g_gui.SliderFloat("Radar Size (px)", &rcfg.radius, 50.0f, 150.0f);
                g_gui.SliderFloat("Range (meters)", &rcfg.worldScale, 20.0f, 100.0f);
                g_gui.SliderFloat("Pos X", &rcfg.posX, 10.0f, 500.0f);
                g_gui.SliderFloat("Pos Y", &rcfg.posY, 10.0f, 500.0f);

                g_gui.EndTabItem();
            }

            // Crosshair Tab
            if (g_gui.BeginTabItem("Crosshair")) {
                auto& ccfg = config.crosshair;

                g_gui.Switch("Crosshair Enabled", &ccfg.enabled);
                g_gui.Switch("Outline", &ccfg.outline);
                g_gui.Switch("Center Dot", &ccfg.dot);
                g_gui.Switch("Hit Marker", &ccfg.showHitMarker);

                g_gui.Separator();
                g_gui.Label("Style:");
                static int crossStyleIdx = 0;
                static const char* crossStyles[] = {"Cross", "Dot", "Circle", "Circle+Dot", "Chevron", "Triangle", "T-Shape"};
                if (g_gui.ComboBox("Style", &crossStyleIdx, crossStyles, 7)) {
                    ccfg.style = (D3D11ESP::CrosshairStyle)crossStyleIdx;
                }

                g_gui.SliderFloat("Size", &ccfg.size, 5.0f, 30.0f);
                g_gui.SliderFloat("Gap", &ccfg.gap, 0.0f, 15.0f);
                g_gui.SliderFloat("Thickness", &ccfg.thickness, 1.0f, 5.0f);

                // Test hit marker button
                if (g_gui.Button("Test Hit Marker", 120)) {
                    g_esp.TriggerHitMarker(false);
                }
                if (g_gui.Button("Test Headshot", 120)) {
                    g_esp.TriggerHitMarker(true);
                }

                g_gui.EndTabItem();
            }

            // HUD Tab
            if (g_gui.BeginTabItem("HUD")) {
                g_gui.Label("Info Panel:");
                g_gui.Switch("Info Panel", &config.infoPanel.enabled);
                g_gui.Switch("Show FPS", &config.infoPanel.showFPS);
                g_gui.Switch("Show Player Count", &config.infoPanel.showPlayerCount);
                g_gui.Switch("Show Item Count", &config.infoPanel.showItemCount);
                g_gui.Switch("Show Coords", &config.infoPanel.showCoordinates);

                g_gui.Separator();
                g_gui.Label("Compass:");
                g_gui.Switch("Compass", &config.compass.enabled);
                g_gui.Switch("Show Degrees", &config.compass.showDegrees);
                g_gui.Switch("Show Cardinals", &config.compass.showCardinals);
                g_gui.SliderFloat("Width", &config.compass.width, 200.0f, 600.0f);

                g_gui.Separator();
                g_gui.Label("Kill Feed:");
                g_gui.Switch("Kill Feed", &config.killFeed.enabled);

                // Test kill feed
                if (g_gui.Button("Add Kill Entry", 120)) {
                    g_esp.AddKillFeedEntry("TestPlayer", "EnemyBot", "Rifle", rand() % 2 == 0, true);
                }

                g_gui.EndTabItem();
            }

            // Alerts Tab
            if (g_gui.BeginTabItem("Alerts")) {
                g_gui.Switch("Alerts Enabled", &config.alerts.enabled);
                g_gui.Switch("Fade In", &config.alerts.fadeIn);
                g_gui.Switch("Fade Out", &config.alerts.fadeOut);
                g_gui.Switch("Slide In", &config.alerts.slideIn);

                g_gui.Separator();
                g_gui.Label("Test Alerts:");
                if (g_gui.Button("Info Alert", 100)) {
                    g_esp.AddAlert("This is an info message", D3D11ESP::AlertType::Info);
                }
                if (g_gui.Button("Warning Alert", 100)) {
                    g_esp.AddAlert("Warning: Low health!", D3D11ESP::AlertType::Warning);
                }
                if (g_gui.Button("Danger Alert", 100)) {
                    g_esp.AddAlert("DANGER: Enemy nearby!", D3D11ESP::AlertType::Danger);
                }
                if (g_gui.Button("Success Alert", 100)) {
                    g_esp.AddAlert("Quest completed!", D3D11ESP::AlertType::Success);
                }

                g_gui.Separator();
                g_gui.Label("Threat Indicators:");
                g_gui.Switch("Threat Enabled", &config.threatIndicator.enabled);
                g_gui.Switch("Damage Flash", &config.threatIndicator.showDamageIndicator);
                g_gui.Switch("Threat Arrows", &config.threatIndicator.showArrows);

                if (g_gui.Button("Test Damage", 100)) {
                    g_esp.TriggerDamageIndicator(float(rand() % 628) / 100.0f);
                }

                g_gui.EndTabItem();
            }

            g_gui.EndTabBar();
        }

        g_gui.EndWindow();
    }

    // Preset selector
    if (g_gui.BeginWindow("Presets", 320, 10, 200, 280)) {
        // Helper to apply preset while preserving dpiScale
        auto applyPreset = [](D3D11ESP::ESPConfig newConfig) {
            float dpi = g_esp.GetConfig().dpiScale;
            newConfig.dpiScale = dpi;
            g_esp.SetConfig(newConfig);
        };

        if (g_gui.Button("Default", 150)) {
            applyPreset(D3D11ESP::CreateDefaultConfig());
        }
        if (g_gui.Button("Minimal", 150)) {
            applyPreset(D3D11ESP::CreateMinimalConfig());
        }
        if (g_gui.Button("Detailed", 150)) {
            applyPreset(D3D11ESP::CreateDetailedConfig());
        }
        if (g_gui.Button("Stream-Friendly", 150)) {
            applyPreset(D3D11ESP::CreateStreamFriendlyConfig());
        }
        g_gui.Separator();
        if (g_gui.Button("Clean Modern", 150)) {
            applyPreset(D3D11ESP::CreateCleanModernConfig());
        }
        if (g_gui.Button("Anti-Clutter", 150)) {
            applyPreset(D3D11ESP::CreateAntiClutterConfig());
        }
        if (g_gui.Button("Simple Dot", 150)) {
            applyPreset(D3D11ESP::CreateSimpleDotConfig());
        }
        if (g_gui.Button("PvP Focus", 150)) {
            applyPreset(D3D11ESP::CreatePvPConfig());
        }
        if (g_gui.Button("Loot Focus", 150)) {
            applyPreset(D3D11ESP::CreateLootFocusedConfig());
        }
        g_gui.EndWindow();
    }

    // Info window
    if (g_gui.BeginWindow("Info", 320, 300, 200, 100)) {
        g_gui.Label("ESP Demo Application");
        g_gui.Label("Press ESC to exit");
        g_gui.Label("Drag windows to move");
        g_gui.EndWindow();
    }
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Pass messages to GUI
    g_gui.ProcessMessage(msg, wParam, lParam);

    switch (msg) {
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

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    // Enable DPI awareness - ensures 1:1 pixel mapping regardless of Windows scaling
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // Get native screen resolution
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Register window class
    WNDCLASS wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ESPDemoWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClass(&wc);

    // Create borderless fullscreen window
    g_hwnd = CreateWindowEx(
        0,
        wc.lpszClassName,
        L"ESP Demo - For Authorized Addons Only",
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

    // Initialize GUI
    g_gui.Init(g_draw, g_hwnd);
    D3D11GUI::Skin skin = D3D11GUI::CreateDarkSkin();
    // Apply DPI scaling for fonts (96 DPI = 100% = 1.0 scale)
    skin.dpiScale = GetDpiForWindow(g_hwnd) / 96.0f;
    g_gui.SetSkin(skin);

    // Initialize ESP
    g_esp.Init(g_draw);

    // Enable some defaults for demo
    auto& config = g_esp.GetConfig();
    // Apply same DPI scaling for ESP fonts
    config.dpiScale = skin.dpiScale;
    config.radar.enabled = true;
    config.radar.posX = (float)screenWidth - 180.0f;
    config.radar.posY = (float)screenHeight - 180.0f;
    config.crosshair.enabled = true;
    config.infoPanel.enabled = true;
    config.infoPanel.posX = (float)screenWidth - 220.0f;
    config.infoPanel.posY = 10.0f;
    config.compass.enabled = true;
    config.killFeed.enabled = true;

    // Initialize demo data
    InitDemoData();

    // FPS tracking
    LARGE_INTEGER freq, startCounter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&startCounter);
    float lastTime = 0.0f;

    // Main loop
    MSG msg{};
    while (g_running) {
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

        // Update simulation
        UpdateSimulation(deltaTime);

        // Begin frame
        g_draw->BeginFrame(MinimalD3D11::Color(30, 35, 45, 255));
        g_gui.BeginFrame();

        float sw = g_draw->GetScreenWidth();
        float sh = g_draw->GetScreenHeight();

        // Update ESP screen size
        g_esp.SetScreenSize((int)sw, (int)sh);

        // Begin ESP frame
        g_esp.BeginFrame(deltaTime);

        // Feed ESP data
        FeedESPData(sw, sh);

        // Render ESP (before GUI so GUI is on top)
        g_esp.Render();

        // End ESP frame
        g_esp.EndFrame();

        // Render GUI
        RenderESPSettingsGUI();

        // End GUI frame
        g_gui.EndFrame();

        // Flush draw calls
        g_draw->Flush();

        // Present and sync to compositor refresh rate
        g_swap->Present(0, DXGI_PRESENT_ALLOW_TEARING);
        DwmFlush();
    }

    // Cleanup
    g_draw->Shutdown();
    delete g_draw;

    if (g_swap) g_swap->Release();
    if (g_ctx) g_ctx->Release();
    if (g_device) g_device->Release();

    return 0;
}
