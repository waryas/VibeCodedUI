// ============================================================================
//                       ESP 3D DEMO APPLICATION
//                    For Game Addon Development ONLY
// ============================================================================
//
// This demo tests the D3D11ESP 3D World API with:
// - WASD movement
// - Mouse look (cursor-based rotation)
// - 3D items and players in a room
// - Full perspective projection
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
#include <vector>
#include <string>
#include "d3d11wlib.h"
#include "d3d11gui.h"
#include "d3d11esp.h"

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

// ============================================================================
// GLOBALS
// ============================================================================

static HWND                     g_hwnd = nullptr;
static ID3D11Device*            g_device = nullptr;
static ID3D11DeviceContext*     g_ctx = nullptr;
static IDXGISwapChain*          g_swap = nullptr;
static bool                     g_minimized = false;
static bool                     g_running = true;


static D3D11GUI::Context        g_gui;
static D3D11ESP::ESPContext     g_esp;
static D3D11ESP::LevelGeometry  g_levelGeometry;  // Level geometry for visibility checks

static int g_screenWidth = 0;
static int g_screenHeight = 0;

// Level geometry visualization settings
static bool g_showLevelGeometry = true;
static bool g_showVisibilityRays = true;
static float g_levelGeometryLineThickness = 1.5f;

// Individual primitive type toggles for testing
static bool g_showAABB = true;
static bool g_showSphere = true;
static bool g_showOBB = true;
static bool g_showCapsule = true;
static bool g_showCylinder = true;
static bool g_showWedge = true;
static bool g_showCone = true;
static bool g_showPlane = true;
static bool g_showConvexHull = true;

// ============================================================================
// CAMERA / PLAYER STATE
// ============================================================================

struct Camera {
    D3D11ESP::Vec3 position;
    float yaw;      // Horizontal rotation (radians)
    float pitch;    // Vertical rotation (radians)
    float fov;      // Field of view (radians)
    float nearPlane;
    float farPlane;

    Camera() : position(0, 1.7f, -8.0f), yaw(0), pitch(0),  // Start behind central pillar
               fov(1.22173f), nearPlane(0.1f), farPlane(1000.0f) {} // ~70 degrees FOV

    // Get forward direction vector
    D3D11ESP::Vec3 GetForward() const {
        return D3D11ESP::Vec3(
            sinf(yaw) * cosf(pitch),
            sinf(pitch),
            cosf(yaw) * cosf(pitch)
        );
    }

    // Get right direction vector
    D3D11ESP::Vec3 GetRight() const {
        return D3D11ESP::Vec3(cosf(yaw), 0, -sinf(yaw));
    }
};

static Camera g_camera;
static float g_moveSpeed = 5.0f;
static float g_mouseSensitivity = 0.003f;
static bool g_mouseCaptured = false;
static POINT g_lastMousePos;
static bool g_vsync = true;  // Limit to monitor refresh rate

// Key states
static bool g_keyW = false, g_keyA = false, g_keyS = false, g_keyD = false;
static bool g_keySpace = false, g_keyShift = false;

// ============================================================================
// 3D DEMO DATA
// ============================================================================

struct Demo3DPlayer {
    std::string name;
    D3D11ESP::Vec3 worldPos;
    D3D11ESP::Vec3 bounds;  // width, height, depth
    float facing;
    float health;
    float maxHealth;
    float mana;
    float maxMana;
    D3D11ESP::PlayerRelation relation;
};

struct Demo3DItem {
    std::string name;
    D3D11ESP::Vec3 worldPos;
    D3D11ESP::ItemRarity rarity;
    std::string description;
};

struct Demo3DWaypoint {
    std::string name;
    D3D11ESP::Vec3 worldPos;
    MinimalD3D11::Color color;
};

struct Demo3DProjectile {
    D3D11ESP::Vec3 startPos;
    D3D11ESP::Vec3 endPos;
    MinimalD3D11::Color color;
};

struct Demo3DThreat {
    D3D11ESP::Vec3 worldPos;
    float intensity;
};

// Fired projectile that stops at intersection and stays visible
struct FiredProjectile {
    D3D11ESP::Vec3 startPos;    // Where it was fired from
    D3D11ESP::Vec3 endPos;      // Where it stopped (hit point or max distance)
    float timeRemaining;        // Seconds until it disappears
    bool didHit;                // True if it hit something
};

static std::vector<FiredProjectile> g_firedProjectiles;
static const float PROJECTILE_LIFETIME = 10.0f;    // 10 seconds visible after hitting
static const float PROJECTILE_MAX_DISTANCE = 200.0f; // Max travel distance

static std::vector<Demo3DPlayer> g_demoPlayers;
static std::vector<Demo3DItem> g_demoItems;
static std::vector<Demo3DWaypoint> g_demoWaypoints;
static std::vector<Demo3DProjectile> g_demoProjectiles;
static std::vector<Demo3DThreat> g_demoThreats;

// Animation state for projectiles
static float g_projectileTimer = 0.0f;
static bool g_animateProjectiles = true;

// Room bounds for floor rendering
static const float ROOM_SIZE = 30.0f;
static const float ROOM_HEIGHT = 5.0f;

// ============================================================================
// WORLD-TO-SCREEN PROJECTION
// ============================================================================

// Cached projection matrices (computed once per frame)
struct ProjectionCache {
    float viewMatrix[16];
    float projMatrix[16];
    float viewProjMatrix[16];
    float screenWidth;
    float screenHeight;
};
static ProjectionCache g_projCache;

