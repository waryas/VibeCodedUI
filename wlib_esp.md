# WLib ESP - D3D11 ESP Overlay & Level Geometry System

A comprehensive extension library for WLib providing ESP (Extra Sensory Perception) overlay functionality including player/item ESP, radar, crosshair, compass, kill feed, threat indicators, skeleton rendering, and BVH-accelerated level geometry with visibility checking.

## Table of Contents

- [Features](#features)
- [Requirements](#requirements)
- [Quick Start](#quick-start)
- [API Reference](#api-reference)
  - [ESPContext - Main Class](#espcontext---main-class)
  - [Configuration System](#configuration-system)
  - [World-to-Screen Callbacks](#world-to-screen-callbacks)
  - [Item ESP](#item-esp)
  - [Player ESP](#player-esp)
  - [Radar System](#radar-system)
  - [Crosshair System](#crosshair-system)
  - [Compass System](#compass-system)
  - [Alert System](#alert-system)
  - [Kill Feed](#kill-feed)
  - [Threat Indicators](#threat-indicators)
  - [Tracer System](#tracer-system)
  - [Skeleton ESP](#skeleton-esp)
  - [Waypoints](#waypoints)
  - [Color Palette](#color-palette)
  - [Vector & Rect Types](#vector--rect-types)
  - [Level Geometry System](#level-geometry-system)
  - [BVH & Visibility Checking](#bvh--visibility-checking)
- [Enumerations](#enumerations)
- [Constants](#constants)
- [Performance Tips](#performance-tips)

---

## Features

### ESP Overlay System
- **ESPContext Class**: Unified rendering context for all ESP elements
- **Item ESP**: 11 display modes including clustering, FOV stacking, anti-overlap
- **Player ESP**: Configurable boxes, health/mana bars, names, snaplines, skeleton rendering
- **Radar**: Circular/square mini-map with blips, cardinal markers, rotation support
- **Crosshair**: 8 styles with dynamic spread, hit markers, outlines
- **Compass**: Horizontal bearing display with waypoint markers
- **Kill Feed**: Scrolling kill notifications with weapon icons
- **Alerts**: Animated notification system with multiple positions
- **Threat Indicators**: Directional damage and proximity warnings
- **Tracers**: Projectile trails and grenade arc prediction

### Level Geometry System
- **BVH Acceleration**: SAH-based Bounding Volume Hierarchy for O(log n) ray queries
- **9 Primitive Types**: AABB, Sphere, OBB, Capsule, Cylinder, Wedge, Cone, Plane, ConvexHull
- **Visibility Checking**: Line-of-sight queries for occlusion testing
- **Debug Visualization**: Wireframe rendering of all geometry

### Technical Features
- **Zero Allocation**: Fixed-size arrays, no heap allocation per frame
- **3D World API**: Automatic W2S projection for all ESP elements
- **DPI Scaling**: Configurable scale factor for high-DPI displays
- **Batched Rendering**: Single draw call integration with WLib

---

## Requirements

- Windows OS
- Direct3D 11 capable GPU
- WLib (d3d11wlib.h) - parent library
- C++11 or later

---

## Quick Start

```cpp
#include "d3d11wlib.h"
#include "d3d11esp.h"

MinimalD3D11::Context draw;
D3D11ESP::ESPContext esp;

// World-to-Screen callback
bool MyW2S(const D3D11ESP::Vec3& world, D3D11ESP::Vec2& screen, void* userData) {
    // Your game's projection implementation
    return true;
}

// Initialize
draw.Init(device, context, swapChain);
esp.Init(&draw);
esp.SetWorld2Screen(MyW2S, nullptr, nullptr, nullptr);
esp.SetScreenSize(1920, 1080);

// Configure
esp.GetConfig().itemESP.enabled = true;
esp.GetConfig().playerESP.enabled = true;
esp.GetConfig().radar.enabled = true;

// Main loop
while (running) {
    draw.BeginFrame();
    esp.BeginFrame(deltaTime);

    // Set player state for radar/compass
    esp.SetPlayerState3D(playerWorldPos, playerYawAngle);

    // Add items (3D world positions - auto-projected)
    esp.AddItem3D(itemWorldPos, "Health Potion", D3D11ESP::ItemRarity::Uncommon);

    // Add players (3D world positions with bounding box)
    esp.AddPlayer3D(enemyWorldPos, D3D11ESP::Vec3(0.6f, 1.8f, 0.6f),
                    "EnemyPlayer", 75, 100, 50, 100,
                    D3D11ESP::PlayerRelation::Enemy);

    // Add radar blips
    esp.AddRadarBlip3D(enemyWorldPos, MinimalD3D11::Color(255, 0, 0), 4.0f, true);

    // Render all ESP
    esp.Render();
    esp.EndFrame();

    draw.Flush();
    swapChain->Present(1, 0);
}
```

---

## API Reference

### ESPContext - Main Class

The central class for all ESP rendering operations.

```cpp
class ESPContext {
public:
    // Initialization
    bool Init(MinimalD3D11::Context* context);
    void SetScreenSize(int width, int height);

    // World-to-Screen setup
    void SetWorld2Screen(W2SFunc w2sFunc, W2SInitFunc initFunc = nullptr,
                        W2SBoxFunc boxFunc = nullptr, void* userData = nullptr);
    bool HasWorld2Screen() const;
    bool WorldToScreen(const Vec3& worldPos, Vec2& outScreen) const;

    // Level geometry for skeleton occlusion
    void SetLevelGeometry(const LevelGeometry* level, const Vec3& cameraPos);
    void ClearLevelGeometry();

    // Configuration access
    ESPConfig& GetConfig();
    ItemESPConfig& GetItemConfig();
    PlayerESPConfig& GetPlayerConfig();
    RadarConfig& GetRadarConfig();
    CrosshairConfig& GetCrosshairConfig();
    ESPColorPalette& GetColors();

    // Frame management
    void BeginFrame(float deltaTime = 0.016f);
    void EndFrame();
    void Render();

    // Player state (for radar/compass)
    void SetPlayerState(const Vec2& worldPos, float facingAngle);
    void SetPlayerState3D(const Vec3& worldPos, float facingAngle);
};
```

---

### Configuration System

#### `struct ESPConfig`

Master configuration containing all sub-configurations.

```cpp
struct ESPConfig {
    ItemESPConfig itemESP;
    PlayerESPConfig playerESP;
    WorldESPConfig worldESP;
    RadarConfig radar;
    CrosshairConfig crosshair;
    InfoPanelConfig infoPanel;
    AlertConfig alerts;
    ThreatIndicatorConfig threatIndicator;
    TracerConfig tracers;
    CompassConfig compass;
    KillFeedConfig killFeed;
    ESPColorPalette colors;

    // Global settings
    bool globalEnabled = true;
    float globalAlpha = 1.0f;
    bool respectOcclusion = true;
    bool drawOutlines = true;
    float outlineThickness = 1.0f;
    float dpiScale = 1.0f;
    int updateRate = 60;
};
```

---

### World-to-Screen Callbacks

```cpp
// Basic W2S - converts 3D world position to 2D screen
using W2SFunc = bool(*)(const Vec3& worldPos, Vec2& outScreen, void* userData);

// Init callback - called once per BeginFrame for caching matrices
using W2SInitFunc = void(*)(void* userData);

// Box callback - converts 3D position + bounds to screen Rect
using W2SBoxFunc = bool(*)(const Vec3& worldPos, const Vec3& bounds, Rect& outBox, void* userData);
```

**Example W2S Implementation:**
```cpp
bool MyW2S(const D3D11ESP::Vec3& world, D3D11ESP::Vec2& screen, void* userData) {
    GameCamera* cam = (GameCamera*)userData;
    Vector4 clip = cam->viewProjMatrix * Vector4(world.x, world.y, world.z, 1.0f);

    if (clip.w <= 0.0f) return false;  // Behind camera

    float invW = 1.0f / clip.w;
    screen.x = (clip.x * invW * 0.5f + 0.5f) * screenWidth;
    screen.y = (1.0f - (clip.y * invW * 0.5f + 0.5f)) * screenHeight;
    return true;
}
```

---

### Item ESP

#### Configuration

```cpp
struct ItemESPConfig {
    bool enabled = true;

    // Display mode
    ItemDisplayMode displayMode = ItemDisplayMode::Full;
    bool showName = true;
    bool showDescription = false;
    bool showDistance = true;
    bool showRarityGlow = true;
    bool showIcon = true;

    // Anti-clutter
    float maxDisplayDistance = 100.0f;
    float fadeStartDistance = 80.0f;
    float clusterRadius = 30.0f;
    int maxVisibleItems = 50;
    bool prioritizeByRarity = true;
    bool prioritizeByDistance = true;

    // Anti-overlap
    bool enableAntiOverlap = false;
    float minLabelSpacing = 25.0f;

    // FOV Stacking (group distant same-name items)
    bool enableFOVStacking = false;
    float fovStackAngle = 5.0f;
    float fovStackMinDistance = 50.0f;

    // Visual settings
    float iconSize = 8.0f;
    float fontSize = 12.0f;
    float boxPadding = 4.0f;

    // Rarity filters
    bool showCommon = true;
    bool showUncommon = true;
    bool showRare = true;
    bool showEpic = true;
    bool showLegendary = true;
    bool showMythic = true;
    bool showQuest = true;
    bool showJunk = false;
};
```

#### Adding Items

```cpp
// 2D screen position (manual W2S)
void AddItem(const Vec2& screenPos, const char* name,
             ItemRarity rarity = ItemRarity::Common,
             const char* description = nullptr,
             float worldDistance = 0.0f,
             bool isVisible = true,
             uint32_t itemId = 0);

// 3D world position (auto W2S)
bool AddItem3D(const Vec3& worldPos, const char* name,
               ItemRarity rarity = ItemRarity::Common,
               const char* description = nullptr,
               uint32_t itemId = 0);

// Direct access (zero-copy)
ItemData* AddItemDirect();
```

#### Item Display Modes

| Mode | Description |
|------|-------------|
| `Full` | Always show full info (name, description, box) |
| `NameOnly` | Only show item name |
| `IconOnly` | Only show icon/dot |
| `LineToName` | Draw line from item position to name |
| `LineToBox` | Draw line from item to info box |
| `LineToFancyBox` | Line to rounded gradient box with styled text |
| `Clustered` | Group nearby items into clusters |
| `DistanceBased` | Show more detail for closer items |
| `OnHover` | Show full info only when looking at item |
| `Minimal` | Bare minimum - just a dot |
| `DotWithName` | Simple dot + centered name above |

#### Item Rarity

| Rarity | Default Color |
|--------|---------------|
| `Common` | Gray-white (200, 200, 200) |
| `Uncommon` | Green (30, 255, 30) |
| `Rare` | Blue (30, 144, 255) |
| `Epic` | Purple (163, 53, 238) |
| `Legendary` | Orange (255, 128, 0) |
| `Mythic` | Red (255, 0, 0) |
| `Quest` | Yellow (255, 255, 0) |
| `Junk` | Dark gray (128, 128, 128) |
| `Custom` | User-defined |

---

### Player ESP

#### Configuration

```cpp
struct PlayerESPConfig {
    bool enabled = true;

    // Box settings
    BoxStyle boxStyle = BoxStyle::Corners;
    float boxThickness = 2.0f;
    float cornerLength = 10.0f;
    bool boxFilled = false;
    float boxFillAlpha = 0.2f;

    // Name settings
    bool showName = true;
    PlayerTextPosition namePosition = PlayerTextPosition::AboveBox;
    float nameOffset = 4.0f;
    float fontSize = 12.0f;

    // Distance settings
    bool showDistance = true;
    PlayerTextPosition distancePosition = PlayerTextPosition::BelowBox;
    bool distanceWithName = false;

    // Health bar
    bool showHealthBar = true;
    BarPosition healthBarPosition = BarPosition::Left;
    float healthBarWidth = 4.0f;
    bool healthColorByValue = true;

    // Mana bar
    bool showManaBar = true;
    BarPosition manaBarPosition = BarPosition::Right;
    float manaBarWidth = 3.0f;

    // Skeleton ESP
    bool showSkeleton = false;
    float skeletonThickness = 1.0f;

    // Skeleton occlusion (per-bone visibility checking)
    bool skeletonOcclusion = false;                 // Enable per-bone visibility checking
    Color skeletonVisibleColor = Color(255, 255, 255, 255);  // Color when bone is visible
    Color skeletonOccludedColor = Color(255, 100, 100, 80);  // Color when bone is occluded
    bool skeletonHideFullyOccluded = false;         // Don't render bones where both joints are occluded

    // Head indicator
    bool showHeadDot = false;
    float headDotSize = 4.0f;

    // Snaplines
    bool showSnaplines = false;
    SnaplineOrigin snaplineOrigin = SnaplineOrigin::Center;
    SnaplineStyle snaplineStyle = SnaplineStyle::Solid;

    // Filters
    bool showFriendly = true;
    bool showEnemy = true;
    bool showNeutral = true;
    bool showSelf = false;
    float maxDisplayDistance = 500.0f;
};
```

#### Adding Players

```cpp
// 2D screen box (manual W2S)
void AddPlayer(const Rect& screenBox, const char* name,
               float currentHealth, float maxHealth,
               float currentMana = 0, float maxMana = 0,
               PlayerRelation relation = PlayerRelation::Neutral,
               float worldDistance = 0.0f, bool isVisible = true);

// 3D world position with bounds (auto W2S)
bool AddPlayer3D(const Vec3& worldPos, const Vec3& bounds, const char* name,
                 float currentHealth, float maxHealth,
                 float currentMana = 0, float maxMana = 0,
                 PlayerRelation relation = PlayerRelation::Neutral);

// Direct access (zero-copy)
PlayerData* AddPlayerDirect();
```

#### Player Box Styles

| Style | Description |
|-------|-------------|
| `Full` | Complete rectangle |
| `Corners` | Only corner brackets |
| `Dashed` | Dashed lines |
| `Rounded` | Rounded corners |
| `None` | No box, just other elements |

#### Player Relations

| Relation | Default Color |
|----------|---------------|
| `Friendly` | Green (0, 255, 0) |
| `Enemy` | Red (255, 0, 0) |
| `Neutral` | Yellow (255, 255, 0) |
| `Self` | Deep sky blue (0, 191, 255) |

---

### Radar System

#### Configuration

```cpp
struct RadarConfig {
    bool enabled = true;

    // Position and size
    float posX = 20.0f;
    float posY = 20.0f;
    float radius = 80.0f;
    float worldScale = 50.0f;  // World units at radar edge

    // Visual style
    bool circular = true;
    bool showBackground = true;
    bool showBorder = true;
    bool showCardinals = true;  // N/S/E/W markers
    bool showRings = true;
    int ringCount = 3;
    bool showCrosshair = true;
    bool rotateWithPlayer = true;

    // Blip settings
    float playerBlipSize = 4.0f;
    float itemBlipSize = 3.0f;
    float selfBlipSize = 5.0f;
    bool showBlipDirections = true;
    bool fadeDistantBlips = true;
};
```

#### Adding Radar Blips

```cpp
// 2D relative position (from player)
void AddRadarBlip(const Vec2& worldPos, const MinimalD3D11::Color& color,
                  float size = 4.0f, bool isPlayer = false, float facingAngle = 0.0f);

// 3D world position (auto-converts to relative)
void AddRadarBlip3D(const Vec3& worldPos, const MinimalD3D11::Color& color,
                    float size = 4.0f, bool isPlayer = false, float facingAngle = 0.0f);
```

---

### Crosshair System

#### Configuration

```cpp
struct CrosshairConfig {
    bool enabled = false;

    CrosshairStyle style = CrosshairStyle::Cross;
    float size = 10.0f;
    float thickness = 2.0f;
    float gap = 4.0f;
    bool outline = true;
    float outlineThickness = 1.0f;
    bool dot = false;
    float dotSize = 2.0f;

    // Dynamic crosshair
    bool dynamicSpread = false;
    float spreadMultiplier = 1.0f;
    float currentSpread = 0.0f;

    // Hit marker
    bool showHitMarker = false;
    float hitMarkerSize = 15.0f;
    float hitMarkerDuration = 0.3f;
};
```

#### Crosshair Styles

| Style | Description |
|-------|-------------|
| `Cross` | Simple + shape |
| `Dot` | Single dot |
| `Circle` | Circle outline |
| `CircleDot` | Circle with center dot |
| `Chevron` | V shape pointing up |
| `Triangle` | Triangle pointer |
| `TShape` | T shape |
| `Custom` | User-defined lines |

#### Hit Marker

```cpp
void TriggerHitMarker(bool headshot = false);
```

---

### Compass System

#### Configuration

```cpp
struct CompassConfig {
    bool enabled = false;

    float posY = 30.0f;
    float width = 400.0f;
    float height = 30.0f;
    float fieldOfView = 180.0f;

    bool showBackground = true;
    bool showBorder = true;
    bool showDegrees = true;
    int degreeInterval = 15;
    bool showCardinals = true;
    bool showMarkers = true;
};
```

---

### Alert System

#### Configuration

```cpp
struct AlertConfig {
    bool enabled = true;

    AlertPosition position = AlertPosition::TopCenter;
    float maxWidth = 400.0f;
    float padding = 12.0f;
    float spacing = 8.0f;
    float defaultDuration = 3.0f;
    int maxVisibleAlerts = 5;

    // Animation
    bool fadeIn = true;
    bool fadeOut = true;
    bool slideIn = true;
    float animationSpeed = 5.0f;
};
```

#### Alert Types

| Type | Default Color |
|------|---------------|
| `Info` | Blue (100, 180, 255) |
| `Warning` | Orange (255, 180, 0) |
| `Danger` | Red (255, 60, 60) |
| `Success` | Green (60, 255, 60) |
| `Custom` | User-defined |

#### Alert Positions

`TopCenter`, `TopLeft`, `TopRight`, `BottomCenter`, `BottomLeft`, `BottomRight`, `Center`

#### Adding Alerts

```cpp
void AddAlert(const char* message, AlertType type = AlertType::Info, float duration = 0.0f);
```

---

### Kill Feed

#### Configuration

```cpp
struct KillFeedConfig {
    bool enabled = false;

    float posX = -10.0f;  // Negative = from right edge
    float posY = 10.0f;
    float width = 300.0f;

    int maxEntries = 5;
    float entryDuration = 5.0f;
    float entryHeight = 24.0f;
    bool fadeOut = true;
    bool slideIn = true;

    bool showWeaponIcon = true;
    bool showHeadshotIcon = true;
};
```

#### Adding Kill Feed Entries

```cpp
void AddKillFeedEntry(const char* killer, const char* victim,
                      const char* weapon = nullptr,
                      bool headshot = false, bool isSelf = false);
```

---

### Threat Indicators

#### Configuration

```cpp
struct ThreatIndicatorConfig {
    bool enabled = false;

    // Arrow settings
    bool showArrows = true;
    float arrowDistance = 50.0f;
    float arrowSize = 20.0f;
    float arrowThickness = 3.0f;
    bool arrowFade = true;

    // Damage indicator
    bool showDamageIndicator = true;
    float damageFlashDuration = 0.5f;
    float damageFlashAlpha = 0.3f;
    bool directionalDamage = true;

    // Proximity warning
    bool showProximityWarning = true;
    float proximityThreshold = 20.0f;
    bool pulseEffect = true;
};
```

#### Adding Threats

```cpp
// Manual angle/distance
void AddThreat(float angle, float distance, float intensity = 1.0f);

// 3D world position (auto-calculates angle)
void AddThreat3D(const Vec3& attackerWorldPos, float intensity = 1.0f);

// Trigger damage flash
void TriggerDamageIndicator(float fromAngle);
```

---

### Tracer System

#### Configuration

```cpp
struct TracerConfig {
    bool enabled = false;

    // Projectile tracers
    bool showProjectiles = true;
    float projectileTrailLength = 50.0f;
    float projectileThickness = 2.0f;
    bool projectileFade = true;

    // Grenade arcs
    bool showGrenadeArc = true;
    int arcSegments = 20;
    float arcThickness = 2.0f;
    bool showLandingMarker = true;
    float landingMarkerSize = 15.0f;

    // Aim prediction
    bool showAimPrediction = false;
    float predictionTime = 1.0f;
    bool showLeadIndicator = false;
};
```

#### Adding Projectiles

```cpp
// 2D screen positions
void AddProjectile(const Vec2& start, const Vec2& end, const MinimalD3D11::Color& color);

// 3D world positions (auto W2S)
bool AddProjectile3D(const Vec3& startWorld, const Vec3& endWorld, const MinimalD3D11::Color& color);
```

---

### Skeleton ESP

#### Data Structures

```cpp
struct BoneJoint {
    Vec2 screenPos;
    Vec3 worldPos;
    bool isVisible = true;
    bool hasWorldPos = false;
};

struct SkeletonConnection {
    int jointA;
    int jointB;
};

struct SkeletonData {
    BoneJoint joints[MAX_SKELETON_JOINTS];      // Up to 32 joints
    SkeletonConnection connections[MAX_SKELETON_CONNECTIONS]; // Up to 48 connections
    int jointCount = 0;
    int connectionCount = 0;
    MinimalD3D11::Color color;
};
```

#### Adding Skeletons

```cpp
// Direct access (zero-copy, recommended)
SkeletonData* AddSkeletonDirect();

// Copy
void AddSkeleton(const SkeletonData& skeleton);
```

**Example:**
```cpp
D3D11ESP::SkeletonData* skel = esp.AddSkeletonDirect();
if (skel) {
    skel->color = MinimalD3D11::Color(255, 255, 255);

    // Add joints (projected from 3D)
    for (int i = 0; i < boneCount; i++) {
        D3D11ESP::Vec2 screenPos;
        if (MyW2S(bones[i].worldPos, screenPos, nullptr)) {
            skel->joints[skel->jointCount].screenPos = screenPos;
            skel->joints[skel->jointCount].worldPos = bones[i].worldPos;  // For occlusion
            skel->joints[skel->jointCount].hasWorldPos = true;            // Enable occlusion check
            skel->joints[skel->jointCount].isVisible = true;
            skel->jointCount++;
        }
    }

    // Define connections
    skel->connections[0] = {0, 1};  // Head to neck
    skel->connections[1] = {1, 2};  // Neck to spine
    skel->connectionCount = 2;
}
```

#### Skeleton Occlusion

Per-bone visibility checking renders visible bones in one color and occluded bones in another.

**Setup:**
```cpp
// Set level geometry and camera position each frame
esp.SetLevelGeometry(&levelGeometry, cameraWorldPos);

// Enable occlusion in config
esp.GetPlayerConfig().skeletonOcclusion = true;
esp.GetPlayerConfig().skeletonVisibleColor = MinimalD3D11::Color(0, 255, 0, 255);   // Green when visible
esp.GetPlayerConfig().skeletonOccludedColor = MinimalD3D11::Color(255, 0, 0, 80);   // Red/transparent when occluded
esp.GetPlayerConfig().skeletonHideFullyOccluded = false;  // Set true to hide fully-occluded bones
```

**Requirements:**
- `BoneJoint::worldPos` must be set for each joint
- `BoneJoint::hasWorldPos` must be `true`
- `LevelGeometry` must be built with `Build()`
- Call `SetLevelGeometry()` each frame with current camera position

**Performance:** Uses `LevelGeometry::IsVisible()` per joint endpoint. Early exits when:
- Occlusion disabled or no LevelGeometry set
- Joint doesn't have world position (`hasWorldPos = false`)
- Joint is off-screen (`isVisible = false`)

---

### Waypoints

#### Adding Waypoints

```cpp
// 2D screen position
void AddWaypoint(const Vec2& screenPos, const char* name,
                 const MinimalD3D11::Color& color, float worldDistance = 0.0f);

// 3D world position (auto W2S)
bool AddWaypoint3D(const Vec3& worldPos, const char* name, const MinimalD3D11::Color& color);
```

---

### Color Palette

```cpp
struct ESPColorPalette {
    // Item rarity colors
    Color rarityCommon, rarityUncommon, rarityRare, rarityEpic;
    Color rarityLegendary, rarityMythic, rarityQuest, rarityJunk;

    // Player colors
    Color playerBoxFriendly, playerBoxEnemy, playerBoxNeutral, playerBoxSelf;

    // Health/Mana
    Color healthHigh, healthMedium, healthLow, healthBackground;
    Color manaFull, manaBackground;

    // General
    Color textPrimary, textSecondary, textShadow;
    Color lineColor, backgroundColor, borderColor;

    // Distance indicators
    Color distanceClose, distanceMedium, distanceFar;

    static ESPColorPalette CreateDefault();
};
```

---

### Vector & Rect Types

```cpp
struct Vec2 {
    float x, y;
    Vec2();
    Vec2(float x, float y);
    Vec2 operator+(const Vec2& other) const;
    Vec2 operator-(const Vec2& other) const;
    Vec2 operator*(float s) const;
    float Length() const;
    float DistanceTo(const Vec2& other) const;
};

struct Vec3 {
    float x, y, z;
    Vec3();
    Vec3(float x, float y, float z);
    Vec3 operator+(const Vec3& other) const;
    Vec3 operator-(const Vec3& other) const;
    Vec3 operator*(float s) const;
    float Length() const;
    float DistanceTo(const Vec3& other) const;
    Vec2 XY() const;
    Vec2 XZ() const;
};

struct Rect {
    float x, y, width, height;
    Rect();
    Rect(float x, float y, float w, float h);
    Vec2 TopLeft() const;
    Vec2 TopRight() const;
    Vec2 BottomLeft() const;
    Vec2 BottomRight() const;
    Vec2 Center() const;
    bool Contains(const Vec2& p) const;
};
```

---

### Level Geometry System

For detailed level geometry documentation including primitives (AABB, Sphere, OBB, Capsule, Cylinder, Wedge, Cone, Plane, ConvexHull), BVH acceleration, and visibility checking, see the Level Geometry section below.

#### `class LevelGeometry`

```cpp
class LevelGeometry {
public:
    // Primitive addition
    int AddAABB(const Vec3& min, const Vec3& max, const Color& debugColor);
    int AddSphere(const Vec3& center, float radius, const Color& debugColor);
    int AddOBB(const Vec3& center, const Vec3& halfExtents, float yawRadians, const Color& debugColor);
    int AddCapsule(const Vec3& pointA, const Vec3& pointB, float radius, const Color& debugColor);
    int AddCylinder(const Vec3& baseCenter, float height, float radius, const Color& debugColor);
    int AddWedge(const Vec3& origin, const Vec3& size, float yawRadians, const Color& debugColor);
    int AddCone(const Vec3& baseCenter, float height, float radius, const Color& debugColor);
    int AddPlane(const Vec3& origin, const Vec3& u, const Vec3& v, bool doubleSided, const Color& debugColor);
    int AddFloor(const Vec3& center, float width, float depth, float yaw, const Color& debugColor);
    int AddWall(const Vec3& bottomLeft, float width, float height, float yaw, const Color& debugColor);
    int AddConvexHull(const ConvexHull& hull, const Color& debugColor);

    // BVH
    void Build();
    void Clear();

    // Visibility
    bool IsVisible(const Vec3& from, const Vec3& to) const;
    bool IsVisibleWithOffset(const Vec3& from, const Vec3& to, float offset = 0.01f) const;
    bool Raycast(const Vec3& origin, const Vec3& direction, float maxDistance, float& tHit) const;
    bool RaycastTo(const Vec3& from, const Vec3& to, Vec3& hitPoint, float& hitDistance) const;
};
```

#### `class LevelGeometryRenderer`

```cpp
class LevelGeometryRenderer {
public:
    static void RenderLevel(Context* draw, const LevelGeometry& level,
                           W2SFunc w2sFunc, void* w2sUserData, float lineThickness = 1.5f);

    static void RenderVisibilityRay(Context* draw, W2SFunc w2sFunc, void* w2sUserData,
                                   const Vec3& from, const Vec3& to,
                                   bool isVisible, float thickness = 2.0f);

    static void RenderVisibilityRayWithHit(Context* draw, W2SFunc w2sFunc, void* w2sUserData,
                                          const Vec3& from, const Vec3& to,
                                          bool isVisible, const Vec3& hitPoint,
                                          float thickness = 2.0f);
};
```

---

## Enumerations

### Item Enums
- `ItemRarity`: Common, Uncommon, Rare, Epic, Legendary, Mythic, Quest, Junk, Custom
- `ItemDisplayMode`: Full, NameOnly, IconOnly, LineToName, LineToBox, LineToFancyBox, Clustered, DistanceBased, OnHover, Minimal, DotWithName
- `DistancePosition`: AboveName, BelowName, BelowIcon, AfterName, Hidden

### Player Enums
- `BoxStyle`: Full, Corners, Dashed, Rounded, None
- `PlayerTextPosition`: AboveBox, BelowBox, InsideTop, InsideBottom, Hidden
- `BarPosition`: Left, Right, Top, Bottom, Hidden
- `PlayerRelation`: Friendly, Enemy, Neutral, Self

### Snapline Enums
- `SnaplineOrigin`: Top, Center, Bottom
- `SnaplineStyle`: Solid, Dashed

### Bar & Line Enums
- `BarStyle`: Horizontal, Vertical, Circular, Segmented, Gradient, None
- `LineStyle`: Solid, Dashed, Dotted, Arrow
- `TextAlign`: Left, Center, Right

### Crosshair Enums
- `CrosshairStyle`: Cross, Dot, Circle, CircleDot, Chevron, Triangle, TShape, Custom

### Alert Enums
- `AlertType`: Info, Warning, Danger, Success, Custom
- `AlertPosition`: TopCenter, TopLeft, TopRight, BottomCenter, BottomLeft, BottomRight, Center

### Primitive Enums
- `PrimitiveType`: AABB, Sphere, OBB, Capsule, Cylinder, Wedge, Cone, Plane, ConvexHull

---

## Constants

### Capacity Limits

| Constant | Value | Description |
|----------|-------|-------------|
| `MAX_ITEMS` | 256 | Maximum items per frame |
| `MAX_PLAYERS` | 64 | Maximum players per frame |
| `MAX_WAYPOINTS` | 32 | Maximum waypoints per frame |
| `MAX_RADAR_BLIPS` | 128 | Maximum radar blips per frame |
| `MAX_ALERTS` | 8 | Maximum active alerts |
| `MAX_KILL_FEED` | 8 | Maximum kill feed entries |
| `MAX_PROJECTILES` | 64 | Maximum projectile tracers |
| `MAX_THREATS` | 16 | Maximum threat indicators |
| `MAX_SKELETONS` | 64 | Maximum skeletons per frame |
| `MAX_SKELETON_JOINTS` | 32 | Maximum joints per skeleton |
| `MAX_SKELETON_CONNECTIONS` | 48 | Maximum connections per skeleton |

### String Buffer Sizes

| Constant | Value | Description |
|----------|-------|-------------|
| `NAME_MAX_LEN` | 64 | Maximum name string length |
| `DESC_MAX_LEN` | 128 | Maximum description length |
| `MSG_MAX_LEN` | 256 | Maximum message length |

### Level Geometry Limits

| Constant | Value | Description |
|----------|-------|-------------|
| `MAX_LEVEL_PRIMITIVES` | 16384 | Maximum primitives per LevelGeometry |
| `MAX_BVH_NODES` | 32768 | Maximum BVH nodes |
| `BVH_LEAF_SIZE` | 4 | Primitives per BVH leaf node |
| `MAX_CONVEX_VERTICES` | 64 | Max vertices per ConvexHull |
| `MAX_CONVEX_FACES` | 64 | Max faces per ConvexHull |
| `MAX_CONVEX_HULLS` | 2048 | Max convex hulls per LevelGeometry |

---

## Performance Tips

1. **Use 3D API when possible** - `AddItem3D()`, `AddPlayer3D()` etc. handle W2S projection internally and track world positions for features like FOV stacking.

2. **Use Direct access for zero-copy** - `AddItemDirect()`, `AddPlayerDirect()`, `AddSkeletonDirect()` return pointers to write into directly.

3. **Enable FOV Stacking for distant items** - Groups same-name items in same view direction, reducing clutter at distance.

4. **Enable Anti-Overlap** - Prevents label collisions automatically when many items are nearby.

5. **Use appropriate display modes** - `Minimal` or `IconOnly` for dense item environments.

6. **Filter by rarity** - Disable `showJunk` and `showCommon` to reduce clutter.

7. **Set maxDisplayDistance** - Cull items/players beyond a reasonable distance.

8. **Call Build() once** - For LevelGeometry, build BVH once after adding all primitives.

9. **Use IsVisible() for occlusion** - Uses early-exit optimization for yes/no queries.

10. **Monitor with statistics** - Use `GetRayTestCount()` etc. to profile visibility checks.

---

## License

This library is provided as-is for use in your projects. For authorized game development and overlay creation only.