// Matrix multiplication helper
void MatrixMultiply4x4(float* out, const float* a, const float* b) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            out[i * 4 + j] = 0;
            for (int k = 0; k < 4; k++) {
                out[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
}

// Build view matrix from camera
void BuildViewMatrix(float* out, const Camera& cam) {
    // Camera basis vectors
    D3D11ESP::Vec3 forward = cam.GetForward();
    D3D11ESP::Vec3 right = cam.GetRight();
    D3D11ESP::Vec3 up(
        right.y * forward.z - right.z * forward.y,
        right.z * forward.x - right.x * forward.z,
        right.x * forward.y - right.y * forward.x
    );

    // View matrix (transpose of rotation * translation)
    out[0] = right.x;    out[1] = up.x;    out[2] = forward.x;    out[3] = 0;
    out[4] = right.y;    out[5] = up.y;    out[6] = forward.y;    out[7] = 0;
    out[8] = right.z;    out[9] = up.z;    out[10] = forward.z;   out[11] = 0;
    out[12] = -(right.x * cam.position.x + right.y * cam.position.y + right.z * cam.position.z);
    out[13] = -(up.x * cam.position.x + up.y * cam.position.y + up.z * cam.position.z);
    out[14] = -(forward.x * cam.position.x + forward.y * cam.position.y + forward.z * cam.position.z);
    out[15] = 1;
}

// Build perspective projection matrix
void BuildProjectionMatrix(float* out, float fov, float aspect, float nearZ, float farZ) {
    float tanHalfFov = tanf(fov / 2.0f);
    float range = farZ - nearZ;

    memset(out, 0, 16 * sizeof(float));
    out[0] = 1.0f / (aspect * tanHalfFov);
    out[5] = 1.0f / tanHalfFov;
    out[10] = farZ / range;
    out[11] = 1.0f;
    out[14] = -(nearZ * farZ) / range;
}

// W2S Init callback - caches matrices each frame
void W2SInit(void* userData) {
    (void)userData;

    BuildViewMatrix(g_projCache.viewMatrix, g_camera);

    float aspect = g_projCache.screenWidth / g_projCache.screenHeight;
    BuildProjectionMatrix(g_projCache.projMatrix, g_camera.fov, aspect,
                         g_camera.nearPlane, g_camera.farPlane);

    MatrixMultiply4x4(g_projCache.viewProjMatrix, g_projCache.viewMatrix, g_projCache.projMatrix);
}

// W2S callback - projects 3D world position to 2D screen
bool W2SProject(const D3D11ESP::Vec3& worldPos, D3D11ESP::Vec2& outScreen, void* userData) {
    (void)userData;

    // Transform by view-projection matrix
    float x = worldPos.x * g_projCache.viewProjMatrix[0] +
              worldPos.y * g_projCache.viewProjMatrix[4] +
              worldPos.z * g_projCache.viewProjMatrix[8] +
              g_projCache.viewProjMatrix[12];
    float y = worldPos.x * g_projCache.viewProjMatrix[1] +
              worldPos.y * g_projCache.viewProjMatrix[5] +
              worldPos.z * g_projCache.viewProjMatrix[9] +
              g_projCache.viewProjMatrix[13];
    float z = worldPos.x * g_projCache.viewProjMatrix[2] +
              worldPos.y * g_projCache.viewProjMatrix[6] +
              worldPos.z * g_projCache.viewProjMatrix[10] +
              g_projCache.viewProjMatrix[14];
    float w = worldPos.x * g_projCache.viewProjMatrix[3] +
              worldPos.y * g_projCache.viewProjMatrix[7] +
              worldPos.z * g_projCache.viewProjMatrix[11] +
              g_projCache.viewProjMatrix[15];

    // Behind camera check
    if (w <= 0.001f) return false;

    // Perspective divide
    float invW = 1.0f / w;
    float ndcX = x * invW;
    float ndcY = y * invW;

    // Clip check (outside frustum)
    if (ndcX < -1.5f || ndcX > 1.5f || ndcY < -1.5f || ndcY > 1.5f) return false;

    // Convert NDC to screen coordinates
    outScreen.x = (ndcX + 1.0f) * 0.5f * g_projCache.screenWidth;
    outScreen.y = (1.0f - ndcY) * 0.5f * g_projCache.screenHeight;  // Flip Y

    return true;
}

// W2S Box callback - projects 3D bounding box to screen rect
bool W2SBox(const D3D11ESP::Vec3& worldPos, const D3D11ESP::Vec3& bounds,
            D3D11ESP::Rect& outBox, void* userData) {
    // Project 8 corners of the bounding box
    float halfW = bounds.x / 2.0f;
    float halfD = bounds.z / 2.0f;

    D3D11ESP::Vec3 corners[8] = {
        {worldPos.x - halfW, worldPos.y,            worldPos.z - halfD},
        {worldPos.x + halfW, worldPos.y,            worldPos.z - halfD},
        {worldPos.x - halfW, worldPos.y + bounds.y, worldPos.z - halfD},
        {worldPos.x + halfW, worldPos.y + bounds.y, worldPos.z - halfD},
        {worldPos.x - halfW, worldPos.y,            worldPos.z + halfD},
        {worldPos.x + halfW, worldPos.y,            worldPos.z + halfD},
        {worldPos.x - halfW, worldPos.y + bounds.y, worldPos.z + halfD},
        {worldPos.x + halfW, worldPos.y + bounds.y, worldPos.z + halfD},
    };

    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    int visibleCount = 0;

    for (int i = 0; i < 8; i++) {
        D3D11ESP::Vec2 screen;
        if (W2SProject(corners[i], screen, userData)) {
            minX = fminf(minX, screen.x);
            minY = fminf(minY, screen.y);
            maxX = fmaxf(maxX, screen.x);
            maxY = fmaxf(maxY, screen.y);
            visibleCount++;
        }
    }

    if (visibleCount < 2) return false;  // Need at least 2 corners visible

    // Clamp to screen bounds with some margin
    minX = fmaxf(minX, -100.0f);
    minY = fmaxf(minY, -100.0f);
    maxX = fminf(maxX, g_projCache.screenWidth + 100.0f);
    maxY = fminf(maxY, g_projCache.screenHeight + 100.0f);

    outBox.x = minX;
    outBox.y = minY;
    outBox.width = maxX - minX;
    outBox.height = maxY - minY;

    // Minimum size
    if (outBox.width < 10.0f) outBox.width = 10.0f;
    if (outBox.height < 20.0f) outBox.height = 20.0f;

    return true;
}

// ============================================================================
// DEMO DATA INITIALIZATION
// ============================================================================

// ============================================================================
// LEVEL GEOMETRY INITIALIZATION
// ============================================================================

void InitLevelGeometry() {
    g_levelGeometry.Clear();

    // Colors for different primitive types
    MinimalD3D11::Color wallColor(255, 100, 100, 120);    // Red-ish walls
    MinimalD3D11::Color pillarColor(100, 100, 255, 120);  // Blue pillars
    MinimalD3D11::Color obstacleColor(100, 255, 100, 120); // Green obstacles
    MinimalD3D11::Color capsuleColor(255, 255, 100, 120);  // Yellow capsules

    // ========================================
    // ROOM WALLS (AABBs) - Main room boundaries
    // ========================================

    // North wall
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(-ROOM_SIZE, 0, ROOM_SIZE - 1),
        D3D11ESP::Vec3(ROOM_SIZE, ROOM_HEIGHT, ROOM_SIZE),
        wallColor);

    // South wall
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(-ROOM_SIZE, 0, -ROOM_SIZE),
        D3D11ESP::Vec3(ROOM_SIZE, ROOM_HEIGHT, -ROOM_SIZE + 1),
        wallColor);

    // East wall
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(ROOM_SIZE - 1, 0, -ROOM_SIZE),
        D3D11ESP::Vec3(ROOM_SIZE, ROOM_HEIGHT, ROOM_SIZE),
        wallColor);

    // West wall
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(-ROOM_SIZE, 0, -ROOM_SIZE),
        D3D11ESP::Vec3(-ROOM_SIZE + 1, ROOM_HEIGHT, ROOM_SIZE),
        wallColor);

    // ========================================
    // INTERIOR WALLS (AABBs) - Cover positions
    // ========================================

    // Central divider wall (partial)
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(-2.0f, 0, 5.0f),
        D3D11ESP::Vec3(2.0f, 2.5f, 6.0f),
        MinimalD3D11::Color(200, 150, 100, 100));

    // Side cover wall
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(8.0f, 0, -2.0f),
        D3D11ESP::Vec3(10.0f, 2.0f, 4.0f),
        MinimalD3D11::Color(200, 150, 100, 100));

    // L-shaped cover (two boxes)
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(-12.0f, 0, -8.0f),
        D3D11ESP::Vec3(-8.0f, 1.5f, -4.0f),
        MinimalD3D11::Color(180, 140, 90, 100));
    g_levelGeometry.AddAABB(
        D3D11ESP::Vec3(-12.0f, 0, -4.0f),
        D3D11ESP::Vec3(-10.0f, 1.5f, 2.0f),
        MinimalD3D11::Color(180, 140, 90, 100));

    // ========================================
    // PILLARS (Spheres) - Round obstacles
    // ========================================

    // Central pillar
    g_levelGeometry.AddSphere(D3D11ESP::Vec3(0, 1.5f, 0), 1.5f, pillarColor);

    // Corner pillars
    g_levelGeometry.AddSphere(D3D11ESP::Vec3(15.0f, 1.0f, 15.0f), 1.0f, pillarColor);
    g_levelGeometry.AddSphere(D3D11ESP::Vec3(-15.0f, 1.0f, 15.0f), 1.0f, pillarColor);
    g_levelGeometry.AddSphere(D3D11ESP::Vec3(15.0f, 1.0f, -15.0f), 1.0f, pillarColor);
    g_levelGeometry.AddSphere(D3D11ESP::Vec3(-15.0f, 1.0f, -15.0f), 1.0f, pillarColor);

    // Decorative spheres at varying heights
    g_levelGeometry.AddSphere(D3D11ESP::Vec3(5.0f, 2.5f, 12.0f), 0.8f,
                             MinimalD3D11::Color(255, 200, 100, 100));

    // ========================================
    // ANGLED WALLS (OBBs) - Rotated cover
    // ========================================

    // Angled barrier (45 degrees)
    g_levelGeometry.AddOBB(
        D3D11ESP::Vec3(-5.0f, 1.0f, -10.0f),     // center
        D3D11ESP::Vec3(3.0f, 1.0f, 0.5f),        // half-extents
        0.785f,                                   // 45 degrees in radians
        obstacleColor);

    // Another angled wall
    g_levelGeometry.AddOBB(
        D3D11ESP::Vec3(10.0f, 1.25f, 10.0f),
        D3D11ESP::Vec3(2.5f, 1.25f, 0.4f),
        -0.5f,  // slight angle
        obstacleColor);

    // Diagonal ramp-like structure
    g_levelGeometry.AddOBB(
        D3D11ESP::Vec3(0, 1.0f, -15.0f),
        D3D11ESP::Vec3(4.0f, 0.3f, 2.0f),
        0.3f,
        MinimalD3D11::Color(150, 200, 150, 100));

    // ========================================
    // TALL PILLARS (Capsules) - Cylindrical columns
    // ========================================

    // Tall decorative columns
    g_levelGeometry.AddCapsule(
        D3D11ESP::Vec3(-8.0f, 0, 10.0f),
        D3D11ESP::Vec3(-8.0f, 4.0f, 10.0f),
        0.5f,
        capsuleColor);

    g_levelGeometry.AddCapsule(
        D3D11ESP::Vec3(8.0f, 0, 10.0f),
        D3D11ESP::Vec3(8.0f, 4.0f, 10.0f),
        0.5f,
        capsuleColor);

    // Angled support beam
    g_levelGeometry.AddCapsule(
        D3D11ESP::Vec3(12.0f, 0, -10.0f),
        D3D11ESP::Vec3(14.0f, 3.0f, -8.0f),
        0.3f,
        MinimalD3D11::Color(200, 200, 100, 100));

    // Horizontal pipe/beam
    g_levelGeometry.AddCapsule(
        D3D11ESP::Vec3(-15.0f, 2.5f, 5.0f),
        D3D11ESP::Vec3(-5.0f, 2.5f, 5.0f),
        0.25f,
        MinimalD3D11::Color(150, 150, 200, 80));

    // ========================================
    // CYLINDERS - Barrels, tanks, pillars (flat-topped)
    // ========================================
    MinimalD3D11::Color cylinderColor(255, 128, 0, 120);  // Orange

    // Barrel cluster near corner
    g_levelGeometry.AddCylinder(D3D11ESP::Vec3(18.0f, 0, -18.0f), 1.2f, 0.6f, cylinderColor);
    g_levelGeometry.AddCylinder(D3D11ESP::Vec3(16.5f, 0, -17.5f), 1.2f, 0.6f, cylinderColor);
    g_levelGeometry.AddCylinder(D3D11ESP::Vec3(17.5f, 0, -16.0f), 1.2f, 0.6f, cylinderColor);

    // Tall industrial tank
    g_levelGeometry.AddCylinder(D3D11ESP::Vec3(-18.0f, 0, -5.0f), 3.5f, 1.2f,
                               MinimalD3D11::Color(150, 150, 180, 100));

    // Small decorative cylinder on top of wall
    g_levelGeometry.AddCylinder(D3D11ESP::Vec3(9.0f, 2.0f, 0.0f), 0.8f, 0.4f,
                               MinimalD3D11::Color(200, 100, 100, 100));

    // ========================================
    // WEDGES / RAMPS - Stairs, slopes, cover
    // ========================================
    MinimalD3D11::Color wedgeColor(128, 255, 128, 120);  // Light green

    // Ramp going up towards the back
    g_levelGeometry.AddWedge(
        D3D11ESP::Vec3(15.0f, 0, 5.0f),   // origin (bottom corner)
        D3D11ESP::Vec3(4.0f, 1.5f, 6.0f), // size (width, height, depth)
        0.0f,                              // no rotation
        wedgeColor);

    // Angled ramp (rotated 45 degrees)
    g_levelGeometry.AddWedge(
        D3D11ESP::Vec3(-20.0f, 0, 15.0f),
        D3D11ESP::Vec3(3.0f, 1.0f, 5.0f),
        0.785f,  // 45 degrees
        MinimalD3D11::Color(100, 200, 150, 100));

    // Small step/platform
    g_levelGeometry.AddWedge(
        D3D11ESP::Vec3(0, 0, 20.0f),
        D3D11ESP::Vec3(6.0f, 0.5f, 3.0f),
        3.14159f,  // 180 degrees (slopes towards camera)
        MinimalD3D11::Color(180, 180, 100, 100));

    // ========================================
    // CONES - Decorative markers, hazard cones, funnels
    // ========================================
    MinimalD3D11::Color coneColor(255, 100, 255, 120);  // Magenta

    // Traffic cone markers near entrance
    g_levelGeometry.AddCone(D3D11ESP::Vec3(-3.0f, 0, -20.0f), 0.8f, 0.3f, coneColor);
    g_levelGeometry.AddCone(D3D11ESP::Vec3(3.0f, 0, -20.0f), 0.8f, 0.3f, coneColor);

    // Tall decorative spire
    g_levelGeometry.AddCone(D3D11ESP::Vec3(20.0f, 0, 0), 4.0f, 1.0f,
                           MinimalD3D11::Color(200, 150, 100, 80));

    // Inverted cone (funnel) - using explicit apex
    g_levelGeometry.AddConeApex(
        D3D11ESP::Vec3(-10.0f, 3.0f, -15.0f),  // base center (top of funnel)
        D3D11ESP::Vec3(-10.0f, 1.0f, -15.0f),  // apex (bottom point)
        1.5f,
        MinimalD3D11::Color(100, 200, 200, 80));

    // ========================================
    // PLANES / QUADS - Floors, platforms, thin walls
    // ========================================
    MinimalD3D11::Color planeColor(100, 200, 255, 80);  // Light blue

    // Elevated platform floor
    g_levelGeometry.AddFloor(D3D11ESP::Vec3(-15.0f, 2.0f, -15.0f), 8.0f, 8.0f, 0.0f, planeColor);

    // Angled wall panel (thin wall)
    g_levelGeometry.AddWall(D3D11ESP::Vec3(5.0f, 0, -5.0f), 4.0f, 3.0f, 0.3f,
                           MinimalD3D11::Color(200, 150, 200, 80));

    // Skylight / ceiling panel
    g_levelGeometry.AddFloor(D3D11ESP::Vec3(0, ROOM_HEIGHT - 0.1f, 0), 10.0f, 10.0f, 0.0f,
                            MinimalD3D11::Color(150, 150, 255, 50));

    // Sloped roof section (custom plane)
    g_levelGeometry.AddPlane(
        D3D11ESP::Vec3(10.0f, 3.0f, 15.0f),              // origin
        D3D11ESP::Vec3(8.0f, 0, 0),                       // u direction (width)
        D3D11ESP::Vec3(0, 2.0f, 5.0f),                    // v direction (sloped up)
        true,                                             // double-sided
        MinimalD3D11::Color(180, 180, 100, 70));

    // ========================================
    // CONVEX HULLS - UE-compatible convex collision
    // ========================================
    MinimalD3D11::Color convexColor(255, 128, 255, 100);  // Magenta/pink

    // Pyramid obstacle near center
    g_levelGeometry.AddConvexPyramid(
        D3D11ESP::Vec3(-5.0f, 0, 5.0f),  // base center
        3.0f,                             // base size
        2.5f,                             // height
        convexColor);

    // Rotated convex box (like a crate at an angle)
    g_levelGeometry.AddConvexBox(
        D3D11ESP::Vec3(12.0f, 1.0f, -12.0f),   // center
        D3D11ESP::Vec3(1.5f, 1.0f, 1.5f),      // half extents
        0.6f,                                   // yaw rotation (~35 degrees)
        MinimalD3D11::Color(200, 150, 255, 100));

    // Convex wedge/ramp (different from regular wedge - uses convex hull)
    g_levelGeometry.AddConvexWedge(
        D3D11ESP::Vec3(-18.0f, 0, 10.0f),  // origin
        4.0f,                               // width
        2.0f,                               // height
        5.0f,                               // depth
        -0.3f,                              // slight rotation
        MinimalD3D11::Color(150, 200, 255, 100));

    // Custom convex shape (irregular hexagonal prism)
    {
        D3D11ESP::Vec3 verts[12];
        // Bottom hexagon
        float hx = -12.0f, hz = 18.0f, r = 1.5f;
        for (int i = 0; i < 6; i++) {
            float angle = (float)i * 3.14159f / 3.0f;
            verts[i] = D3D11ESP::Vec3(hx + cosf(angle) * r, 0, hz + sinf(angle) * r);
            verts[i + 6] = D3D11ESP::Vec3(hx + cosf(angle) * r * 0.7f, 2.5f, hz + sinf(angle) * r * 0.7f);
        }
        g_levelGeometry.AddConvexHullFromVertices(verts, 12, MinimalD3D11::Color(255, 200, 100, 100));
    }

    // ========================================
    // BUILD BVH - Required for visibility checks!
    // ========================================
    g_levelGeometry.Build();
}

// Update primitive visibility based on type toggles
void UpdatePrimitiveVisibility() {
    for (int i = 0; i < g_levelGeometry.GetPrimitiveCount(); i++) {
        const D3D11ESP::LevelPrimitive* prim = g_levelGeometry.GetPrimitive(i);
        if (!prim) continue;

        bool enabled = true;
        switch (prim->type) {
            case D3D11ESP::PrimitiveType::AABB:       enabled = g_showAABB; break;
            case D3D11ESP::PrimitiveType::Sphere:     enabled = g_showSphere; break;
            case D3D11ESP::PrimitiveType::OBB:        enabled = g_showOBB; break;
            case D3D11ESP::PrimitiveType::Capsule:    enabled = g_showCapsule; break;
            case D3D11ESP::PrimitiveType::Cylinder:   enabled = g_showCylinder; break;
            case D3D11ESP::PrimitiveType::Wedge:      enabled = g_showWedge; break;
            case D3D11ESP::PrimitiveType::Cone:       enabled = g_showCone; break;
            case D3D11ESP::PrimitiveType::Plane:      enabled = g_showPlane; break;
            case D3D11ESP::PrimitiveType::ConvexHull: enabled = g_showConvexHull; break;
        }
        g_levelGeometry.SetPrimitiveDebug(i, enabled, prim->debugColor);
    }
}

void InitDemo3DData() {
    srand((unsigned int)time(nullptr));

    // Initialize level geometry for visibility checks
    InitLevelGeometry();

    // Clear existing data
    g_demoPlayers.clear();
    g_demoItems.clear();
    g_demoWaypoints.clear();

    // --- PLAYERS ---
    // Enemy player near center
    Demo3DPlayer p1;
    p1.name = "EnemyGuard";
    p1.worldPos = D3D11ESP::Vec3(5.0f, 0.0f, 8.0f);
    p1.bounds = D3D11ESP::Vec3(0.6f, 1.8f, 0.6f);
    p1.facing = 3.14f;
    p1.health = 75; p1.maxHealth = 100;
    p1.mana = 50; p1.maxMana = 100;
    p1.relation = D3D11ESP::PlayerRelation::Enemy;
    g_demoPlayers.push_back(p1);

    // Enemy player further away
    Demo3DPlayer p2;
    p2.name = "DistantSniper";
    p2.worldPos = D3D11ESP::Vec3(-10.0f, 0.0f, 20.0f);
    p2.bounds = D3D11ESP::Vec3(0.6f, 1.8f, 0.6f);
    p2.facing = 1.57f;
    p2.health = 100; p2.maxHealth = 100;
    p2.mana = 80; p2.maxMana = 100;
    p2.relation = D3D11ESP::PlayerRelation::Enemy;
    g_demoPlayers.push_back(p2);

    // Friendly player
    Demo3DPlayer p3;
    p3.name = "AlliedMedic";
    p3.worldPos = D3D11ESP::Vec3(-3.0f, 0.0f, 4.0f);
    p3.bounds = D3D11ESP::Vec3(0.6f, 1.8f, 0.6f);
    p3.facing = 0.0f;
    p3.health = 45; p3.maxHealth = 100;
    p3.mana = 90; p3.maxMana = 100;
    p3.relation = D3D11ESP::PlayerRelation::Friendly;
    g_demoPlayers.push_back(p3);

    // Neutral player
    Demo3DPlayer p4;
    p4.name = "Merchant";
    p4.worldPos = D3D11ESP::Vec3(8.0f, 0.0f, -5.0f);
    p4.bounds = D3D11ESP::Vec3(0.6f, 1.8f, 0.6f);
    p4.facing = -1.57f;
    p4.health = 100; p4.maxHealth = 100;
    p4.mana = 0; p4.maxMana = 0;
    p4.relation = D3D11ESP::PlayerRelation::Neutral;
    g_demoPlayers.push_back(p4);

    // --- ITEMS scattered around the 3D space for FOV stacking test ---
    // Near items (within 50m - won't stack)
    Demo3DItem nearItem;
    nearItem.name = "Health Potion";
    nearItem.worldPos = D3D11ESP::Vec3(2.0f, 0.5f, 3.0f);
    nearItem.rarity = D3D11ESP::ItemRarity::Common;
    g_demoItems.push_back(nearItem);

    nearItem.name = "Health Potion";
    nearItem.worldPos = D3D11ESP::Vec3(-3.0f, 0.3f, 5.0f);
    g_demoItems.push_back(nearItem);

    nearItem.name = "Rare Sword";
    nearItem.worldPos = D3D11ESP::Vec3(-4.0f, 0.8f, 6.0f);
    nearItem.rarity = D3D11ESP::ItemRarity::Rare;
    g_demoItems.push_back(nearItem);

    nearItem.name = "Epic Staff";
    nearItem.worldPos = D3D11ESP::Vec3(7.0f, 1.0f, -3.0f);
    nearItem.rarity = D3D11ESP::ItemRarity::Epic;
    g_demoItems.push_back(nearItem);

    // --- FAR ITEMS (60-150m away) - These will stack when in same FOV ---

    // Cluster 1: Health Potions scattered in the distance (north-ish direction)
    // These should stack when looking roughly north from origin
    Demo3DItem farItem;
    farItem.name = "Health Potion";
    farItem.rarity = D3D11ESP::ItemRarity::Common;
    farItem.worldPos = D3D11ESP::Vec3(0.0f, 0.5f, 70.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(2.0f, 0.3f, 75.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-1.5f, 0.7f, 72.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(1.0f, 0.4f, 80.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-0.5f, 0.6f, 85.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(0.5f, 0.2f, 90.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-2.0f, 0.5f, 95.0f);
    g_demoItems.push_back(farItem);

    // Cluster 2: Mana Potions in a different direction (east-ish)
    farItem.name = "Mana Potion";
    farItem.rarity = D3D11ESP::ItemRarity::Uncommon;
    farItem.worldPos = D3D11ESP::Vec3(65.0f, 0.5f, 10.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(70.0f, 0.3f, 8.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(68.0f, 0.7f, 12.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(75.0f, 0.4f, 15.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(72.0f, 0.6f, 5.0f);
    g_demoItems.push_back(farItem);

    // Cluster 3: Gold Coins scattered west
    farItem.name = "Gold Coins";
    farItem.rarity = D3D11ESP::ItemRarity::Rare;
    farItem.worldPos = D3D11ESP::Vec3(-60.0f, 0.5f, 5.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-65.0f, 0.3f, 3.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-62.0f, 0.7f, 8.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-70.0f, 0.4f, -2.0f);
    g_demoItems.push_back(farItem);

    // Cluster 4: Legendary items scattered south (mixed in same FOV)
    farItem.name = "Ancient Relic";
    farItem.rarity = D3D11ESP::ItemRarity::Legendary;
    farItem.worldPos = D3D11ESP::Vec3(5.0f, 1.0f, -80.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(3.0f, 0.8f, -85.0f);
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(7.0f, 1.2f, -90.0f);
    g_demoItems.push_back(farItem);

    // Cluster 5: Some items in different FOV sectors (won't stack together)
    // Health potions spread wide - should NOT stack due to different FOV angles
    farItem.name = "Health Potion";
    farItem.rarity = D3D11ESP::ItemRarity::Common;
    farItem.worldPos = D3D11ESP::Vec3(50.0f, 0.5f, 50.0f);  // NE direction
    g_demoItems.push_back(farItem);
    farItem.worldPos = D3D11ESP::Vec3(-50.0f, 0.5f, 50.0f); // NW direction
    g_demoItems.push_back(farItem);

    // Unique items (single, won't stack)
    farItem.name = "Mythic Orb";
    farItem.rarity = D3D11ESP::ItemRarity::Mythic;
    farItem.worldPos = D3D11ESP::Vec3(0.0f, 2.0f, 120.0f);
    g_demoItems.push_back(farItem);

    farItem.name = "Quest Artifact";
    farItem.rarity = D3D11ESP::ItemRarity::Quest;
    farItem.worldPos = D3D11ESP::Vec3(100.0f, 1.5f, 0.0f);
    g_demoItems.push_back(farItem);

    // --- WAYPOINTS ---
    Demo3DWaypoint wp1;
    wp1.name = "Exit";
    wp1.worldPos = D3D11ESP::Vec3(0.0f, 2.0f, ROOM_SIZE - 2.0f);
    wp1.color = MinimalD3D11::Color(0, 255, 0, 255);
    g_demoWaypoints.push_back(wp1);

    Demo3DWaypoint wp2;
    wp2.name = "Treasure Room";
    wp2.worldPos = D3D11ESP::Vec3(-ROOM_SIZE + 5.0f, 1.5f, 0.0f);
    wp2.color = MinimalD3D11::Color(255, 215, 0, 255);
    g_demoWaypoints.push_back(wp2);

    Demo3DWaypoint wp3;
    wp3.name = "Danger Zone";
    wp3.worldPos = D3D11ESP::Vec3(ROOM_SIZE - 5.0f, 1.5f, ROOM_SIZE - 5.0f);
    wp3.color = MinimalD3D11::Color(255, 0, 0, 255);
    g_demoWaypoints.push_back(wp3);

    // --- PROJECTILE TRACERS ---
    g_demoProjectiles.clear();

    // Tracer from enemy guard shooting toward player spawn
    Demo3DProjectile proj1;
    proj1.startPos = D3D11ESP::Vec3(5.0f, 1.2f, 8.0f);  // From EnemyGuard
    proj1.endPos = D3D11ESP::Vec3(0.0f, 1.0f, 0.0f);    // Toward origin
    proj1.color = MinimalD3D11::Color(255, 200, 50, 255);  // Yellow tracer
    g_demoProjectiles.push_back(proj1);

    // Tracer from sniper
    Demo3DProjectile proj2;
    proj2.startPos = D3D11ESP::Vec3(-10.0f, 1.5f, 20.0f);  // From DistantSniper
    proj2.endPos = D3D11ESP::Vec3(2.0f, 0.8f, 5.0f);       // Toward nearby area
    proj2.color = MinimalD3D11::Color(255, 100, 100, 255); // Red tracer
    g_demoProjectiles.push_back(proj2);

    // Friendly fire tracer (green)
    Demo3DProjectile proj3;
    proj3.startPos = D3D11ESP::Vec3(-3.0f, 1.0f, 4.0f);   // From AlliedMedic
    proj3.endPos = D3D11ESP::Vec3(5.0f, 1.2f, 8.0f);      // Toward EnemyGuard
    proj3.color = MinimalD3D11::Color(100, 255, 100, 255); // Green tracer
    g_demoProjectiles.push_back(proj3);

    // --- THREAT INDICATORS ---
    g_demoThreats.clear();

    // Threats from enemy positions (will show directional damage indicators)
    Demo3DThreat threat1;
    threat1.worldPos = D3D11ESP::Vec3(15.0f, 0.0f, 10.0f);  // Enemy to the right
    threat1.intensity = 1.0f;
    g_demoThreats.push_back(threat1);

    Demo3DThreat threat2;
    threat2.worldPos = D3D11ESP::Vec3(-12.0f, 0.0f, -5.0f); // Enemy behind-left
    threat2.intensity = 0.7f;
    g_demoThreats.push_back(threat2);
}

// ============================================================================
// INPUT & MOVEMENT
// ============================================================================

void UpdateMovement(float deltaTime) {
    // Calculate movement direction
    D3D11ESP::Vec3 moveDir(0, 0, 0);

    // Free fly - use full 3D forward direction (includes pitch)
    D3D11ESP::Vec3 forward = g_camera.GetForward();
    D3D11ESP::Vec3 right = g_camera.GetRight();

    // W/S move in the direction you're looking (free fly)
    if (g_keyW) { moveDir.x += forward.x; moveDir.y += forward.y; moveDir.z += forward.z; }
    if (g_keyS) { moveDir.x -= forward.x; moveDir.y -= forward.y; moveDir.z -= forward.z; }
    if (g_keyA) { moveDir.x -= right.x; moveDir.z -= right.z; }
    if (g_keyD) { moveDir.x += right.x; moveDir.z += right.z; }

    // Additional vertical movement (Space/Shift for pure up/down)
    if (g_keySpace) moveDir.y += 1.0f;
    if (g_keyShift) moveDir.y -= 1.0f;

    // Normalize
    float len = sqrtf(moveDir.x * moveDir.x + moveDir.y * moveDir.y + moveDir.z * moveDir.z);
    if (len > 0.001f) {
        moveDir.x /= len;
        moveDir.y /= len;
        moveDir.z /= len;
    }

    // Apply movement (no bounds - free fly!)
    float speed = g_moveSpeed * deltaTime;
    g_camera.position.x += moveDir.x * speed;
    g_camera.position.y += moveDir.y * speed;
    g_camera.position.z += moveDir.z * speed;
}

void UpdateMouseLook() {
    if (!g_mouseCaptured) return;

    POINT currentPos;
    GetCursorPos(&currentPos);

    float deltaX = (float)(currentPos.x - g_lastMousePos.x);
    float deltaY = (float)(currentPos.y - g_lastMousePos.y);

    g_camera.yaw += deltaX * g_mouseSensitivity;
    g_camera.pitch += deltaY * g_mouseSensitivity;

    // Clamp pitch to avoid gimbal lock
    float maxPitch = 1.4f;  // ~80 degrees
    g_camera.pitch = fmaxf(-maxPitch, fminf(maxPitch, g_camera.pitch));

    // Keep yaw in reasonable range
    while (g_camera.yaw > 3.14159f) g_camera.yaw -= 6.28318f;
    while (g_camera.yaw < -3.14159f) g_camera.yaw += 6.28318f;

    // Reset cursor to center
    int centerX = g_screenWidth / 2;
    int centerY = g_screenHeight / 2;
    SetCursorPos(centerX, centerY);
    g_lastMousePos.x = centerX;
    g_lastMousePos.y = centerY;
}

// Fire a projectile from camera in look direction
void FireProjectile() {
    D3D11ESP::Vec3 startPos = g_camera.position;
    D3D11ESP::Vec3 forward = g_camera.GetForward();

    // Calculate end point at max distance
    D3D11ESP::Vec3 maxEndPos(
        startPos.x + forward.x * PROJECTILE_MAX_DISTANCE,
        startPos.y + forward.y * PROJECTILE_MAX_DISTANCE,
        startPos.z + forward.z * PROJECTILE_MAX_DISTANCE
    );

    // Check for intersection with level geometry
    D3D11ESP::Vec3 hitPoint;
    float hitDistance;
    bool didHit = g_levelGeometry.RaycastTo(startPos, maxEndPos, hitPoint, hitDistance);

    FiredProjectile proj;
    proj.startPos = startPos;
    proj.didHit = didHit;

    if (didHit) {
        // Projectile stops at hit point, stays visible for 10 seconds
        proj.endPos = hitPoint;
        proj.timeRemaining = PROJECTILE_LIFETIME;
    } else {
        // No hit - projectile goes max distance and disappears immediately
        proj.endPos = maxEndPos;
        proj.timeRemaining = 0.0f;  // Will be removed next frame
    }

    g_firedProjectiles.push_back(proj);
}

// Update fired projectiles (decay timers, remove expired)
void UpdateFiredProjectiles(float deltaTime) {
    for (auto it = g_firedProjectiles.begin(); it != g_firedProjectiles.end(); ) {
        it->timeRemaining -= deltaTime;
        if (it->timeRemaining <= 0.0f) {
            it = g_firedProjectiles.erase(it);
        } else {
            ++it;
        }
    }
}

// ============================================================================
// FEED ESP DATA (3D API)
// ============================================================================

void FeedESP3DData() {
    // Set player state for radar/compass (use XZ as 2D position)
    g_esp.SetPlayerState3D(g_camera.position, g_camera.yaw);

    // Set level geometry for skeleton occlusion checking
    g_esp.SetLevelGeometry(&g_levelGeometry, g_camera.position);

    // Add players using 3D API
    for (const auto& p : g_demoPlayers) {
        g_esp.AddPlayer3D(p.worldPos, p.bounds, p.name.c_str(),
                          p.health, p.maxHealth, p.mana, p.maxMana, p.relation);

        // Add to radar (XZ plane)
        MinimalD3D11::Color radarColor;
        switch (p.relation) {
            case D3D11ESP::PlayerRelation::Enemy:    radarColor = MinimalD3D11::Color(255, 0, 0, 255); break;
            case D3D11ESP::PlayerRelation::Friendly: radarColor = MinimalD3D11::Color(0, 255, 0, 255); break;
            default:                                  radarColor = MinimalD3D11::Color(255, 255, 0, 255); break;
        }
        g_esp.AddRadarBlip3D(p.worldPos, radarColor, 5.0f, true, p.facing);
    }

    // Add items using 3D API
    for (const auto& item : g_demoItems) {
        g_esp.AddItem3D(item.worldPos, item.name.c_str(), item.rarity,
                        item.description.empty() ? nullptr : item.description.c_str());

        // Add to radar
        g_esp.AddRadarBlip3D(item.worldPos, MinimalD3D11::Color(255, 255, 255, 150), 3.0f, false);
    }

    // Add waypoints using 3D API
    for (const auto& wp : g_demoWaypoints) {
        g_esp.AddWaypoint3D(wp.worldPos, wp.name.c_str(), wp.color);
    }

    // Add projectile tracers using 3D API
    if (g_animateProjectiles) {
        // Animate projectile positions based on timer
        float t = fmodf(g_projectileTimer, 1.0f);  // 0 to 1 cycle
        for (const auto& proj : g_demoProjectiles) {
            // Animate the end point moving from start toward end
            D3D11ESP::Vec3 animEnd;
            animEnd.x = proj.startPos.x + (proj.endPos.x - proj.startPos.x) * t;
            animEnd.y = proj.startPos.y + (proj.endPos.y - proj.startPos.y) * t;
            animEnd.z = proj.startPos.z + (proj.endPos.z - proj.startPos.z) * t;

            // Trail behind the animated end point
            float trailT = fmaxf(0.0f, t - 0.15f);
            D3D11ESP::Vec3 animStart;
            animStart.x = proj.startPos.x + (proj.endPos.x - proj.startPos.x) * trailT;
            animStart.y = proj.startPos.y + (proj.endPos.y - proj.startPos.y) * trailT;
            animStart.z = proj.startPos.z + (proj.endPos.z - proj.startPos.z) * trailT;

            g_esp.AddProjectile3D(animStart, animEnd, proj.color);
        }
    } else {
        // Static projectiles (full length)
        for (const auto& proj : g_demoProjectiles) {
            g_esp.AddProjectile3D(proj.startPos, proj.endPos, proj.color);
        }
    }

    // Add skeletons for players (simple humanoid bone structure)
    for (const auto& p : g_demoPlayers) {
        D3D11ESP::SkeletonData* skel = g_esp.AddSkeletonDirect();
        if (!skel) continue;

        // Build a simple humanoid skeleton from player position
        // Player worldPos is at feet, bounds.y is height
        float height = p.bounds.y;
        D3D11ESP::Vec3 base = p.worldPos;

        // Define joint world positions (with spread for limbs)
        float legSpread = 0.15f;   // Half-width between legs
        float armSpread = 0.35f;   // Half-width for arms

        D3D11ESP::Vec3 jointWorldPos[10];
        jointWorldPos[0] = D3D11ESP::Vec3(base.x - legSpread, base.y + height * 0.0f, base.z);   // Left foot
        jointWorldPos[1] = D3D11ESP::Vec3(base.x + legSpread, base.y + height * 0.0f, base.z);   // Right foot
        jointWorldPos[2] = D3D11ESP::Vec3(base.x - legSpread, base.y + height * 0.28f, base.z);  // Left knee
        jointWorldPos[3] = D3D11ESP::Vec3(base.x + legSpread, base.y + height * 0.28f, base.z);  // Right knee
        jointWorldPos[4] = D3D11ESP::Vec3(base.x, base.y + height * 0.5f, base.z);   // Pelvis
        jointWorldPos[5] = D3D11ESP::Vec3(base.x, base.y + height * 0.75f, base.z);  // Chest
        jointWorldPos[6] = D3D11ESP::Vec3(base.x, base.y + height * 0.95f, base.z);  // Head
        jointWorldPos[7] = D3D11ESP::Vec3(base.x - armSpread, base.y + height * 0.6f, base.z);   // Left hand
        jointWorldPos[8] = D3D11ESP::Vec3(base.x + armSpread, base.y + height * 0.6f, base.z);   // Right hand
        jointWorldPos[9] = D3D11ESP::Vec3(base.x, base.y + height * 0.72f, base.z);  // Shoulder center

        // Project joints to screen space
        skel->jointCount = 0;
        for (int j = 0; j < 10; j++) {
            D3D11ESP::Vec2 screenPos;
            bool visible = g_esp.WorldToScreen(jointWorldPos[j], screenPos);
            skel->joints[j].screenPos = screenPos;
            skel->joints[j].worldPos = jointWorldPos[j];
            skel->joints[j].isVisible = visible;
            skel->joints[j].hasWorldPos = true;
            skel->jointCount++;
        }

        // Define bone connections
        skel->connectionCount = 0;
        auto addBone = [&](int a, int b) {
            if (skel->connectionCount < D3D11ESP::MAX_SKELETON_CONNECTIONS) {
                skel->connections[skel->connectionCount].jointA = a;
                skel->connections[skel->connectionCount].jointB = b;
                skel->connectionCount++;
            }
        };

        // Legs
        addBone(0, 2);  // Left foot to knee
        addBone(2, 4);  // Left knee to pelvis
        addBone(1, 3);  // Right foot to knee
        addBone(3, 4);  // Right knee to pelvis

        // Spine
        addBone(4, 5);  // Pelvis to chest
        addBone(5, 6);  // Chest to head

        // Arms
        addBone(9, 7);  // Shoulder to left hand
        addBone(9, 8);  // Shoulder to right hand
        addBone(5, 9);  // Chest to shoulder center

        // Color based on relation
        switch (p.relation) {
            case D3D11ESP::PlayerRelation::Enemy:
                skel->color = MinimalD3D11::Color(255, 80, 80, 255);
                break;
            case D3D11ESP::PlayerRelation::Friendly:
                skel->color = MinimalD3D11::Color(80, 255, 80, 255);
                break;
            default:
                skel->color = MinimalD3D11::Color(255, 255, 80, 255);
                break;
        }
    }
}

// ============================================================================
// GUI
// ============================================================================

void RenderGUI() {
    // Controls info (top-left, compact)
    if (g_gui.BeginWindow("3D Controls", 10, 10, 250, 400)) {
        g_gui.Label("WASD - Move");
        g_gui.Label("Space/Shift - Up/Down");
        g_gui.Label("Right Click - Mouse Look");
        g_gui.Label("ESC - Exit");

        g_gui.Separator();

        char buf[128];
        snprintf(buf, sizeof(buf), "Pos: %.1f, %.1f, %.1f",
                 g_camera.position.x, g_camera.position.y, g_camera.position.z);
        g_gui.Label(buf);

        snprintf(buf, sizeof(buf), "Mouse: %s", g_mouseCaptured ? "Captured" : "Free");
        g_gui.Label(buf);

        g_gui.Separator();
        g_gui.SliderFloat("Move Speed", &g_moveSpeed, 1.0f, 20.0f);
        g_gui.Switch("VSync", &g_vsync);

        g_gui.EndWindow();
    }

    // Full ESP Control Panel (bottom-left, tall)
    auto& config = g_esp.GetConfig();

    if (g_gui.BeginWindow("ESP Control Panel", 10, 400, 550, 600)) {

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

                g_gui.Separator();
                g_gui.Label("Skeleton/Bones:");
                g_gui.Switch("Show Skeleton", &pcfg.showSkeleton);
                g_gui.SliderFloat("Bone Thickness", &pcfg.skeletonThickness, 1.0f, 5.0f);
                g_gui.Switch("Skeleton Occlusion", &pcfg.skeletonOcclusion);
                if (pcfg.skeletonOcclusion) {
                    g_gui.Switch("Hide Fully Occluded", &pcfg.skeletonHideFullyOccluded);
                    g_gui.ColorPickerU8("Visible Color", &pcfg.skeletonVisibleColor.r,
                                        &pcfg.skeletonVisibleColor.g, &pcfg.skeletonVisibleColor.b,
                                        &pcfg.skeletonVisibleColor.a);
                    g_gui.ColorPickerU8("Occluded Color", &pcfg.skeletonOccludedColor.r,
                                        &pcfg.skeletonOccludedColor.g, &pcfg.skeletonOccludedColor.b,
                                        &pcfg.skeletonOccludedColor.a);
                }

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

                // FOV Stacking - groups same-name items when far away
                g_gui.Separator();
                g_gui.Label("FOV Stacking:");
                g_gui.Switch("FOV Stacking", &icfg.enableFOVStacking);
                if (icfg.enableFOVStacking) {
                    g_gui.SliderFloat("Stack Angle", &icfg.fovStackAngle, 1.0f, 20.0f);
                    g_gui.SliderFloat("Min Distance", &icfg.fovStackMinDistance, 20.0f, 100.0f);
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

                // Test 3D threat from demo threat positions
                if (g_gui.Button("Test 3D Threat", 100)) {
                    if (!g_demoThreats.empty()) {
                        int idx = rand() % (int)g_demoThreats.size();
                        g_esp.AddThreat3D(g_demoThreats[idx].worldPos, g_demoThreats[idx].intensity);
                    }
                }

                g_gui.EndTabItem();
            }

            // Effects Tab (Projectiles, World ESP)
            if (g_gui.BeginTabItem("Effects")) {
                auto& tcfg = config.tracers;
                auto& wcfg = config.worldESP;

                g_gui.Label("Projectile Tracers:");
                g_gui.Switch("Tracers Enabled", &tcfg.enabled);
                g_gui.Switch("Show Projectiles", &tcfg.showProjectiles);
                g_gui.SliderFloat("Trail Thickness", &tcfg.projectileThickness, 1.0f, 6.0f);
                g_gui.Switch("Trail Fade", &tcfg.projectileFade);

                g_gui.Separator();
                g_gui.Label("Demo Animation:");
                g_gui.Switch("Animate Projectiles", &g_animateProjectiles);

                g_gui.Separator();
                g_gui.Label("World ESP:");
                g_gui.Switch("World ESP", &wcfg.enabled);
                g_gui.Switch("Show Waypoints", &wcfg.showWaypoints);

                g_gui.EndTabItem();
            }

            // Level Geometry / Visibility Tab
            if (g_gui.BeginTabItem("VisCheck")) {
                g_gui.Label("Level Geometry:");
                g_gui.Switch("Show Level Geo", &g_showLevelGeometry);
                g_gui.SliderFloat("Line Thickness", &g_levelGeometryLineThickness, 0.5f, 4.0f);

                g_gui.Separator();
                g_gui.Label("Primitive Types:");

                // Track if any toggle changed
                bool prevAABB = g_showAABB, prevSphere = g_showSphere, prevOBB = g_showOBB;
                bool prevCapsule = g_showCapsule, prevCylinder = g_showCylinder;
                bool prevWedge = g_showWedge, prevCone = g_showCone, prevPlane = g_showPlane;
                bool prevConvexHull = g_showConvexHull;

                g_gui.Switch("AABB", &g_showAABB);
                g_gui.Switch("Sphere", &g_showSphere);
                g_gui.Switch("OBB", &g_showOBB);
                g_gui.Switch("Capsule", &g_showCapsule);
                g_gui.Switch("Cylinder", &g_showCylinder);
                g_gui.Switch("Wedge", &g_showWedge);
                g_gui.Switch("Cone", &g_showCone);
                g_gui.Switch("Plane", &g_showPlane);
                g_gui.Switch("ConvexHull", &g_showConvexHull);

                // Update visibility if any toggle changed
                if (g_showAABB != prevAABB || g_showSphere != prevSphere || g_showOBB != prevOBB ||
                    g_showCapsule != prevCapsule || g_showCylinder != prevCylinder ||
                    g_showWedge != prevWedge || g_showCone != prevCone || g_showPlane != prevPlane ||
                    g_showConvexHull != prevConvexHull) {
                    UpdatePrimitiveVisibility();
                }

                g_gui.Separator();
                g_gui.Label("Visibility Checks:");
                g_gui.Switch("Show Vis Rays", &g_showVisibilityRays);

                g_gui.Separator();

                // Display stats
                char buf[128];
                snprintf(buf, sizeof(buf), "Primitives: %d", g_levelGeometry.GetPrimitiveCount());
                g_gui.Label(buf);

                snprintf(buf, sizeof(buf), "Ray Tests: %d", g_levelGeometry.GetRayTestCount());
                g_gui.Label(buf);

                snprintf(buf, sizeof(buf), "Node Tests: %d", g_levelGeometry.GetNodeTestCount());
                g_gui.Label(buf);

                snprintf(buf, sizeof(buf), "Prim Tests: %d", g_levelGeometry.GetPrimitiveTestCount());
                g_gui.Label(buf);

                if (g_gui.Button("Reset Stats", 120)) {
                    g_levelGeometry.ResetStats();
                }

                g_gui.Separator();
                g_gui.Label("Test Visibility:");

                // Manual visibility test from camera forward
                static bool lastTestResult = true;
                static float testDistance = 10.0f;
                g_gui.SliderFloat("Test Distance", &testDistance, 1.0f, 50.0f);

                if (g_gui.Button("Test Forward", 120)) {
                    D3D11ESP::Vec3 from = g_camera.position;
                    D3D11ESP::Vec3 forward = g_camera.GetForward();
                    D3D11ESP::Vec3 to(
                        from.x + forward.x * testDistance,
                        from.y + forward.y * testDistance,
                        from.z + forward.z * testDistance
                    );
                    lastTestResult = g_levelGeometry.IsVisible(from, to);
                }

                snprintf(buf, sizeof(buf), "Result: %s", lastTestResult ? "VISIBLE" : "BLOCKED");
                g_gui.Label(buf);

                g_gui.EndTabItem();
            }

            g_gui.EndTabBar();
        }

        g_gui.EndWindow();
    }

    // Preset selector (right side, below ESP INFO)
    if (g_gui.BeginWindow("Presets", (float)g_screenWidth - 220, 75, 200, 310)) {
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
}

// ============================================================================
// WINDOW PROCEDURE
// ============================================================================

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
        else if (wParam == 'W') g_keyW = true;
        else if (wParam == 'A') g_keyA = true;
        else if (wParam == 'S') g_keyS = true;
        else if (wParam == 'D') g_keyD = true;
        else if (wParam == VK_SPACE) g_keySpace = true;
        else if (wParam == VK_SHIFT) g_keyShift = true;
        break;

    case WM_KEYUP:
        if (wParam == 'W') g_keyW = false;
        else if (wParam == 'A') g_keyA = false;
        else if (wParam == 'S') g_keyS = false;
        else if (wParam == 'D') g_keyD = false;
        else if (wParam == VK_SPACE) g_keySpace = false;
        else if (wParam == VK_SHIFT) g_keyShift = false;
        break;

    case WM_RBUTTONDOWN:
        // Toggle mouse capture
        g_mouseCaptured = !g_mouseCaptured;
        if (g_mouseCaptured) {
            ShowCursor(FALSE);
            int centerX = g_screenWidth / 2;
            int centerY = g_screenHeight / 2;
            SetCursorPos(centerX, centerY);
            g_lastMousePos.x = centerX;
            g_lastMousePos.y = centerY;
        } else {
            ShowCursor(TRUE);
        }
        break;

    case WM_LBUTTONDOWN:
        // Fire projectile when mouse is captured
        if (g_mouseCaptured) {
            FireProjectile();
        }
        break;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ============================================================================
// MAIN
// ============================================================================

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    g_screenWidth = GetSystemMetrics(SM_CXSCREEN);
    g_screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Register window class
    WNDCLASS wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ESP3DDemoWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClass(&wc);

    // Create fullscreen window
    g_hwnd = CreateWindowEx(
        0,
        wc.lpszClassName,
        L"ESP 3D Demo - WASD Move, Right Click Mouse Look",
        WS_POPUP,
        0, 0,
        g_screenWidth, g_screenHeight,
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
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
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
    g_draw->SetTextPixelSnapping(true);

    // Initialize GUI
    g_gui.Init(g_draw, g_hwnd);
    D3D11GUI::Skin skin = D3D11GUI::CreateDarkSkin();
    skin.dpiScale = GetDpiForWindow(g_hwnd) / 96.0f;
    g_gui.SetSkin(skin);

    // Initialize ESP
    g_esp.Init(g_draw);

    // Setup W2S callbacks for 3D projection
    g_projCache.screenWidth = (float)g_screenWidth;
    g_projCache.screenHeight = (float)g_screenHeight;
    g_esp.SetWorld2Screen(W2SProject, W2SInit, W2SBox, nullptr);

    // Configure ESP
    auto& config = g_esp.GetConfig();
    config.dpiScale = skin.dpiScale;
    config.radar.enabled = true;
    config.radar.posX = (float)g_screenWidth - 180.0f;
    config.radar.posY = (float)g_screenHeight - 180.0f;
    config.radar.rotateWithPlayer = true;
    config.radar.worldScale = 50.0f;  // 50 meter radar range (adjustable 20-100m)
    config.crosshair.enabled = true;
    config.compass.enabled = true;
    config.infoPanel.enabled = true;
    config.infoPanel.posX = (float)g_screenWidth - 220.0f;
    config.infoPanel.posY = 10.0f;
    config.worldESP.enabled = true;
    config.tracers.enabled = true;  // Enable projectile tracers
    config.playerESP.showSkeleton = true;  // Enable skeleton/bone rendering
    config.playerESP.skeletonOcclusion = true;  // Enable per-bone visibility checking
    config.playerESP.skeletonVisibleColor = MinimalD3D11::Color(0, 255, 0, 255);   // Green when visible
    config.playerESP.skeletonOccludedColor = MinimalD3D11::Color(255, 50, 50, 100); // Red/dim when occluded

    // Initialize demo data
    InitDemo3DData();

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

        // Cap delta time to avoid huge jumps
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        // Update input
        UpdateMouseLook();
        UpdateMovement(deltaTime);

        // Update fired projectiles (decay timers, remove expired)
        UpdateFiredProjectiles(deltaTime);

        // Update projectile animation timer
        if (g_animateProjectiles) {
            g_projectileTimer += deltaTime * 2.0f;  // 0.5 second cycle
        }

        // Update projection cache screen size
        g_projCache.screenWidth = g_draw->GetScreenWidth();
        g_projCache.screenHeight = g_draw->GetScreenHeight();

        // Begin frame
        g_draw->BeginFrame(MinimalD3D11::Color(20, 25, 35, 255));  // Darker background
        g_gui.BeginFrame();

        float sw = g_draw->GetScreenWidth();
        float sh = g_draw->GetScreenHeight();

        // Update ESP screen size
        g_esp.SetScreenSize((int)sw, (int)sh);

        // Begin ESP frame (this calls W2SInit to cache matrices)
        g_esp.BeginFrame(deltaTime);

        // Feed ESP data using 3D API
        FeedESP3DData();

        // Render ESP
        g_esp.Render();

        // End ESP frame
        g_esp.EndFrame();

        // ========================================
        // RENDER LEVEL GEOMETRY VISUALIZATION
        // ========================================
        if (g_showLevelGeometry) {
            D3D11ESP::LevelGeometryRenderer::RenderLevel(
                g_draw, g_levelGeometry, W2SProject, nullptr, g_levelGeometryLineThickness);
        }

        // ========================================
        // RENDER VISIBILITY CHECKS TO PLAYERS
        // ========================================
        if (g_showVisibilityRays) {
            D3D11ESP::Vec3 cameraPos = g_camera.position;
            D3D11ESP::Vec3 forward = g_camera.GetForward();

            // For rendering, offset the start point slightly forward from camera
            // (can't project a point at camera origin to screen)
            D3D11ESP::Vec3 rayStart(
                cameraPos.x + forward.x * 0.5f,
                cameraPos.y + forward.y * 0.5f,
                cameraPos.z + forward.z * 0.5f
            );

            // Check visibility from camera to each player and draw rays with collision points
            for (const auto& p : g_demoPlayers) {
                // Check to player's head position (center + half height)
                D3D11ESP::Vec3 targetPos(
                    p.worldPos.x,
                    p.worldPos.y + p.bounds.y * 0.85f,  // Head level
                    p.worldPos.z
                );

                // Get hit point if ray is blocked
                D3D11ESP::Vec3 hitPoint;
                float hitDistance;
                bool blocked = g_levelGeometry.RaycastTo(cameraPos, targetPos, hitPoint, hitDistance);
                bool isVisible = !blocked;

                // Render with collision point visualization
                D3D11ESP::LevelGeometryRenderer::RenderVisibilityRayWithHit(
                    g_draw, W2SProject, nullptr, rayStart, targetPos, isVisible, hitPoint, 3.0f);
            }
        }

        // ========================================
        // RENDER FIRED PROJECTILES
        // ========================================
        for (const auto& proj : g_firedProjectiles) {
            // Project start and end points to screen
            D3D11ESP::Vec2 screen1, screen2;
            bool v1 = W2SProject(proj.startPos, screen1, nullptr);
            bool v2 = W2SProject(proj.endPos, screen2, nullptr);

            if (v1 || v2) {
                // Fade alpha based on remaining time
                float alpha = fminf(1.0f, proj.timeRemaining / 2.0f);  // Fade over last 2 seconds
                uint8_t a = (uint8_t)(255 * alpha);

                // Yellow/orange projectile trail
                MinimalD3D11::Color trailColor(255.0f, 200.0f, 50.f, a);
                g_draw->DrawLine(screen1.x, screen1.y, screen2.x, screen2.y, 2.0f, trailColor);

                // Draw impact marker if it hit something
                if (proj.didHit && v2) {
                    // Red impact circle
                    MinimalD3D11::Color impactColor(255, 50, 50, a);
                    g_draw->DrawCircle(screen2.x, screen2.y, 8.0f, impactColor, 2.0f);
                    g_draw->DrawCircle(screen2.x, screen2.y, 4.0f, impactColor, 2.0f);
                }
            }
        }

        // Render GUI
        RenderGUI();

        // End GUI frame
        g_gui.EndFrame();

        // Flush draw calls
        g_draw->Flush();

        // Present (VSync uses DwmFlush for smooth frame pacing)
        g_swap->Present(0, DXGI_PRESENT_ALLOW_TEARING);
        if (g_vsync) DwmFlush();
    }

    // Cleanup
    g_draw->Shutdown();
    delete g_draw;

    if (g_swap) g_swap->Release();
    if (g_ctx) g_ctx->Release();
    if (g_device) g_device->Release();

    return 0;
}
