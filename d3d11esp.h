#pragma once
// ============================================================================
//                         D3D11 ESP OVERLAY LIBRARY
//                    For Game Addon Development ONLY
// ============================================================================
//
// LICENSE AND USAGE RESTRICTIONS:
// ================================
// This library is provided EXCLUSIVELY for:
//   - Educational purposes and learning graphics programming
//   - Development of AUTHORIZED game addons and overlays
//   - Accessibility tools for players with disabilities
//   - Stream overlays and content creation tools
//   - Game development and debugging tools
//
// THIS LIBRARY MUST NOT BE USED FOR:
//   - Cheating, hacking, or exploiting in online games
//   - Gaining unfair advantages over other players
//   - Violating game Terms of Service or EULA
//   - Any form of game manipulation that harms other players
//   - Commercial cheat development or distribution
//
// By using this library, you agree to:
//   1. Only use it with games that explicitly allow overlays/addons
//   2. Respect other players and fair play principles
//   3. Comply with all applicable game rules and terms of service
//   4. Take full responsibility for how you use this code
//
// THE AUTHORS DISCLAIM ALL LIABILITY FOR MISUSE OF THIS SOFTWARE.
// VIOLATION OF GAME TERMS OF SERVICE MAY RESULT IN ACCOUNT BANS.
//
// ============================================================================
//
// INTENDED USE CASES:
//   - Free-to-play games with official addon/overlay support
//   - Single-player games for personal enhancement
//   - Game development and QA testing
//   - Streaming overlays showing game information
//   - Accessibility features (colorblind modes, magnification, etc.)
//
// ============================================================================
//
// USAGE:
//   D3D11ESP::ESPContext esp;
//   esp.Init(&drawContext);
//
//   // Configure ESP settings
//   esp.GetConfig().itemESP.enabled = true;
//   esp.GetConfig().playerESP.enabled = true;
//
//   while (running) {
//       esp.BeginFrame();
//
//       // Add items to render
//       esp.AddItem({screenX, screenY}, "Health Potion", D3D11ESP::ItemRarity::Common);
//       esp.AddPlayer({screenX, screenY, width, height}, "PlayerName", 80, 100, 50, 100);
//
//       esp.Render();
//       esp.EndFrame();
//   }
//
// ============================================================================

#include "d3d11wlib.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace D3D11ESP {

    // ============================================================================
    // CAPACITY CONSTANTS - Static limits for zero-allocation operation
    // ============================================================================

    static constexpr int MAX_ITEMS = 256;
    static constexpr int MAX_PLAYERS = 64;
    static constexpr int MAX_WAYPOINTS = 32;
    static constexpr int MAX_RADAR_BLIPS = 128;
    static constexpr int MAX_ALERTS = 8;
    static constexpr int MAX_KILL_FEED = 8;
    static constexpr int MAX_PROJECTILES = 64;
    static constexpr int MAX_THREATS = 16;
    static constexpr int MAX_SKELETONS = 64;
    static constexpr int MAX_SKELETON_JOINTS = 32;
    static constexpr int MAX_SKELETON_CONNECTIONS = 48;
    static constexpr int MAX_LABEL_RECTS = 128;
    static constexpr int MAX_ITEM_CLUSTERS = 64;
    static constexpr int MAX_CLUSTER_ITEMS = 16;
    static constexpr int MAX_NAME_FILTERS = 32;
    static constexpr int MAX_FOV_STACKS = 64;
    static constexpr int MAX_STACK_ITEMS = 32;
    static constexpr int MAX_NAME_HASH_CACHE = 128;

    // String buffer sizes
    static constexpr int NAME_MAX_LEN = 64;
    static constexpr int DESC_MAX_LEN = 128;
    static constexpr int MSG_MAX_LEN = 256;

    // Forward declarations
    class LevelGeometry;

    // Helper to safely copy strings into fixed buffers
    inline void SafeStrCopy(char* dest, const char* src, size_t destSize) {
        if (!src) { dest[0] = '\0'; return; }
        size_t len = strlen(src);
        if (len >= destSize) len = destSize - 1;
        memcpy(dest, src, len);
        dest[len] = '\0';
    }

    // FNV-1a hash for fast string comparison (used for item ID generation)
    inline uint32_t HashString(const char* str) {
        uint32_t hash = 2166136261u;
        while (*str) {
            hash ^= (uint8_t)*str++;
            hash *= 16777619u;
        }
        return hash;
    }

    // ============================================================================
    // FORWARD DECLARATIONS
    // ============================================================================

    struct ESPConfig;
    struct ItemData;
    struct PlayerData;
    class ESPContext;

    // ============================================================================
    // ENUMERATIONS
    // ============================================================================

    // Item rarity levels for color coding
    enum class ItemRarity {
        Common,         // White/Gray
        Uncommon,       // Green
        Rare,           // Blue
        Epic,           // Purple
        Legendary,      // Orange
        Mythic,         // Red/Gold
        Quest,          // Yellow
        Junk,           // Gray (darker)
        Custom          // User-defined color
    };

    // Item ESP display modes for anti-clutter
    enum class ItemDisplayMode {
        Full,           // Always show full info (name, description, box)
        NameOnly,       // Only show item name
        IconOnly,       // Only show icon/dot
        LineToName,     // Draw line from item position to name
        LineToBox,      // Draw line from item to info box
        LineToFancyBox, // Line to rounded gradient box with styled text
        Clustered,      // Group nearby items into clusters
        DistanceBased,  // Show more detail for closer items
        OnHover,        // Show full info only when looking at item
        Minimal,        // Bare minimum - just a dot
        DotWithName     // Simple dot + centered name above
    };

    // Distance display position
    enum class DistancePosition {
        AboveName,      // Show distance above name
        BelowName,      // Show distance below name
        BelowIcon,      // Show distance below icon/dot
        AfterName,      // Inline after name (e.g., "Sword [25m]")
        Hidden          // Don't show distance
    };

    // Player ESP box styles
    enum class BoxStyle {
        Full,           // Complete rectangle
        Corners,        // Only corner brackets
        Dashed,         // Dashed lines
        Rounded,        // Rounded corners
        None            // No box, just other elements
    };

    // Player text position (name/distance)
    enum class PlayerTextPosition {
        AboveBox,       // Above the box
        BelowBox,       // Below the box
        InsideTop,      // Inside box at top
        InsideBottom,   // Inside box at bottom
        Hidden          // Don't show
    };

    // Bar position for health/mana
    enum class BarPosition {
        Left,           // Left side of box
        Right,          // Right side of box
        Top,            // Above box (horizontal)
        Bottom,         // Below box (horizontal)
        Hidden          // Don't show
    };

    // Snapline origin
    enum class SnaplineOrigin {
        Top,            // Top of screen
        Center,         // Center of screen
        Bottom          // Bottom of screen
    };

    // Snapline style
    enum class SnaplineStyle {
        Solid,
        Dashed
    };

    // Health bar styles
    enum class BarStyle {
        Horizontal,     // Traditional horizontal bar
        Vertical,       // Vertical bar (left or right side)
        Circular,       // Circular/arc around player
        Segmented,      // Divided into segments
        Gradient,       // Gradient based on value
        None            // No bar
    };

    // Text alignment for labels
    enum class TextAlign {
        Left,
        Center,
        Right
    };

    // Line styles for connectors
    enum class LineStyle {
        Solid,
        Dashed,
        Dotted,
        Arrow
    };

    // ============================================================================
    // COLOR PALETTE - Configurable colors for all ESP elements
    // ============================================================================

    struct ESPColorPalette {
        // Item rarity colors
        MinimalD3D11::Color rarityCommon;
        MinimalD3D11::Color rarityUncommon;
        MinimalD3D11::Color rarityRare;
        MinimalD3D11::Color rarityEpic;
        MinimalD3D11::Color rarityLegendary;
        MinimalD3D11::Color rarityMythic;
        MinimalD3D11::Color rarityQuest;
        MinimalD3D11::Color rarityJunk;

        // Player ESP colors
        MinimalD3D11::Color playerBoxFriendly;
        MinimalD3D11::Color playerBoxEnemy;
        MinimalD3D11::Color playerBoxNeutral;
        MinimalD3D11::Color playerBoxSelf;

        // Health/Mana bar colors
        MinimalD3D11::Color healthHigh;      // > 66%
        MinimalD3D11::Color healthMedium;    // 33-66%
        MinimalD3D11::Color healthLow;       // < 33%
        MinimalD3D11::Color healthBackground;
        MinimalD3D11::Color manaFull;
        MinimalD3D11::Color manaBackground;

        // General colors
        MinimalD3D11::Color textPrimary;
        MinimalD3D11::Color textSecondary;
        MinimalD3D11::Color textShadow;
        MinimalD3D11::Color lineColor;
        MinimalD3D11::Color backgroundColor;
        MinimalD3D11::Color borderColor;

        // Distance indicator colors
        MinimalD3D11::Color distanceClose;   // < 10m
        MinimalD3D11::Color distanceMedium;  // 10-50m
        MinimalD3D11::Color distanceFar;     // > 50m

        // Default color palette
        static ESPColorPalette CreateDefault() {
            ESPColorPalette p;

            // Rarity colors (classic MMO style)
            p.rarityCommon     = MinimalD3D11::Color(200, 200, 200, 255);  // Gray-white
            p.rarityUncommon   = MinimalD3D11::Color(30, 255, 30, 255);    // Green
            p.rarityRare       = MinimalD3D11::Color(30, 144, 255, 255);   // Blue
            p.rarityEpic       = MinimalD3D11::Color(163, 53, 238, 255);   // Purple
            p.rarityLegendary  = MinimalD3D11::Color(255, 128, 0, 255);    // Orange
            p.rarityMythic     = MinimalD3D11::Color(255, 0, 0, 255);      // Red
            p.rarityQuest      = MinimalD3D11::Color(255, 255, 0, 255);    // Yellow
            p.rarityJunk       = MinimalD3D11::Color(128, 128, 128, 255);  // Dark gray

            // Player colors
            p.playerBoxFriendly = MinimalD3D11::Color(0, 255, 0, 255);     // Green
            p.playerBoxEnemy    = MinimalD3D11::Color(255, 0, 0, 255);     // Red
            p.playerBoxNeutral  = MinimalD3D11::Color(255, 255, 0, 255);   // Yellow
            p.playerBoxSelf     = MinimalD3D11::Color(0, 191, 255, 255);   // Deep sky blue

            // Health colors
            p.healthHigh       = MinimalD3D11::Color(0, 255, 0, 255);      // Green
            p.healthMedium     = MinimalD3D11::Color(255, 255, 0, 255);    // Yellow
            p.healthLow        = MinimalD3D11::Color(255, 0, 0, 255);      // Red
            p.healthBackground = MinimalD3D11::Color(40, 40, 40, 200);     // Dark gray
            p.manaFull         = MinimalD3D11::Color(0, 100, 255, 255);    // Blue
            p.manaBackground   = MinimalD3D11::Color(20, 20, 60, 200);     // Dark blue

            // Text
            p.textPrimary   = MinimalD3D11::Color(255, 255, 255, 255);
            p.textSecondary = MinimalD3D11::Color(180, 180, 180, 255);
            p.textShadow    = MinimalD3D11::Color(0, 0, 0, 180);

            // General
            p.lineColor       = MinimalD3D11::Color(255, 255, 255, 150);
            p.backgroundColor = MinimalD3D11::Color(20, 20, 20, 180);
            p.borderColor     = MinimalD3D11::Color(100, 100, 100, 255);

            // Distance
            p.distanceClose  = MinimalD3D11::Color(255, 100, 100, 255);
            p.distanceMedium = MinimalD3D11::Color(255, 255, 100, 255);
            p.distanceFar    = MinimalD3D11::Color(100, 255, 100, 255);

            return p;
        }
    };

    // ============================================================================
    // ITEM ESP CONFIGURATION
    // ============================================================================

    struct ItemESPConfig {
        bool enabled = true;

        // Display settings
        ItemDisplayMode displayMode = ItemDisplayMode::Full;
        bool showName = true;
        bool showDescription = false;
        bool showDistance = true;
        bool showRarityGlow = true;
        bool showIcon = true;

        // Text alignment and positioning
        TextAlign nameAlign = TextAlign::Center;    // Text alignment for name
        DistancePosition distancePosition = DistancePosition::BelowName;
        bool centerTextAboveIcon = true;            // Center name text above icon

        // Anti-clutter settings
        float maxDisplayDistance = 100.0f;          // Max distance to show items
        float fadeStartDistance = 80.0f;            // Start fading at this distance
        float clusterRadius = 30.0f;                // Pixels - group items within this radius
        int maxVisibleItems = 50;                   // Limit number of visible items
        bool prioritizeByRarity = true;             // Show higher rarity items first
        bool prioritizeByDistance = true;           // Show closer items first

        // Global anti-overlap mode - works with ANY display mode
        bool enableAntiOverlap = false;             // Prevent labels from overlapping
        float minLabelSpacing = 25.0f;              // Minimum spacing between label centers

        // FOV Stacking - group same-name items in same view direction when far away
        bool enableFOVStacking = false;             // Enable FOV-based stacking
        float fovStackAngle = 5.0f;                 // Max angle between items to stack (degrees, screen-space)
        float fovStackMinDistance = 50.0f;          // Only stack items above this distance (meters)

        // Line connector settings (for LineToName/LineToBox modes)
        LineStyle lineStyle = LineStyle::Solid;
        float lineThickness = 1.0f;
        float lineLength = 50.0f;                   // Max line length
        float labelOffset = 10.0f;                  // Offset from line end to label

        // Visual settings
        float iconSize = 8.0f;                      // Size of item icon/dot
        float fontSize = 12.0f;
        float boxPadding = 4.0f;
        float glowIntensity = 0.5f;
        bool drawBackground = true;
        bool drawBorder = true;
        float backgroundAlpha = 0.7f;

        // Fancy box settings (for LineToFancyBox mode)
        bool fancyBoxGradient = true;               // Use gradient background
        float fancyBoxCornerRadius = 6.0f;          // Corner radius for rounded box
        float fancyBoxBorderWidth = 2.0f;           // Border width
        bool fancyBoxShadow = true;                 // Draw shadow under box
        float fancyBoxFontSize = 14.0f;             // Larger font for fancy box
        bool fancyBoxBold = true;                   // Bold text

        // Filter settings
        bool showCommon = true;
        bool showUncommon = true;
        bool showRare = true;
        bool showEpic = true;
        bool showLegendary = true;
        bool showMythic = true;
        bool showQuest = true;
        bool showJunk = false;                      // Hide junk by default

        // Name filter (empty = show all) - static array, max 32 filters of 64 chars each
        char nameFilters[MAX_NAME_FILTERS][NAME_MAX_LEN] = {};
        int nameFilterCount = 0;
        bool nameFilterIsWhitelist = false;         // true = only show filtered, false = hide filtered

        // Helper to add a name filter
        void AddNameFilter(const char* name) {
            if (nameFilterCount < MAX_NAME_FILTERS && name) {
                SafeStrCopy(nameFilters[nameFilterCount], name, NAME_MAX_LEN);
                nameFilterCount++;
            }
        }

        // Helper to clear all name filters
        void ClearNameFilters() { nameFilterCount = 0; }
    };

    // ============================================================================
    // PLAYER ESP CONFIGURATION
    // ============================================================================

    struct PlayerESPConfig {
        bool enabled = true;

        // Box settings
        BoxStyle boxStyle = BoxStyle::Corners;
        float boxThickness = 2.0f;
        float cornerLength = 10.0f;                 // For corner style
        bool boxFilled = false;
        float boxFillAlpha = 0.2f;

        // Name settings - flexible positioning like items
        bool showName = true;
        PlayerTextPosition namePosition = PlayerTextPosition::AboveBox;
        float nameOffset = 4.0f;                    // Offset from box edge
        float fontSize = 12.0f;

        // Distance settings - flexible positioning like items
        bool showDistance = true;
        PlayerTextPosition distancePosition = PlayerTextPosition::BelowBox;
        bool distanceWithName = false;              // Combine with name like "Name [25m]"
        float distanceOffset = 4.0f;

        // Health bar settings - flexible positioning
        bool showHealthBar = true;
        BarPosition healthBarPosition = BarPosition::Left;
        float healthBarWidth = 4.0f;
        float healthBarOffset = 4.0f;               // Offset from box
        bool healthBarBackground = true;
        bool healthColorByValue = true;             // Change color based on HP %
        bool showHealthText = false;                // Show HP value as text

        // Mana/Energy bar settings - flexible positioning
        bool showManaBar = true;
        BarPosition manaBarPosition = BarPosition::Right;
        float manaBarWidth = 3.0f;
        float manaBarOffset = 4.0f;
        bool showManaText = false;

        // Skeleton/bone ESP (for games that support it)
        bool showSkeleton = false;
        float skeletonThickness = 1.0f;

        // Skeleton occlusion settings
        bool skeletonOcclusion = false;                 // Enable per-bone visibility checking
        MinimalD3D11::Color skeletonVisibleColor = MinimalD3D11::Color(255, 255, 255, 255);  // Color when bone is visible
        MinimalD3D11::Color skeletonOccludedColor = MinimalD3D11::Color(255, 100, 100, 80);  // Color when bone is occluded
        bool skeletonHideFullyOccluded = false;         // Don't render bones where both joints are occluded

        // Head indicator
        bool showHeadDot = false;
        float headDotSize = 4.0f;

        // Snaplines (lines from screen edge to player)
        bool showSnaplines = false;
        SnaplineOrigin snaplineOrigin = SnaplineOrigin::Center;
        SnaplineStyle snaplineStyle = SnaplineStyle::Solid;
        float snaplineThickness = 1.0f;

        // Filter settings
        bool showFriendly = true;
        bool showEnemy = true;
        bool showNeutral = true;
        bool showSelf = false;
        float maxDisplayDistance = 500.0f;
    };

    // ============================================================================
    // WORLD ESP CONFIGURATION (Objects, waypoints, etc.)
    // ============================================================================

    struct WorldESPConfig {
        bool enabled = false;

        // Waypoint settings
        bool showWaypoints = true;
        bool showWaypointDistance = true;
        bool showWaypointLine = true;
        float waypointIconSize = 16.0f;

        // Object settings
        bool showInteractables = true;
        bool showContainers = true;
        bool showDoors = true;
        bool showTraps = true;

        // Zone settings
        bool showZoneBoundaries = false;
        bool showSafeZones = false;
        bool showDangerZones = false;
    };

    // ============================================================================
    // RADAR CONFIGURATION
    // ============================================================================

    struct RadarConfig {
        bool enabled = true;

        // Position and size
        float posX = 20.0f;                         // Screen X position
        float posY = 20.0f;                         // Screen Y position
        float radius = 80.0f;                       // Radar radius in pixels
        float worldScale = 50.0f;                   // World units (meters) shown at radar edge

        // Visual style
        bool circular = true;                       // Circular or square radar
        bool showBackground = true;
        bool showBorder = true;
        bool showCardinals = true;                  // N/S/E/W markers
        bool showRings = true;                      // Distance rings
        int ringCount = 3;                          // Number of rings
        bool showCrosshair = true;                  // Center crosshair
        bool rotateWithPlayer = true;               // Rotate radar with player facing
        float borderThickness = 2.0f;
        float backgroundAlpha = 0.6f;

        // Blip settings
        float playerBlipSize = 4.0f;
        float itemBlipSize = 3.0f;
        float selfBlipSize = 5.0f;
        bool showBlipDirections = true;             // Arrow showing facing
        bool fadeDistantBlips = true;               // Fade blips at edge

        // Colors
        MinimalD3D11::Color backgroundColor = MinimalD3D11::Color(20, 20, 20, 150);
        MinimalD3D11::Color borderColor = MinimalD3D11::Color(100, 100, 100, 255);
        MinimalD3D11::Color ringColor = MinimalD3D11::Color(60, 60, 60, 150);
        MinimalD3D11::Color cardinalColor = MinimalD3D11::Color(150, 150, 150, 255);
        MinimalD3D11::Color crosshairColor = MinimalD3D11::Color(80, 80, 80, 200);
        MinimalD3D11::Color selfColor = MinimalD3D11::Color(0, 255, 0, 255);
    };

    // ============================================================================
    // CROSSHAIR CONFIGURATION
    // ============================================================================

    enum class CrosshairStyle {
        Cross,          // Simple + shape
        Dot,            // Single dot
        Circle,         // Circle outline
        CircleDot,      // Circle with center dot
        Chevron,        // V shape pointing up
        Triangle,       // Triangle pointer
        TShape,         // T shape
        Custom          // User-defined lines
    };

    struct CrosshairConfig {
        bool enabled = false;

        CrosshairStyle style = CrosshairStyle::Cross;
        float size = 10.0f;                         // Size/radius
        float thickness = 2.0f;
        float gap = 4.0f;                           // Gap in center (for cross)
        bool outline = true;
        float outlineThickness = 1.0f;
        bool dot = false;                           // Center dot
        float dotSize = 2.0f;

        // Dynamic crosshair
        bool dynamicSpread = false;                 // Expand based on movement/shooting
        float spreadMultiplier = 1.0f;
        float currentSpread = 0.0f;                 // Set by game

        // Colors
        MinimalD3D11::Color color = MinimalD3D11::Color(0, 255, 0, 255);
        MinimalD3D11::Color outlineColor = MinimalD3D11::Color(0, 0, 0, 255);
        MinimalD3D11::Color dotColor = MinimalD3D11::Color(255, 0, 0, 255);

        // Hit marker
        bool showHitMarker = false;
        float hitMarkerSize = 15.0f;
        float hitMarkerDuration = 0.3f;             // Seconds to show
        MinimalD3D11::Color hitMarkerColor = MinimalD3D11::Color(255, 0, 0, 255);
        MinimalD3D11::Color headshotColor = MinimalD3D11::Color(255, 215, 0, 255);
    };

    // ============================================================================
    // INFO PANEL CONFIGURATION
    // ============================================================================

    struct InfoPanelConfig {
        bool enabled = false;

        // Position
        float posX = 10.0f;
        float posY = 200.0f;
        float width = 200.0f;
        float minHeight = 50.0f;

        // Visual
        bool showBackground = true;
        bool showBorder = true;
        bool showTitle = true;
        float backgroundAlpha = 0.7f;
        float padding = 8.0f;
        float lineHeight = 16.0f;

        // Content options
        bool showFPS = true;
        bool showPlayerCount = true;
        bool showItemCount = true;
        bool showCoordinates = false;
        bool showGameTime = false;
        bool showPing = false;

        // Colors
        MinimalD3D11::Color backgroundColor = MinimalD3D11::Color(20, 20, 30, 180);
        MinimalD3D11::Color borderColor = MinimalD3D11::Color(80, 80, 100, 255);
        MinimalD3D11::Color titleColor = MinimalD3D11::Color(100, 180, 255, 255);
        MinimalD3D11::Color textColor = MinimalD3D11::Color(220, 220, 220, 255);
        MinimalD3D11::Color valueColor = MinimalD3D11::Color(150, 255, 150, 255);
    };

    // ============================================================================
    // ALERT/WARNING SYSTEM CONFIGURATION
    // ============================================================================

    enum class AlertType {
        Info,
        Warning,
        Danger,
        Success,
        Custom
    };

    enum class AlertPosition {
        TopCenter,
        TopLeft,
        TopRight,
        BottomCenter,
        BottomLeft,
        BottomRight,
        Center
    };

    struct AlertConfig {
        bool enabled = true;

        AlertPosition position = AlertPosition::TopCenter;
        float maxWidth = 400.0f;
        float padding = 12.0f;
        float spacing = 8.0f;                       // Between multiple alerts
        float defaultDuration = 3.0f;               // Seconds
        int maxVisibleAlerts = 5;

        // Animation
        bool fadeIn = true;
        bool fadeOut = true;
        bool slideIn = true;
        float animationSpeed = 5.0f;

        // Visual
        bool showIcon = true;
        bool showBackground = true;
        bool showBorder = true;
        float borderRadius = 4.0f;
        float iconSize = 20.0f;

        // Colors by type
        MinimalD3D11::Color infoColor = MinimalD3D11::Color(100, 180, 255, 255);
        MinimalD3D11::Color warningColor = MinimalD3D11::Color(255, 180, 0, 255);
        MinimalD3D11::Color dangerColor = MinimalD3D11::Color(255, 60, 60, 255);
        MinimalD3D11::Color successColor = MinimalD3D11::Color(60, 255, 60, 255);
        MinimalD3D11::Color backgroundColor = MinimalD3D11::Color(30, 30, 40, 220);
    };

    // ============================================================================
    // THREAT INDICATOR CONFIGURATION
    // ============================================================================

    struct ThreatIndicatorConfig {
        bool enabled = false;

        // Display style
        bool showArrows = true;                     // Arrows pointing to threats
        bool showDamageIndicator = true;            // Red flash when taking damage
        bool showProximityWarning = true;           // Warning when enemy is close

        // Arrow settings
        float arrowDistance = 50.0f;                // Distance from screen center
        float arrowSize = 20.0f;
        float arrowThickness = 3.0f;
        bool arrowFade = true;                      // Fade based on threat distance

        // Damage indicator
        float damageFlashDuration = 0.5f;
        float damageFlashAlpha = 0.3f;
        bool directionalDamage = true;              // Show direction damage came from

        // Proximity warning
        float proximityThreshold = 20.0f;           // World units
        bool pulseEffect = true;

        // Colors
        MinimalD3D11::Color arrowColor = MinimalD3D11::Color(255, 50, 50, 255);
        MinimalD3D11::Color damageColor = MinimalD3D11::Color(255, 0, 0, 100);
        MinimalD3D11::Color proximityColor = MinimalD3D11::Color(255, 100, 0, 200);
    };

    // ============================================================================
    // TRAJECTORY/TRACER CONFIGURATION
    // ============================================================================

    struct TracerConfig {
        bool enabled = false;

        // Projectile tracers
        bool showProjectiles = true;
        float projectileTrailLength = 50.0f;        // Pixels
        float projectileThickness = 2.0f;
        bool projectileFade = true;                 // Fade trail over length

        // Grenade arcs
        bool showGrenadeArc = true;
        int arcSegments = 20;
        float arcThickness = 2.0f;
        bool showLandingMarker = true;
        float landingMarkerSize = 15.0f;

        // Aim prediction
        bool showAimPrediction = false;
        float predictionTime = 1.0f;                // Seconds ahead
        bool showLeadIndicator = false;             // Where to aim for moving targets

        // Colors
        MinimalD3D11::Color projectileColor = MinimalD3D11::Color(255, 255, 0, 255);
        MinimalD3D11::Color grenadeArcColor = MinimalD3D11::Color(255, 100, 0, 200);
        MinimalD3D11::Color landingColor = MinimalD3D11::Color(255, 50, 50, 255);
        MinimalD3D11::Color predictionColor = MinimalD3D11::Color(100, 255, 100, 150);
    };

    // ============================================================================
    // COMPASS CONFIGURATION
    // ============================================================================

    struct CompassConfig {
        bool enabled = false;

        // Position and size
        float posY = 30.0f;                         // Y position (centered horizontally)
        float width = 400.0f;
        float height = 30.0f;
        float fieldOfView = 180.0f;                 // Degrees shown on compass

        // Visual
        bool showBackground = true;
        bool showBorder = true;
        bool showDegrees = true;
        int degreeInterval = 15;                    // Show degree every N degrees
        bool showCardinals = true;                  // N/S/E/W
        bool showMarkers = true;                    // Custom waypoint markers
        float backgroundAlpha = 0.6f;

        // Colors
        MinimalD3D11::Color backgroundColor = MinimalD3D11::Color(20, 20, 20, 150);
        MinimalD3D11::Color borderColor = MinimalD3D11::Color(80, 80, 80, 255);
        MinimalD3D11::Color cardinalColor = MinimalD3D11::Color(255, 200, 100, 255);
        MinimalD3D11::Color degreeColor = MinimalD3D11::Color(150, 150, 150, 255);
        MinimalD3D11::Color markerColor = MinimalD3D11::Color(255, 100, 100, 255);
    };

    // ============================================================================
    // KILL FEED / EVENT LOG CONFIGURATION
    // ============================================================================

    struct KillFeedConfig {
        bool enabled = false;

        // Position
        float posX = -10.0f;                        // Negative = from right edge
        float posY = 10.0f;
        float width = 300.0f;

        // Display
        int maxEntries = 5;
        float entryDuration = 5.0f;                 // Seconds
        float entryHeight = 24.0f;
        float spacing = 4.0f;
        bool fadeOut = true;
        bool slideIn = true;

        // Visual
        bool showBackground = true;
        bool showWeaponIcon = true;
        bool showHeadshotIcon = true;
        float backgroundAlpha = 0.5f;
        float iconSize = 16.0f;

        // Colors
        MinimalD3D11::Color backgroundColor = MinimalD3D11::Color(0, 0, 0, 128);
        MinimalD3D11::Color killerColor = MinimalD3D11::Color(255, 100, 100, 255);
        MinimalD3D11::Color victimColor = MinimalD3D11::Color(100, 100, 255, 255);
        MinimalD3D11::Color selfKillColor = MinimalD3D11::Color(255, 215, 0, 255);
        MinimalD3D11::Color weaponColor = MinimalD3D11::Color(200, 200, 200, 255);
    };

    // ============================================================================
    // MASTER ESP CONFIGURATION
    // ============================================================================

    struct ESPConfig {
        // Sub-configurations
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
        ESPColorPalette colors = ESPColorPalette::CreateDefault();

        // Global settings
        bool globalEnabled = true;
        float globalAlpha = 1.0f;                   // Master alpha for all ESP
        bool respectOcclusion = true;              // Don't show through walls (if data available)
        bool drawOutlines = true;                   // Draw text outlines for visibility
        float outlineThickness = 1.0f;

        // DPI scaling for fonts (1.0 = 96 DPI / 100%, 1.5 = 144 DPI / 150%)
        float dpiScale = 1.0f;

        // Performance settings
        int updateRate = 60;                        // Updates per second
        bool useBatching = true;                    // Batch draw calls

        // Hotkey toggle (key code, 0 = disabled)
        int toggleKey = 0;
        int itemESPToggleKey = 0;
        int playerESPToggleKey = 0;
    };

    // ============================================================================
    // DATA STRUCTURES FOR ESP ELEMENTS
    // ============================================================================

    struct Vec2 {
        float x, y;
        Vec2() : x(0), y(0) {}
        Vec2(float x_, float y_) : x(x_), y(y_) {}

        Vec2 operator+(const Vec2& other) const { return Vec2(x + other.x, y + other.y); }
        Vec2 operator-(const Vec2& other) const { return Vec2(x - other.x, y - other.y); }
        Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
        float Length() const { return sqrtf(x * x + y * y); }
        float DistanceTo(const Vec2& other) const { return (*this - other).Length(); }
    };

    struct Vec3 {
        float x, y, z;
        Vec3() : x(0), y(0), z(0) {}
        Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

        Vec3 operator+(const Vec3& other) const { return Vec3(x + other.x, y + other.y, z + other.z); }
        Vec3 operator-(const Vec3& other) const { return Vec3(x - other.x, y - other.y, z - other.z); }
        Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
        float Length() const { return sqrtf(x * x + y * y + z * z); }
        float DistanceTo(const Vec3& other) const { return (*this - other).Length(); }
        Vec2 XY() const { return Vec2(x, y); }
        Vec2 XZ() const { return Vec2(x, z); }
    };

    struct Rect {
        float x, y, width, height;
        Rect() : x(0), y(0), width(0), height(0) {}
        Rect(float x_, float y_, float w_, float h_) : x(x_), y(y_), width(w_), height(h_) {}

        Vec2 TopLeft() const { return Vec2(x, y); }
        Vec2 TopRight() const { return Vec2(x + width, y); }
        Vec2 BottomLeft() const { return Vec2(x, y + height); }
        Vec2 BottomRight() const { return Vec2(x + width, y + height); }
        Vec2 Center() const { return Vec2(x + width / 2, y + height / 2); }
        bool Contains(const Vec2& p) const { return p.x >= x && p.x <= x + width && p.y >= y && p.y <= y + height; }
    };

    // ============================================================================
    // WORLD-TO-SCREEN CALLBACK TYPES
    // ============================================================================
    //
    // W2SFunc: Converts a 3D world position to 2D screen coordinates.
    //   - Returns true if the point is visible (in front of camera, on screen)
    //   - Returns false if the point is behind camera or off-screen
    //   - outScreen receives the screen coordinates if visible
    //
    // W2SInitFunc: Called once per frame in BeginFrame to allow caching
    //   - Use this to cache view/projection matrices, screen dimensions, etc.
    //   - userData is passed through from SetWorld2Screen
    //
    // W2SBoxFunc: Converts a 3D world position + bounds to a 2D screen box.
    //   - Used for player bounding boxes where you need a Rect, not just a point
    //   - Returns true if any part of the box is visible
    //   - outBox receives the screen-space bounding box
    //
    // ============================================================================

    using W2SFunc = bool(*)(const Vec3& worldPos, Vec2& outScreen, void* userData);
    using W2SInitFunc = void(*)(void* userData);
    using W2SBoxFunc = bool(*)(const Vec3& worldPos, const Vec3& bounds, Rect& outBox, void* userData);

    // Item data structure - fixed size, no heap allocation
    struct ItemData {
        Vec2 screenPos;                             // Screen position
        Vec3 worldPos;                              // World position (for 3D FOV stacking)
        char name[NAME_MAX_LEN];                    // Fixed buffer for name
        char description[DESC_MAX_LEN];             // Fixed buffer for description
        ItemRarity rarity = ItemRarity::Common;
        MinimalD3D11::Color customColor;            // Used when rarity == Custom
        float worldDistance = 0.0f;                 // Distance in world units
        bool isVisible = true;                      // Is item occluded?
        int priority = 0;                           // For custom sorting
        void* userData = nullptr;                   // User data pointer
        uint32_t itemId = 0;                        // Item type ID for FOV stacking (0 = auto-hash from name)
        bool hasWorldPos = false;                   // True if worldPos is valid (set via AddItem3D)

        ItemData() : worldPos(0,0,0) { name[0] = '\0'; description[0] = '\0'; }
    };

    // Player relationship
    enum class PlayerRelation {
        Friendly,
        Enemy,
        Neutral,
        Self
    };

    // Player data structure - fixed size, no heap allocation
    struct PlayerData {
        Rect screenBox;                             // Bounding box on screen
        Vec3 worldPos;                              // World position (for 3D calculations)
        Vec3 bounds;                                // Bounding box dimensions in world units
        char name[NAME_MAX_LEN];                    // Fixed buffer for name
        char className[NAME_MAX_LEN];               // Fixed buffer for class
        char guildName[NAME_MAX_LEN];               // Fixed buffer for guild
        int level = 0;
        float currentHealth = 100.0f;
        float maxHealth = 100.0f;
        float currentMana = 100.0f;
        float maxMana = 100.0f;
        float worldDistance = 0.0f;
        PlayerRelation relation = PlayerRelation::Neutral;
        bool isVisible = true;
        bool hasWorldPos = false;                   // True if worldPos is valid (set via AddPlayer3D)
        Vec2 headPos;                               // Head position for head dot
        void* userData = nullptr;

        PlayerData() : worldPos(0,0,0), bounds(0,0,0) { name[0] = '\0'; className[0] = '\0'; guildName[0] = '\0'; }
    };

    // Waypoint data structure - fixed size, no heap allocation
    struct WaypointData {
        Vec2 screenPos;
        Vec3 worldPos;                              // World position (for 3D calculations)
        char name[NAME_MAX_LEN];                    // Fixed buffer for name
        MinimalD3D11::Color color;
        float worldDistance = 0.0f;
        bool isVisible = true;
        bool hasWorldPos = false;                   // True if worldPos is valid (set via AddWaypoint3D)

        WaypointData() : worldPos(0,0,0) { name[0] = '\0'; }
    };

    // Cluster for anti-clutter grouping - fixed size, no heap allocation
    struct ItemCluster {
        Vec2 centerPos;
        const ItemData* items[MAX_CLUSTER_ITEMS];   // Fixed array of item pointers
        int itemCount = 0;
        bool expanded = false;
    };

    // FOV Stack for grouping same-name items in same view direction
    struct FOVStack {
        uint32_t itemId;                            // Item type ID (hash or user-provided)
        Vec2 displayPos;                            // Average screen position
        const ItemData* items[MAX_STACK_ITEMS];     // Stacked items
        int count = 0;                              // Number of items in stack
        float minDistance = 0.0f;                   // Closest item distance (for "Xm+" display)
        ItemRarity highestRarity = ItemRarity::Common; // Highest rarity in stack for color
    };

    // Name hash cache entry for auto-ID generation
    struct NameHashCacheEntry {
        char name[NAME_MAX_LEN];
        uint32_t hash;
    };

    // Radar blip data
    struct RadarBlip {
        Vec2 worldPos;                              // World position relative to player
        float facingAngle = 0.0f;                   // Direction entity is facing (radians)
        MinimalD3D11::Color color;
        float size = 4.0f;
        bool showDirection = false;
        bool isPlayer = false;
    };

    // Alert data - fixed size, no heap allocation
    struct AlertData {
        char message[MSG_MAX_LEN];                  // Fixed buffer for message
        AlertType type = AlertType::Info;
        float duration = 3.0f;
        float timeRemaining = 3.0f;
        float alpha = 0.0f;                         // For fade animation
        float yOffset = 0.0f;                       // For slide animation
        MinimalD3D11::Color customColor;

        AlertData() { message[0] = '\0'; }
    };

    // Kill feed entry - fixed size, no heap allocation
    struct KillFeedEntry {
        char killerName[NAME_MAX_LEN];              // Fixed buffer
        char victimName[NAME_MAX_LEN];              // Fixed buffer
        char weaponName[NAME_MAX_LEN];              // Fixed buffer
        bool headshot = false;
        bool isSelfKill = false;                    // Player got the kill
        float timeRemaining = 5.0f;
        float alpha = 1.0f;

        KillFeedEntry() { killerName[0] = '\0'; victimName[0] = '\0'; weaponName[0] = '\0'; }
    };

    // Projectile tracer data
    struct ProjectileData {
        Vec2 startPos;
        Vec2 endPos;
        Vec3 startWorldPos;                         // World position of start point (for 3D calculations)
        Vec3 endWorldPos;                           // World position of end point (for 3D calculations)
        Vec2 velocity;
        MinimalD3D11::Color color;
        float lifetime = 0.0f;
        bool hasWorldPos = false;                   // True if world positions are valid (set via AddProjectile3D)
        bool startVisible = true;                   // True if start point is in front of camera
        bool endVisible = true;                     // True if end point is in front of camera
    };

    // Threat data
    struct ThreatData {
        float angle = 0.0f;                         // Direction of threat (radians from player facing)
        float distance = 0.0f;
        float intensity = 1.0f;                     // For fading
        bool isDamage = false;                      // Was this from taking damage?
    };

    // Bone/skeleton joint for skeleton ESP
    struct BoneJoint {
        Vec2 screenPos;
        Vec3 worldPos;                              // World position (for 3D calculations)
        bool isVisible = true;
        bool hasWorldPos = false;                   // True if worldPos is valid
    };

    // Skeleton connection - fixed size, no heap allocation
    struct SkeletonConnection {
        int jointA;
        int jointB;
    };

    struct SkeletonData {
        BoneJoint joints[MAX_SKELETON_JOINTS];          // Fixed array of joints
        SkeletonConnection connections[MAX_SKELETON_CONNECTIONS]; // Fixed array of connections
        int jointCount = 0;
        int connectionCount = 0;
        MinimalD3D11::Color color;
    };

    // ============================================================================
    // ESP CONTEXT - Main rendering class
    // ============================================================================

    class ESPContext {
    private:
        MinimalD3D11::Context* m_draw = nullptr;
        ESPConfig m_config;

        // Frame data - static arrays for zero-allocation per-frame operation
        ItemData m_items[MAX_ITEMS];
        int m_itemCount = 0;

        PlayerData m_players[MAX_PLAYERS];
        int m_playerCount = 0;

        WaypointData m_waypoints[MAX_WAYPOINTS];
        int m_waypointCount = 0;

        ItemCluster m_itemClusters[MAX_ITEM_CLUSTERS];
        int m_clusterCount = 0;

        FOVStack m_fovStacks[MAX_FOV_STACKS];
        int m_fovStackCount = 0;

        // Name hash cache for auto-ID generation (persistent across frames)
        NameHashCacheEntry m_nameHashCache[MAX_NAME_HASH_CACHE];
        int m_nameHashCacheCount = 0;

        RadarBlip m_radarBlips[MAX_RADAR_BLIPS];
        int m_radarBlipCount = 0;

        AlertData m_alerts[MAX_ALERTS];
        int m_alertCount = 0;

        KillFeedEntry m_killFeed[MAX_KILL_FEED];
        int m_killFeedCount = 0;

        ProjectileData m_projectiles[MAX_PROJECTILES];
        int m_projectileCount = 0;

        ThreatData m_threats[MAX_THREATS];
        int m_threatCount = 0;

        SkeletonData m_skeletons[MAX_SKELETONS];
        int m_skeletonCount = 0;

        // Anti-overlap: store placed label AABBs (x, y, width, height)
        struct LabelRect { float x, y, w, h; };
        LabelRect m_labelRects[MAX_LABEL_RECTS];
        int m_labelRectCount = 0;

        int m_screenWidth = 0;
        int m_screenHeight = 0;
        bool m_frameActive = false;

        // Player state for radar/compass
        float m_playerFacing = 0.0f;                // Player facing angle in radians
        Vec2 m_playerWorldPos;                      // Player world position

        // Hit marker state
        float m_hitMarkerTimer = 0.0f;
        bool m_hitMarkerHeadshot = false;

        // Damage indicator state
        float m_damageFlashTimer = 0.0f;
        float m_lastDamageAngle = 0.0f;

        // FPS counter
        int m_fps = 0;
        float m_fpsTimer = 0.0f;
        int m_frameCount = 0;

        // World-to-Screen callbacks
        W2SFunc m_w2sFunc = nullptr;
        W2SInitFunc m_w2sInitFunc = nullptr;
        W2SBoxFunc m_w2sBoxFunc = nullptr;
        void* m_w2sUserData = nullptr;

        // Skeleton occlusion - level geometry and camera
        const LevelGeometry* m_levelGeometry = nullptr;
        Vec3 m_cameraPos;
        Vec3 m_playerWorldPos3D;                    // 3D player world position

        // Helper for skeleton occlusion (defined after LevelGeometry)
        inline bool CheckPointVisible(const Vec3& worldPos) const;

        // Cached cardinal text metrics (updated when font size changes)
        mutable float m_cachedCardinalWidths[4] = {0, 0, 0, 0};  // N, S, E, W
        mutable float m_cachedCardinalTextHeight = 0;
        mutable float m_cachedCardinalFontSize = 0;
        mutable float m_cachedCardinalOutline = -1.0f;

    public:
        // ========================================================================
        // INITIALIZATION
        // ========================================================================

        bool Init(MinimalD3D11::Context* context) {
            if (!context) return false;
            m_draw = context;
            return true;
        }

        void SetScreenSize(int width, int height) {
            m_screenWidth = width;
            m_screenHeight = height;
        }

        // ========================================================================
        // WORLD-TO-SCREEN SETUP
        // ========================================================================

        // Set the World-to-Screen callback function
        // w2sFunc: Required - converts 3D world pos to 2D screen pos
        // initFunc: Optional - called once per BeginFrame to cache matrices
        // boxFunc: Optional - converts 3D pos + bounds to screen Rect (for players)
        // userData: Optional - passed to all callbacks
        void SetWorld2Screen(W2SFunc w2sFunc, W2SInitFunc initFunc = nullptr,
                             W2SBoxFunc boxFunc = nullptr, void* userData = nullptr) {
            m_w2sFunc = w2sFunc;
            m_w2sInitFunc = initFunc;
            m_w2sBoxFunc = boxFunc;
            m_w2sUserData = userData;
        }

        // Check if W2S is configured
        bool HasWorld2Screen() const { return m_w2sFunc != nullptr; }

        // Direct access to W2S function (for manual use)
        bool WorldToScreen(const Vec3& worldPos, Vec2& outScreen) const {
            if (!m_w2sFunc) return false;
            return m_w2sFunc(worldPos, outScreen, m_w2sUserData);
        }

        // Set level geometry for skeleton occlusion checking
        void SetLevelGeometry(const LevelGeometry* level, const Vec3& cameraPos) {
            m_levelGeometry = level;
            m_cameraPos = cameraPos;
        }

        // Clear level geometry (disables occlusion checking)
        void ClearLevelGeometry() {
            m_levelGeometry = nullptr;
        }

        // ========================================================================
        // CONFIGURATION ACCESS
        // ========================================================================

        ESPConfig& GetConfig() { return m_config; }
        const ESPConfig& GetConfig() const { return m_config; }
        void SetConfig(const ESPConfig& config) { m_config = config; }

        ItemESPConfig& GetItemConfig() { return m_config.itemESP; }
        PlayerESPConfig& GetPlayerConfig() { return m_config.playerESP; }
        WorldESPConfig& GetWorldConfig() { return m_config.worldESP; }
        RadarConfig& GetRadarConfig() { return m_config.radar; }
        CrosshairConfig& GetCrosshairConfig() { return m_config.crosshair; }
        InfoPanelConfig& GetInfoPanelConfig() { return m_config.infoPanel; }
        AlertConfig& GetAlertConfig() { return m_config.alerts; }
        ESPColorPalette& GetColors() { return m_config.colors; }

        // ========================================================================
        // FRAME MANAGEMENT
        // ========================================================================

        void BeginFrame(float deltaTime = 0.016f) {
            // Reset counts - no memory operations needed
            m_itemCount = 0;
            m_playerCount = 0;
            m_waypointCount = 0;
            m_clusterCount = 0;
            m_radarBlipCount = 0;
            m_projectileCount = 0;
            m_threatCount = 0;
            m_skeletonCount = 0;
            m_labelRectCount = 0;
            m_frameActive = true;

            // Call W2S init callback if set (allows caching view/proj matrices)
            if (m_w2sInitFunc) {
                m_w2sInitFunc(m_w2sUserData);
            }

            // Update timers
            UpdateTimers(deltaTime);
        }

        void EndFrame() {
            m_frameActive = false;
        }

        // Set player state for radar/compass (2D)
        void SetPlayerState(const Vec2& worldPos, float facingAngle) {
            m_playerWorldPos = worldPos;
            m_playerFacing = facingAngle;
        }

        // Set player state for radar/compass (3D) - uses X,Z for 2D position
        void SetPlayerState3D(const Vec3& worldPos, float facingAngle) {
            m_playerWorldPos3D = worldPos;
            m_playerWorldPos = worldPos.XZ();  // Use X,Z as 2D coordinates
            m_playerFacing = facingAngle;
        }

        // ========================================================================
        // DATA INPUT - Add elements to render this frame
        // All functions use const char* to avoid std::string allocations
        // ========================================================================

        void AddItem(const Vec2& screenPos, const char* name, ItemRarity rarity = ItemRarity::Common,
                     const char* description = nullptr, float worldDistance = 0.0f, bool isVisible = true,
                     uint32_t itemId = 0) {
            if (!m_frameActive || m_itemCount >= MAX_ITEMS) return;

            ItemData& item = m_items[m_itemCount++];
            item.screenPos = screenPos;
            SafeStrCopy(item.name, name, NAME_MAX_LEN);
            SafeStrCopy(item.description, description, DESC_MAX_LEN);
            item.rarity = rarity;
            item.worldDistance = worldDistance;
            item.isVisible = isVisible;
            item.priority = 0;
            item.userData = nullptr;
            item.itemId = itemId ? itemId : GetOrCreateNameHash(name);
        }

        // Direct access version - returns pointer to write into, or nullptr if full
        ItemData* AddItemDirect() {
            if (!m_frameActive || m_itemCount >= MAX_ITEMS) return nullptr;
            return &m_items[m_itemCount++];
        }

        void AddPlayer(const Rect& screenBox, const char* name,
                       float currentHealth, float maxHealth,
                       float currentMana = 0, float maxMana = 0,
                       PlayerRelation relation = PlayerRelation::Neutral,
                       float worldDistance = 0.0f, bool isVisible = true) {
            if (!m_frameActive || m_playerCount >= MAX_PLAYERS) return;

            PlayerData& player = m_players[m_playerCount++];
            player.screenBox = screenBox;
            SafeStrCopy(player.name, name, NAME_MAX_LEN);
            player.className[0] = '\0';
            player.guildName[0] = '\0';
            player.level = 0;
            player.currentHealth = currentHealth;
            player.maxHealth = maxHealth;
            player.currentMana = currentMana;
            player.maxMana = maxMana;
            player.relation = relation;
            player.worldDistance = worldDistance;
            player.isVisible = isVisible;
            player.headPos = Vec2(screenBox.x + screenBox.width / 2, screenBox.y);
            player.userData = nullptr;
        }

        // Direct access version - returns pointer to write into, or nullptr if full
        PlayerData* AddPlayerDirect() {
            if (!m_frameActive || m_playerCount >= MAX_PLAYERS) return nullptr;
            return &m_players[m_playerCount++];
        }

        void AddWaypoint(const Vec2& screenPos, const char* name,
                         const MinimalD3D11::Color& color, float worldDistance = 0.0f) {
            if (!m_frameActive || m_waypointCount >= MAX_WAYPOINTS) return;

            WaypointData& wp = m_waypoints[m_waypointCount++];
            wp.screenPos = screenPos;
            SafeStrCopy(wp.name, name, NAME_MAX_LEN);
            wp.color = color;
            wp.worldDistance = worldDistance;
            wp.isVisible = true;
        }

        // Add radar blip (world position relative to player)
        void AddRadarBlip(const Vec2& worldPos, const MinimalD3D11::Color& color,
                          float size = 4.0f, bool isPlayer = false, float facingAngle = 0.0f) {
            if (m_radarBlipCount >= MAX_RADAR_BLIPS) return;

            RadarBlip& blip = m_radarBlips[m_radarBlipCount++];
            blip.worldPos = worldPos;
            blip.color = color;
            blip.size = size;
            blip.isPlayer = isPlayer;
            blip.facingAngle = facingAngle;
            blip.showDirection = isPlayer;
        }

        // Add alert notification (alerts persist across frames until expired)
        void AddAlert(const char* message, AlertType type = AlertType::Info, float duration = 0.0f) {
            // Shift existing alerts if at capacity
            if (m_alertCount >= MAX_ALERTS) {
                for (int i = 0; i < MAX_ALERTS - 1; i++) {
                    m_alerts[i] = m_alerts[i + 1];
                }
                m_alertCount = MAX_ALERTS - 1;
            }

            AlertData& alert = m_alerts[m_alertCount++];
            SafeStrCopy(alert.message, message, MSG_MAX_LEN);
            alert.type = type;
            alert.duration = (duration > 0) ? duration : m_config.alerts.defaultDuration;
            alert.timeRemaining = alert.duration;
            alert.alpha = 0.0f;
        }

        // Add kill feed entry (kill feed persists across frames until expired)
        void AddKillFeedEntry(const char* killer, const char* victim,
                              const char* weapon = nullptr, bool headshot = false, bool isSelf = false) {
            // Shift existing entries if at capacity
            if (m_killFeedCount >= MAX_KILL_FEED) {
                for (int i = 0; i < MAX_KILL_FEED - 1; i++) {
                    m_killFeed[i] = m_killFeed[i + 1];
                }
                m_killFeedCount = MAX_KILL_FEED - 1;
            }

            KillFeedEntry& entry = m_killFeed[m_killFeedCount++];
            SafeStrCopy(entry.killerName, killer, NAME_MAX_LEN);
            SafeStrCopy(entry.victimName, victim, NAME_MAX_LEN);
            SafeStrCopy(entry.weaponName, weapon, NAME_MAX_LEN);
            entry.headshot = headshot;
            entry.isSelfKill = isSelf;
            entry.timeRemaining = m_config.killFeed.entryDuration;
            entry.alpha = 1.0f;
        }

        // Add threat indicator
        void AddThreat(float angle, float distance, float intensity = 1.0f) {
            if (m_threatCount >= MAX_THREATS) return;

            ThreatData& threat = m_threats[m_threatCount++];
            threat.angle = angle;
            threat.distance = distance;
            threat.intensity = intensity;
            threat.isDamage = false;
        }

        // Trigger damage indicator
        void TriggerDamageIndicator(float fromAngle) {
            m_damageFlashTimer = m_config.threatIndicator.damageFlashDuration;
            m_lastDamageAngle = fromAngle;
        }

        // Trigger hit marker
        void TriggerHitMarker(bool headshot = false) {
            m_hitMarkerTimer = m_config.crosshair.hitMarkerDuration;
            m_hitMarkerHeadshot = headshot;
        }

        // Add skeleton for bone ESP - returns pointer to write into, or nullptr if full
        SkeletonData* AddSkeletonDirect() {
            if (m_skeletonCount >= MAX_SKELETONS) return nullptr;
            return &m_skeletons[m_skeletonCount++];
        }

        // Add skeleton by copy (use AddSkeletonDirect for zero-copy)
        void AddSkeleton(const SkeletonData& skeleton) {
            if (m_skeletonCount >= MAX_SKELETONS) return;
            m_skeletons[m_skeletonCount++] = skeleton;
        }

        // Add projectile tracer
        void AddProjectile(const Vec2& start, const Vec2& end, const MinimalD3D11::Color& color) {
            if (m_projectileCount >= MAX_PROJECTILES) return;

            ProjectileData& proj = m_projectiles[m_projectileCount++];
            proj.startPos = start;
            proj.endPos = end;
            proj.color = color;
            proj.lifetime = 0.0f;
        }

        // ========================================================================
        // 3D WORLD API - Uses World2Screen callback to convert positions
        // Requires SetWorld2Screen() to be called first
        // ========================================================================

        // Add item at 3D world position - automatically converts to screen space
        // Returns true if item was added (visible on screen), false if off-screen or W2S not set
        bool AddItem3D(const Vec3& worldPos, const char* name, ItemRarity rarity = ItemRarity::Common,
                       const char* description = nullptr, uint32_t itemId = 0) {
            if (!m_frameActive || !m_w2sFunc || m_itemCount >= MAX_ITEMS) return false;

            Vec2 screenPos;
            if (!m_w2sFunc(worldPos, screenPos, m_w2sUserData)) return false;

            float worldDistance = m_playerWorldPos3D.DistanceTo(worldPos);

            ItemData& item = m_items[m_itemCount++];
            item.screenPos = screenPos;
            item.worldPos = worldPos;
            item.hasWorldPos = true;
            SafeStrCopy(item.name, name, NAME_MAX_LEN);
            SafeStrCopy(item.description, description, DESC_MAX_LEN);
            item.rarity = rarity;
            item.worldDistance = worldDistance;
            item.isVisible = true;
            item.priority = 0;
            item.userData = nullptr;
            item.itemId = itemId ? itemId : GetOrCreateNameHash(name);
            return true;
        }

        // Add player at 3D world position with bounding box dimensions
        // bounds: Vec3(width, height, depth) of the player hitbox
        // Returns true if player was added (visible on screen)
        bool AddPlayer3D(const Vec3& worldPos, const Vec3& bounds, const char* name,
                         float currentHealth, float maxHealth,
                         float currentMana = 0, float maxMana = 0,
                         PlayerRelation relation = PlayerRelation::Neutral) {
            if (!m_frameActive || !m_w2sFunc || m_playerCount >= MAX_PLAYERS) return false;

            Rect screenBox;
            float worldDistance = m_playerWorldPos3D.DistanceTo(worldPos);

            // Use box callback if available, otherwise compute from corners
            if (m_w2sBoxFunc) {
                if (!m_w2sBoxFunc(worldPos, bounds, screenBox, m_w2sUserData)) return false;
            } else {
                // Fallback: project center and estimate box size from distance
                Vec2 screenCenter;
                if (!m_w2sFunc(worldPos, screenCenter, m_w2sUserData)) return false;

                // Project top of head to get approximate height
                Vec3 headPos = worldPos;
                headPos.y += bounds.y;
                Vec2 screenHead;
                if (!m_w2sFunc(headPos, screenHead, m_w2sUserData)) {
                    screenHead = screenCenter;
                }

                float screenHeight = fabsf(screenCenter.y - screenHead.y) * 2.0f;
                if (screenHeight < 20.0f) screenHeight = 20.0f;
                float screenWidth = screenHeight * (bounds.x / bounds.y);

                screenBox = Rect(screenCenter.x - screenWidth / 2,
                                screenHead.y,
                                screenWidth, screenHeight);
            }

            PlayerData& player = m_players[m_playerCount++];
            player.screenBox = screenBox;
            player.worldPos = worldPos;
            player.bounds = bounds;
            player.hasWorldPos = true;
            SafeStrCopy(player.name, name, NAME_MAX_LEN);
            player.className[0] = '\0';
            player.guildName[0] = '\0';
            player.level = 0;
            player.currentHealth = currentHealth;
            player.maxHealth = maxHealth;
            player.currentMana = currentMana;
            player.maxMana = maxMana;
            player.relation = relation;
            player.worldDistance = worldDistance;
            player.isVisible = true;
            player.headPos = Vec2(screenBox.x + screenBox.width / 2, screenBox.y);
            player.userData = nullptr;
            return true;
        }

        // Add waypoint at 3D world position
        bool AddWaypoint3D(const Vec3& worldPos, const char* name, const MinimalD3D11::Color& color) {
            if (!m_frameActive || !m_w2sFunc || m_waypointCount >= MAX_WAYPOINTS) return false;

            Vec2 screenPos;
            if (!m_w2sFunc(worldPos, screenPos, m_w2sUserData)) return false;

            float worldDistance = m_playerWorldPos3D.DistanceTo(worldPos);

            WaypointData& wp = m_waypoints[m_waypointCount++];
            wp.screenPos = screenPos;
            wp.worldPos = worldPos;
            wp.hasWorldPos = true;
            SafeStrCopy(wp.name, name, NAME_MAX_LEN);
            wp.color = color;
            wp.worldDistance = worldDistance;
            wp.isVisible = true;
            return true;
        }

        // Add radar blip from 3D world position (uses X,Z as 2D position relative to player)
        // Note: Z is negated so positive Z (forward in 3D space) appears at top of radar
        void AddRadarBlip3D(const Vec3& worldPos, const MinimalD3D11::Color& color,
                           float size = 4.0f, bool isPlayer = false, float facingAngle = 0.0f) {
            Vec2 relPos(worldPos.x - m_playerWorldPos3D.x, -(worldPos.z - m_playerWorldPos3D.z));
            AddRadarBlip(relPos, color, size, isPlayer, facingAngle);
        }

        // Add projectile tracer from 3D world positions
        bool AddProjectile3D(const Vec3& startWorld, const Vec3& endWorld, const MinimalD3D11::Color& color) {
            if (!m_w2sFunc || m_projectileCount >= MAX_PROJECTILES) return false;

            Vec2 startScreen, endScreen;
            bool startVisible = m_w2sFunc(startWorld, startScreen, m_w2sUserData);
            bool endVisible = m_w2sFunc(endWorld, endScreen, m_w2sUserData);

            // Both endpoints must be visible (in front of camera)
            // If one is behind camera, W2S returns invalid screen coords causing artifacts
            if (!startVisible || !endVisible) return false;

            ProjectileData& proj = m_projectiles[m_projectileCount++];
            proj.startPos = startScreen;
            proj.endPos = endScreen;
            proj.startWorldPos = startWorld;
            proj.endWorldPos = endWorld;
            proj.color = color;
            proj.lifetime = 0.0f;
            proj.hasWorldPos = true;
            proj.startVisible = startVisible;
            proj.endVisible = endVisible;
            return true;
        }

        // Add threat indicator from 3D attacker position
        void AddThreat3D(const Vec3& attackerWorldPos, float intensity = 1.0f) {
            Vec3 dir = attackerWorldPos - m_playerWorldPos3D;
            float angle = atan2f(dir.x, dir.z);  // Angle from player facing direction
            float distance = dir.Length();
            AddThreat(angle - m_playerFacing, distance, intensity);
        }

        // ========================================================================
        // RENDERING
        // ========================================================================

        void Render() {
            if (!m_draw || !m_config.globalEnabled) return;

            // Render order: back to front

            // Background elements first
            if (m_config.radar.enabled) {
                RenderRadar();
            }

            if (m_config.compass.enabled) {
                RenderCompass();
            }

            // World ESP
            if (m_config.itemESP.enabled) {
                ProcessAndRenderItems();
            }

            if (m_config.playerESP.enabled) {
                RenderPlayers();
            }

            if (m_config.worldESP.enabled) {
                RenderWaypoints();
            }

            // Skeletons
            RenderSkeletons();

            // Tracers
            if (m_config.tracers.enabled) {
                RenderTracers();
            }

            // Threat indicators
            if (m_config.threatIndicator.enabled) {
                RenderThreatIndicators();
            }

            // HUD elements on top
            if (m_config.crosshair.enabled) {
                RenderCrosshair();
            }

            if (m_config.infoPanel.enabled) {
                RenderInfoPanel();
            }

            if (m_config.alerts.enabled) {
                RenderAlerts();
            }

            if (m_config.killFeed.enabled) {
                RenderKillFeed();
            }
        }

    private:
        // ========================================================================
        // HELPER FUNCTIONS
        // ========================================================================

        // DPI-scaled font size helper (supports fractional sizes)
        float ScaledFontSize(float baseSize) const {
            return baseSize * m_config.dpiScale;
        }

        // Get or create a hash for an item name (cached across frames)
        uint32_t GetOrCreateNameHash(const char* name) {
            if (!name || !name[0]) return 0;

            // Search cache
            for (int i = 0; i < m_nameHashCacheCount; i++) {
                if (strcmp(m_nameHashCache[i].name, name) == 0) {
                    return m_nameHashCache[i].hash;
                }
            }

            // Not found - create new entry
            uint32_t hash = HashString(name);
            if (m_nameHashCacheCount < MAX_NAME_HASH_CACHE) {
                SafeStrCopy(m_nameHashCache[m_nameHashCacheCount].name, name, NAME_MAX_LEN);
                m_nameHashCache[m_nameHashCacheCount].hash = hash;
                m_nameHashCacheCount++;
            }
            return hash;
        }

        MinimalD3D11::Color GetRarityColor(ItemRarity rarity) const {
            switch (rarity) {
                case ItemRarity::Common:     return m_config.colors.rarityCommon;
                case ItemRarity::Uncommon:   return m_config.colors.rarityUncommon;
                case ItemRarity::Rare:       return m_config.colors.rarityRare;
                case ItemRarity::Epic:       return m_config.colors.rarityEpic;
                case ItemRarity::Legendary:  return m_config.colors.rarityLegendary;
                case ItemRarity::Mythic:     return m_config.colors.rarityMythic;
                case ItemRarity::Quest:      return m_config.colors.rarityQuest;
                case ItemRarity::Junk:       return m_config.colors.rarityJunk;
                default:                     return m_config.colors.rarityCommon;
            }
        }

        MinimalD3D11::Color GetPlayerBoxColor(PlayerRelation relation) const {
            switch (relation) {
                case PlayerRelation::Friendly: return m_config.colors.playerBoxFriendly;
                case PlayerRelation::Enemy:    return m_config.colors.playerBoxEnemy;
                case PlayerRelation::Neutral:  return m_config.colors.playerBoxNeutral;
                case PlayerRelation::Self:     return m_config.colors.playerBoxSelf;
                default:                       return m_config.colors.playerBoxNeutral;
            }
        }

        MinimalD3D11::Color GetHealthColor(float percent) const {
            if (percent > 0.66f) return m_config.colors.healthHigh;
            if (percent > 0.33f) return m_config.colors.healthMedium;
            return m_config.colors.healthLow;
        }

        MinimalD3D11::Color ApplyAlpha(const MinimalD3D11::Color& c, float alpha) const {
            return MinimalD3D11::Color(c.r, c.g, c.b, (uint8_t)(c.a * alpha * m_config.globalAlpha));
        }

        bool ShouldShowRarity(ItemRarity rarity) const {
            const auto& cfg = m_config.itemESP;
            switch (rarity) {
                case ItemRarity::Common:    return cfg.showCommon;
                case ItemRarity::Uncommon:  return cfg.showUncommon;
                case ItemRarity::Rare:      return cfg.showRare;
                case ItemRarity::Epic:      return cfg.showEpic;
                case ItemRarity::Legendary: return cfg.showLegendary;
                case ItemRarity::Mythic:    return cfg.showMythic;
                case ItemRarity::Quest:     return cfg.showQuest;
                case ItemRarity::Junk:      return cfg.showJunk;
                default:                    return true;
            }
        }

        bool ShouldShowRelation(PlayerRelation relation) const {
            const auto& cfg = m_config.playerESP;
            switch (relation) {
                case PlayerRelation::Friendly: return cfg.showFriendly;
                case PlayerRelation::Enemy:    return cfg.showEnemy;
                case PlayerRelation::Neutral:  return cfg.showNeutral;
                case PlayerRelation::Self:     return cfg.showSelf;
                default:                       return true;
            }
        }

        // ========================================================================
        // ITEM ESP RENDERING
        // ========================================================================

        void ProcessAndRenderItems() {
            if (m_itemCount == 0) return;
            const auto& cfg = m_config.itemESP;

            // Filter items into static scratch buffer
            const ItemData* visibleItems[MAX_ITEMS];
            int visibleCount = 0;

            for (int i = 0; i < m_itemCount; i++) {
                const ItemData& item = m_items[i];

                // Distance filter
                if (item.worldDistance > cfg.maxDisplayDistance) continue;

                // Rarity filter
                if (!ShouldShowRarity(item.rarity)) continue;

                // Occlusion filter
                if (m_config.respectOcclusion && !item.isVisible) continue;

                // Screen bounds check
                if (item.screenPos.x < 0 || item.screenPos.x > m_screenWidth ||
                    item.screenPos.y < 0 || item.screenPos.y > m_screenHeight) continue;

                visibleItems[visibleCount++] = &item;
            }

            // Sort by priority (rarity and/or distance)
            if (cfg.prioritizeByRarity || cfg.prioritizeByDistance) {
                std::sort(visibleItems, visibleItems + visibleCount,
                    [&cfg](const ItemData* a, const ItemData* b) {
                        if (cfg.prioritizeByRarity && a->rarity != b->rarity) {
                            return static_cast<int>(a->rarity) > static_cast<int>(b->rarity);
                        }
                        if (cfg.prioritizeByDistance) {
                            return a->worldDistance < b->worldDistance;
                        }
                        return false;
                    });
            }

            // Limit number of visible items
            if (visibleCount > cfg.maxVisibleItems) {
                visibleCount = cfg.maxVisibleItems;
            }

            // Clear placed labels for anti-overlap
            m_labelRectCount = 0;

            // FOV Stacking - separate into near and far items
            if (cfg.enableFOVStacking) {
                const ItemData* nearItems[MAX_ITEMS];
                const ItemData* farItems[MAX_ITEMS];
                int nearCount = 0;
                int farCount = 0;

                for (int i = 0; i < visibleCount; i++) {
                    if (visibleItems[i]->worldDistance >= cfg.fovStackMinDistance) {
                        farItems[farCount++] = visibleItems[i];
                    } else {
                        nearItems[nearCount++] = visibleItems[i];
                    }
                }

                // Create FOV stacks from far items
                CreateFOVStacks(farItems, farCount);

                // Render FOV stacks
                RenderFOVStacks();

                // Render near items normally
                for (int i = 0; i < nearCount; i++) {
                    RenderItemVisual(*nearItems[i]);
                }
                for (int i = 0; i < nearCount; i++) {
                    RenderItemLabels(*nearItems[i]);
                }
                return;
            }

            // Handle clustering if enabled
            if (cfg.displayMode == ItemDisplayMode::Clustered) {
                CreateItemClusters(visibleItems, visibleCount);
                RenderItemClusters();
            } else {
                // First pass: render icons/visuals only
                for (int i = 0; i < visibleCount; i++) {
                    RenderItemVisual(*visibleItems[i]);
                }

                // Second pass: render labels with anti-overlap if enabled
                for (int i = 0; i < visibleCount; i++) {
                    RenderItemLabels(*visibleItems[i]);
                }
            }
        }

        void CreateItemClusters(const ItemData* const* items, int itemCount) {
            m_clusterCount = 0;
            bool clustered[MAX_ITEMS] = {false};

            for (int i = 0; i < itemCount && m_clusterCount < MAX_ITEM_CLUSTERS; i++) {
                if (clustered[i]) continue;

                ItemCluster& cluster = m_itemClusters[m_clusterCount++];
                cluster.centerPos = items[i]->screenPos;
                cluster.itemCount = 0;
                cluster.items[cluster.itemCount++] = items[i];
                clustered[i] = true;

                // Find nearby items
                for (int j = i + 1; j < itemCount; j++) {
                    if (clustered[j]) continue;
                    if (cluster.itemCount >= MAX_CLUSTER_ITEMS) break;

                    if (cluster.centerPos.DistanceTo(items[j]->screenPos) < m_config.itemESP.clusterRadius) {
                        cluster.items[cluster.itemCount++] = items[j];
                        clustered[j] = true;
                        // Update center
                        cluster.centerPos = Vec2(
                            (cluster.centerPos.x * (cluster.itemCount - 1) + items[j]->screenPos.x) / cluster.itemCount,
                            (cluster.centerPos.y * (cluster.itemCount - 1) + items[j]->screenPos.y) / cluster.itemCount
                        );
                    }
                }
            }
        }

        void RenderItemClusters() {
            for (int c = 0; c < m_clusterCount; c++) {
                const ItemCluster& cluster = m_itemClusters[c];
                if (cluster.itemCount == 1) {
                    RenderItem(*cluster.items[0]);
                } else {
                    // Render cluster indicator
                    float size = m_config.itemESP.iconSize * 1.5f;

                    // Draw cluster circle
                    m_draw->DrawCircle(cluster.centerPos.x, cluster.centerPos.y, size,
                                      m_config.colors.rarityCommon);
                    m_draw->DrawCircleOutline(cluster.centerPos.x, cluster.centerPos.y, size, 1.0f,
                                      m_config.colors.borderColor);

                    // Draw count
                    char countStr[16];
                    snprintf(countStr, sizeof(countStr), "%d", cluster.itemCount);
                    DrawTextWithOutline(cluster.centerPos.x, cluster.centerPos.y - size - 4,
                                       countStr, m_config.colors.textPrimary, true);
                }
            }
        }

        // Create FOV-based stacks from far items using 3D world-space direction grouping
        void CreateFOVStacks(const ItemData* const* items, int itemCount) {
            m_fovStackCount = 0;
            if (itemCount == 0) return;

            const auto& cfg = m_config.itemESP;
            bool stacked[MAX_ITEMS] = {false};

            // Convert angle threshold to cosine for faster comparison
            // cos(angle) comparison: if dot product > cos(threshold), items are within angle
            float angleThresholdRad = cfg.fovStackAngle * 3.14159f / 180.0f;
            float cosThreshold = cosf(angleThresholdRad);

            for (int i = 0; i < itemCount && m_fovStackCount < MAX_FOV_STACKS; i++) {
                if (stacked[i]) continue;

                const ItemData* baseItem = items[i];

                // Start a new stack
                FOVStack& stack = m_fovStacks[m_fovStackCount];
                stack.itemId = baseItem->itemId;
                stack.count = 1;
                stack.items[0] = baseItem;
                stack.minDistance = baseItem->worldDistance;
                stack.highestRarity = baseItem->rarity;
                stack.displayPos = baseItem->screenPos;
                stacked[i] = true;

                // Calculate normalized 3D direction from player to base item
                // This is the "view direction" in world space
                Vec3 baseDir;
                if (baseItem->hasWorldPos) {
                    baseDir = Vec3(
                        baseItem->worldPos.x - m_playerWorldPos3D.x,
                        baseItem->worldPos.y - m_playerWorldPos3D.y,
                        baseItem->worldPos.z - m_playerWorldPos3D.z
                    );
                } else {
                    // Fallback: use screen-space direction (less accurate)
                    float cx = m_screenWidth * 0.5f;
                    float cy = m_screenHeight * 0.5f;
                    baseDir = Vec3(baseItem->screenPos.x - cx, baseItem->screenPos.y - cy, 100.0f);
                }
                float baseDirLen = sqrtf(baseDir.x * baseDir.x + baseDir.y * baseDir.y + baseDir.z * baseDir.z);
                if (baseDirLen > 0.001f) {
                    baseDir.x /= baseDirLen;
                    baseDir.y /= baseDirLen;
                    baseDir.z /= baseDirLen;
                }

                // Find other items with same ID in same 3D direction cone
                for (int j = i + 1; j < itemCount; j++) {
                    if (stacked[j]) continue;
                    if (stack.count >= MAX_STACK_ITEMS) break;
                    if (items[j]->itemId != baseItem->itemId) continue;

                    // Calculate normalized 3D direction to this item
                    Vec3 itemDir;
                    if (items[j]->hasWorldPos) {
                        itemDir = Vec3(
                            items[j]->worldPos.x - m_playerWorldPos3D.x,
                            items[j]->worldPos.y - m_playerWorldPos3D.y,
                            items[j]->worldPos.z - m_playerWorldPos3D.z
                        );
                    } else {
                        float cx = m_screenWidth * 0.5f;
                        float cy = m_screenHeight * 0.5f;
                        itemDir = Vec3(items[j]->screenPos.x - cx, items[j]->screenPos.y - cy, 100.0f);
                    }
                    float itemDirLen = sqrtf(itemDir.x * itemDir.x + itemDir.y * itemDir.y + itemDir.z * itemDir.z);
                    if (itemDirLen > 0.001f) {
                        itemDir.x /= itemDirLen;
                        itemDir.y /= itemDirLen;
                        itemDir.z /= itemDirLen;
                    }

                    // Calculate dot product (cosine of angle between directions)
                    float dot = baseDir.x * itemDir.x + baseDir.y * itemDir.y + baseDir.z * itemDir.z;

                    // If within FOV threshold (dot > cos(threshold) means angle < threshold)
                    if (dot >= cosThreshold) {
                        stack.items[stack.count++] = items[j];
                        stacked[j] = true;

                        // Update min distance
                        if (items[j]->worldDistance < stack.minDistance) {
                            stack.minDistance = items[j]->worldDistance;
                        }

                        // Update highest rarity
                        if (static_cast<int>(items[j]->rarity) > static_cast<int>(stack.highestRarity)) {
                            stack.highestRarity = items[j]->rarity;
                        }

                        // Update display position - use closest item's screen position for stability
                        // This prevents the stack label from jumping around as you move
                        if (items[j]->worldDistance < stack.minDistance + 0.01f) {
                            stack.displayPos = items[j]->screenPos;
                        }
                    }
                }

                m_fovStackCount++;
            }
        }

        // Render FOV stacks
        void RenderFOVStacks() {
            const auto& cfg = m_config.itemESP;
            float nameFontSz = ScaledFontSize(14.0f);
            float distFontSz = ScaledFontSize(12.0f);
            float outline = m_config.outlineThickness;
            float nameTextH = m_draw->MeasureTextHeight("Segoe UI", nameFontSz, outline);

            for (int i = 0; i < m_fovStackCount; i++) {
                const FOVStack& stack = m_fovStacks[i];

                // Single item - render normally
                if (stack.count == 1) {
                    RenderItemVisual(*stack.items[0]);
                    RenderItemLabels(*stack.items[0]);
                    continue;
                }

                // Multiple items - render as stack
                MinimalD3D11::Color color = GetRarityColor(stack.highestRarity);

                // Draw icon at display position
                float iconSize = cfg.iconSize;
                m_draw->DrawCircle(stack.displayPos.x, stack.displayPos.y, iconSize, color);
                m_draw->DrawCircleOutline(stack.displayPos.x, stack.displayPos.y, iconSize, 1.0f,
                                         m_config.colors.borderColor);

                // Build stack label: "7x Item Name"
                char stackLabel[NAME_MAX_LEN + 16];
                snprintf(stackLabel, sizeof(stackLabel), "%dx %s", stack.count, stack.items[0]->name);

                // Build distance label: "[50m+]"
                char distLabel[32];
                snprintf(distLabel, sizeof(distLabel), "[%.0fm+]", stack.minDistance);

                // Position label above icon
                float labelX = stack.displayPos.x;
                float labelY = stack.displayPos.y - iconSize - 6.0f;

                // Draw stack label (centered)
                DrawTextWithOutline(labelX, labelY, stackLabel, color, true);

                // Draw distance below name
                if (cfg.showDistance) {
                    DrawTextWithOutline(labelX, labelY + nameTextH + 2.0f, distLabel,
                                       m_config.colors.textSecondary, true);
                }
            }
        }

        // Calculate item color with fade
        MinimalD3D11::Color GetItemColor(const ItemData& item) {
            const auto& cfg = m_config.itemESP;
            MinimalD3D11::Color color = (item.rarity == ItemRarity::Custom) ?
                                        item.customColor : GetRarityColor(item.rarity);

            // Calculate fade based on distance
            float alpha = 1.0f;
            if (item.worldDistance > cfg.fadeStartDistance) {
                alpha = 1.0f - (item.worldDistance - cfg.fadeStartDistance) /
                              (cfg.maxDisplayDistance - cfg.fadeStartDistance);
                alpha = (std::max)(0.0f, (std::min)(1.0f, alpha));
            }
            return ApplyAlpha(color, alpha);
        }

        // PASS 1: Render only the icon/visual part of each item
        void RenderItemVisual(const ItemData& item) {
            const auto& cfg = m_config.itemESP;
            MinimalD3D11::Color color = GetItemColor(item);

            switch (cfg.displayMode) {
                case ItemDisplayMode::Minimal:
                    RenderItemMinimal(item, color);
                    break;
                case ItemDisplayMode::IconOnly:
                case ItemDisplayMode::NameOnly:
                case ItemDisplayMode::DotWithName:
                    RenderItemIcon(item, color);
                    break;
                case ItemDisplayMode::LineToName:
                case ItemDisplayMode::LineToBox:
                case ItemDisplayMode::LineToFancyBox:
                    RenderItemIcon(item, color);
                    break;
                case ItemDisplayMode::DistanceBased:
                    // For distance-based, show appropriate visual
                    if (item.worldDistance < 30.0f) {
                        RenderItemIcon(item, color);
                    } else {
                        RenderItemMinimal(item, color);
                    }
                    break;
                case ItemDisplayMode::Full:
                default:
                    RenderItemIcon(item, color);
                    break;
            }
        }

        // PASS 2: Render labels (name + distance) with anti-overlap support
        void RenderItemLabels(const ItemData& item) {
            const auto& cfg = m_config.itemESP;
            MinimalD3D11::Color color = GetItemColor(item);

            // Get base label position and dimensions based on display mode
            Vec2 labelPos = item.screenPos;
            bool needsConnector = false;
            bool isBoxMode = false;

            // Scale label dimensions with DPI, use MeasureText for accuracy
            // IMPORTANT: Pass outlineThickness to MeasureText to match DrawText rendering
            float nameFontSz = ScaledFontSize(16.0f);
            float descFontSz = ScaledFontSize(14.0f);
            float outline = m_config.outlineThickness;
            float nameTextH = m_draw->MeasureTextHeight("Segoe UI", nameFontSz, outline);
            float descTextH = m_draw->MeasureTextHeight("Segoe UI", descFontSz, outline);

            // Build the actual display string to measure (includes distance suffix if AfterName)
            char displayName[NAME_MAX_LEN + 32];
            if (cfg.showDistance && item.worldDistance > 0 && cfg.distancePosition == DistancePosition::AfterName) {
                snprintf(displayName, sizeof(displayName), "%s [%.0fm]", item.name, item.worldDistance);
            } else {
                SafeStrCopy(displayName, item.name, sizeof(displayName));
            }

            float labelW = m_draw->MeasureText(displayName, "Segoe UI", nameFontSz, outline) + outline * 2 + 8.0f;
            float labelH = nameTextH;

            switch (cfg.displayMode) {
                case ItemDisplayMode::Minimal:
                case ItemDisplayMode::IconOnly:
                    if (cfg.showDistance && cfg.distancePosition != DistancePosition::Hidden) {
                        RenderDistanceOnly(item, color);
                    }
                    return;

                case ItemDisplayMode::NameOnly:
                case ItemDisplayMode::DotWithName:
                    labelPos = Vec2(item.screenPos.x, item.screenPos.y - cfg.iconSize - nameTextH - 4);
                    break;

                case ItemDisplayMode::LineToName:
                    needsConnector = true;
                    labelPos = Vec2(item.screenPos.x + cfg.lineLength * 0.7f,
                                   item.screenPos.y - cfg.lineLength * 0.7f);
                    break;

                case ItemDisplayMode::LineToBox:
                case ItemDisplayMode::LineToFancyBox:
                    needsConnector = true;
                    isBoxMode = true;
                    labelW += cfg.boxPadding * 2;
                    labelH = nameTextH + cfg.boxPadding * 2;
                    if (cfg.showDescription && item.description[0] != '\0') labelH += descTextH + 4.0f;
                    labelPos = Vec2(item.screenPos.x + cfg.lineLength * 0.7f,
                                   item.screenPos.y - cfg.lineLength * 0.7f);
                    break;

                case ItemDisplayMode::Full:
                    isBoxMode = true;
                    labelW += cfg.boxPadding * 2;
                    labelH = nameTextH + cfg.boxPadding * 2;
                    if (cfg.showDescription && item.description[0] != '\0') labelH += descTextH + 4.0f;
                    labelPos = Vec2(item.screenPos.x, item.screenPos.y - cfg.iconSize - labelH - 4);
                    break;

                case ItemDisplayMode::DistanceBased:
                default:
                    labelPos = Vec2(item.screenPos.x, item.screenPos.y - cfg.iconSize - nameTextH - 4);
                    break;
            }

            // Calculate label AABB (centered on labelPos.x)
            float labelLeft = labelPos.x - labelW / 2;
            float labelTop = labelPos.y;

            // Apply anti-overlap if enabled
            if (cfg.enableAntiOverlap && m_labelRectCount < MAX_LABEL_RECTS) {
                Vec2 adjustedPos = FindNonOverlappingPosition(
                    item.screenPos, labelPos, labelW, labelH);

                // If position changed significantly, we need a connector
                float dx = adjustedPos.x - labelPos.x;
                float dy = adjustedPos.y - labelPos.y;
                if (dx * dx + dy * dy > 25.0f) {
                    needsConnector = true;
                }
                labelPos = adjustedPos;
                labelLeft = labelPos.x - labelW / 2;
                labelTop = labelPos.y;
            }

            // Draw smart connector if needed
            if (needsConnector) {
                DrawSmartConnector(item.screenPos, labelPos, labelW, labelH, color, isBoxMode);
            }

            // Render the label
            if (isBoxMode) {
                RenderItemBoxLabel(item, color, labelPos);
            } else {
                RenderItemTextLabel(item, color, labelPos);
            }

            // Register this label's AABB for future collision checks
            if (m_labelRectCount < MAX_LABEL_RECTS) {
                m_labelRects[m_labelRectCount++] = { labelLeft, labelTop, labelW, labelH };
            }
        }

        // Check if two AABBs overlap (with optional padding)
        bool RectsOverlap(float ax, float ay, float aw, float ah,
                         float bx, float by, float bw, float bh, float padding = 0.0f) {
            // Expand first rect by padding
            ax -= padding; ay -= padding;
            aw += padding * 2; ah += padding * 2;
            return !(ax + aw <= bx || bx + bw <= ax || ay + ah <= by || by + bh <= ay);
        }

        // Check if a line segment intersects a rectangle
        bool LineIntersectsRect(float x1, float y1, float x2, float y2,
                               float rx, float ry, float rw, float rh) {
            // Check if either endpoint is inside
            if (x1 >= rx && x1 <= rx + rw && y1 >= ry && y1 <= ry + rh) return true;
            if (x2 >= rx && x2 <= rx + rw && y2 >= ry && y2 <= ry + rh) return true;

            // Check line against each edge of rectangle
            auto linesCross = [](float ax, float ay, float bx, float by,
                                float cx, float cy, float dx, float dy) -> bool {
                float denom = (by - ay) * (dx - cx) - (bx - ax) * (dy - cy);
                if (fabsf(denom) < 0.0001f) return false;
                float ua = ((bx - ax) * (cy - ay) - (by - ay) * (cx - ax)) / denom;
                float ub = ((dx - cx) * (cy - ay) - (dy - cy) * (cx - ax)) / denom;
                return ua >= 0 && ua <= 1 && ub >= 0 && ub <= 1;
            };

            // Check against all 4 edges
            if (linesCross(x1, y1, x2, y2, rx, ry, rx + rw, ry)) return true;           // Top
            if (linesCross(x1, y1, x2, y2, rx, ry + rh, rx + rw, ry + rh)) return true; // Bottom
            if (linesCross(x1, y1, x2, y2, rx, ry, rx, ry + rh)) return true;           // Left
            if (linesCross(x1, y1, x2, y2, rx + rw, ry, rx + rw, ry + rh)) return true; // Right
            return false;
        }

        // Find a position that doesn't overlap with any existing labels
        Vec2 FindNonOverlappingPosition(const Vec2& iconPos, const Vec2& preferredPos,
                                        float labelW, float labelH) {
            const auto& cfg = m_config.itemESP;
            float padding = cfg.minLabelSpacing;

            // First check if preferred position works (with padding)
            float prefLeft = preferredPos.x - labelW / 2;
            float prefTop = preferredPos.y;

            bool overlaps = false;
            for (int i = 0; i < m_labelRectCount; i++) {
                if (RectsOverlap(prefLeft, prefTop, labelW, labelH,
                                m_labelRects[i].x, m_labelRects[i].y,
                                m_labelRects[i].w, m_labelRects[i].h, padding)) {
                    overlaps = true;
                    break;
                }
            }
            if (!overlaps) return preferredPos;

            // Search in expanding rings around the icon
            // Use fine-grained angle steps for smooth distribution
            Vec2 bestPos = preferredPos;
            float bestScore = -1000000.0f;

            // Try multiple distance rings
            for (int ring = 1; ring <= 6; ring++) {
                float dist = (labelH + 10.0f) * ring;

                // Try 16 angles around the icon
                for (int a = 0; a < 16; a++) {
                    // Bias towards upward positions (start from -90 degrees)
                    float angle = (-90.0f + a * 22.5f) * 3.14159f / 180.0f;

                    Vec2 testPos(iconPos.x + cosf(angle) * dist,
                                iconPos.y + sinf(angle) * dist);

                    // Bounds check
                    float testLeft = testPos.x - labelW / 2;
                    float testTop = testPos.y - labelH / 2;  // Center vertically on the position
                    if (testLeft < 10 || testLeft + labelW > m_screenWidth - 10) continue;
                    if (testTop < 10 || testTop + labelH > m_screenHeight - 10) continue;

                    // Check overlap with all placed labels (with padding)
                    bool hasOverlap = false;
                    for (int i = 0; i < m_labelRectCount; i++) {
                        if (RectsOverlap(testLeft, testTop, labelW, labelH,
                                        m_labelRects[i].x, m_labelRects[i].y,
                                        m_labelRects[i].w, m_labelRects[i].h, padding)) {
                            hasOverlap = true;
                            break;
                        }
                    }
                    if (hasOverlap) continue;

                    // Check if connector line would pass through any existing label
                    bool lineBlocked = false;
                    for (int i = 0; i < m_labelRectCount; i++) {
                        if (LineIntersectsRect(iconPos.x, iconPos.y, testPos.x, testPos.y,
                                              m_labelRects[i].x - 2, m_labelRects[i].y - 2,
                                              m_labelRects[i].w + 4, m_labelRects[i].h + 4)) {
                            lineBlocked = true;
                            break;
                        }
                    }

                    // Scoring: prefer upward, closer, unblocked lines
                    float score = 100.0f;
                    score -= ring * 12.0f;                    // Closer is better
                    if (testPos.y < iconPos.y) score += 40.0f; // Above icon is much better
                    if (lineBlocked) score -= 50.0f;          // Penalize blocked lines heavily

                    // Prefer cardinal directions for cleaner connectors
                    float absAngle = fabsf(fmodf(angle * 180.0f / 3.14159f + 360.0f, 90.0f));
                    if (absAngle < 15.0f || absAngle > 75.0f) score += 15.0f;

                    if (score > bestScore) {
                        bestScore = score;
                        bestPos = Vec2(testPos.x, testTop);  // Return with top Y coordinate
                    }
                }
            }

            return bestPos;
        }

        // Draw a smart connector from icon to label
        // Uses simple straight line - the FindNonOverlappingPosition already ensures
        // the path is mostly clear of other labels
        void DrawSmartConnector(const Vec2& iconPos, const Vec2& labelPos,
                               float labelW, float labelH, const MinimalD3D11::Color& itemColor,
                               bool isBoxMode) {
            const auto& cfg = m_config.itemESP;
            // Use item color for the connector
            MinimalD3D11::Color lineColor = ApplyAlpha(itemColor, 0.9f);

            // Calculate connection point on label
            float boxLeft = labelPos.x - labelW / 2;
            float boxRight = labelPos.x + labelW / 2;
            float boxTop = labelPos.y;
            float boxBottom = labelPos.y + labelH;
            float boxCenterX = labelPos.x;
            float boxCenterY = labelPos.y + labelH / 2;

            // Find the closest point on the label box edge to the icon
            Vec2 target;
            float dx = iconPos.x - boxCenterX;
            float dy = iconPos.y - boxCenterY;

            // Determine which edge to connect to based on angle
            float angle = atan2f(dy, dx);
            float boxAspect = atan2f(labelH / 2, labelW / 2);

            if (fabsf(angle) < boxAspect) {
                // Right edge
                target.x = boxRight + 2;
                target.y = boxCenterY;
            } else if (fabsf(angle) > 3.14159f - boxAspect) {
                // Left edge
                target.x = boxLeft - 2;
                target.y = boxCenterY;
            } else if (angle > 0) {
                // Bottom edge
                target.x = boxCenterX;
                target.y = boxBottom + 2;
            } else {
                // Top edge
                target.x = boxCenterX;
                target.y = boxTop - 2;
            }

            // Draw a simple clean line from icon to label edge
            m_draw->DrawLine(iconPos.x, iconPos.y, target.x, target.y,
                            cfg.lineThickness, lineColor);

            // Small dot at icon for clean termination
            m_draw->DrawCircle(iconPos.x, iconPos.y, 2.5f, lineColor);
        }

        // Render just the distance (for icon-only modes)
        void RenderDistanceOnly(const ItemData& item, const MinimalD3D11::Color& color) {
            const auto& cfg = m_config.itemESP;
            if (!cfg.showDistance || item.worldDistance <= 0) return;
            if (cfg.distancePosition == DistancePosition::Hidden) return;

            char distStr[32];
            snprintf(distStr, sizeof(distStr), "%.0fm", item.worldDistance);

            float distX = item.screenPos.x;
            float distY;

            switch (cfg.distancePosition) {
                case DistancePosition::AboveName:
                case DistancePosition::BelowName:
                    distY = item.screenPos.y - cfg.iconSize - 4;
                    break;
                case DistancePosition::BelowIcon:
                    distY = item.screenPos.y + cfg.iconSize + 4;
                    break;
                default:
                    return;
            }

            m_draw->DrawText(distStr, distX, distY, "Segoe UI", ScaledFontSize(14.0f), m_config.colors.textSecondary,
                            m_config.colors.textShadow, m_config.outlineThickness,
                            MinimalD3D11::TextAlign::Center);
        }

        // Render text label (name + distance)
        void RenderItemTextLabel(const ItemData& item, const MinimalD3D11::Color& color, const Vec2& labelPos) {
            const auto& cfg = m_config.itemESP;

            // Build display name buffer
            char displayName[NAME_MAX_LEN + 32];
            char distStr[32] = {0};
            bool hasDistStr = false;

            if (cfg.showDistance && item.worldDistance > 0 && cfg.distancePosition != DistancePosition::Hidden) {
                snprintf(distStr, sizeof(distStr), "%.0fm", item.worldDistance);

                if (cfg.distancePosition == DistancePosition::AfterName) {
                    snprintf(displayName, sizeof(displayName), "%s [%s]", item.name, distStr);
                    distStr[0] = '\0';
                } else {
                    SafeStrCopy(displayName, item.name, sizeof(displayName));
                    hasDistStr = true;
                }
            } else {
                SafeStrCopy(displayName, item.name, sizeof(displayName));
            }

            // Draw name centered at label position
            float nameFontSz = ScaledFontSize(16.0f);
            float distFontSz = ScaledFontSize(14.0f);
            float outline = m_config.outlineThickness;
            float nameTextH = m_draw->MeasureTextHeight("Segoe UI", nameFontSz, outline);
            float distTextH = m_draw->MeasureTextHeight("Segoe UI", distFontSz, outline);
            m_draw->DrawText(displayName, labelPos.x, labelPos.y, "Segoe UI", nameFontSz, color,
                            m_config.colors.textShadow, outline,
                            MinimalD3D11::TextAlign::Center);

            // Draw distance at configured position (independent of style)
            if (hasDistStr) {
                float distX = item.screenPos.x; // Always relative to icon
                float distY;

                switch (cfg.distancePosition) {
                    case DistancePosition::AboveName:
                        distY = labelPos.y - distTextH - 2;
                        distX = labelPos.x;
                        break;
                    case DistancePosition::BelowName:
                        distY = labelPos.y + nameTextH + 2;
                        distX = labelPos.x;
                        break;
                    case DistancePosition::BelowIcon:
                        distY = item.screenPos.y + cfg.iconSize + 4;
                        break;
                    default:
                        return;
                }

                m_draw->DrawText(distStr, distX, distY, "Segoe UI", distFontSz, m_config.colors.textSecondary,
                                m_config.colors.textShadow, outline,
                                MinimalD3D11::TextAlign::Center);
            }
        }

        // Render box label (for Full, LineToBox, LineToFancyBox modes)
        void RenderItemBoxLabel(const ItemData& item, const MinimalD3D11::Color& color, const Vec2& labelPos) {
            const auto& cfg = m_config.itemESP;

            // Build display name buffer
            char displayName[NAME_MAX_LEN + 32];
            char distStr[32] = {0};
            bool hasDistStr = false;

            if (cfg.showDistance && item.worldDistance > 0 && cfg.distancePosition != DistancePosition::Hidden) {
                snprintf(distStr, sizeof(distStr), "%.0fm", item.worldDistance);

                if (cfg.distancePosition == DistancePosition::AfterName) {
                    snprintf(displayName, sizeof(displayName), "%s [%s]", item.name, distStr);
                    distStr[0] = '\0';
                } else {
                    SafeStrCopy(displayName, item.name, sizeof(displayName));
                    hasDistStr = true;
                }
            } else {
                SafeStrCopy(displayName, item.name, sizeof(displayName));
            }

            // Calculate box size - scale with DPI, use MeasureText for accuracy
            // IMPORTANT: Pass outlineThickness to MeasureText to match DrawText rendering
            float nameFontSz = ScaledFontSize(16.0f);
            float descFontSz = ScaledFontSize(14.0f);
            float outline = m_config.outlineThickness;
            float nameTextH = m_draw->MeasureTextHeight("Segoe UI", nameFontSz, outline);
            float descTextH = m_draw->MeasureTextHeight("Segoe UI", descFontSz, outline);
            float textWidth = m_draw->MeasureText(displayName, "Segoe UI", nameFontSz, outline);
            float descWidth = (cfg.showDescription && item.description[0] != '\0')
                ? m_draw->MeasureText(item.description, "Segoe UI", descFontSz, outline) : 0.0f;
            float maxTextWidth = (std::max)(textWidth, descWidth);
            // Add outline*2 to account for outline on both sides of text
            float boxWidth = maxTextWidth + cfg.boxPadding * 2 + outline * 2;

            // Calculate content height (text only, no extra padding between lines)
            float contentHeight = nameTextH;
            if (cfg.showDescription && item.description[0] != '\0') {
                contentHeight += 4.0f + descTextH;  // 4px gap between name and description
            }
            float boxHeight = contentHeight + cfg.boxPadding * 2;

            float boxX = labelPos.x - boxWidth / 2;
            float boxY = labelPos.y;

            // Draw background
            if (cfg.drawBackground) {
                m_draw->DrawRect(boxX, boxY, boxWidth, boxHeight,
                                ApplyAlpha(m_config.colors.backgroundColor, cfg.backgroundAlpha));
            }

            // Draw border
            if (cfg.drawBorder) {
                m_draw->DrawRectOutline(boxX, boxY, boxWidth, boxHeight, 1.0f, color);
            }

            // Draw name centered (use box center X for perfect centering)
            // Vertical centering: place text so its visual center aligns with box center
            float boxCenterX = boxX + boxWidth / 2;
            float boxCenterY = boxY + boxHeight / 2;
            bool hasDesc = cfg.showDescription && item.description[0] != '\0';

            float textY;
            if (hasDesc) {
                // Two lines: position name above center, description below
                float totalTextHeight = nameTextH + 4.0f + descTextH;
                textY = boxCenterY - totalTextHeight / 2;
            } else {
                // Single line: center vertically in box
                textY = boxCenterY - nameTextH / 2;
            }

            m_draw->DrawText(displayName, boxCenterX, textY, "Segoe UI", nameFontSz, color,
                            m_config.colors.textShadow, m_config.outlineThickness,
                            MinimalD3D11::TextAlign::Center);

            // Draw description
            if (hasDesc) {
                textY += nameTextH + 4.0f;
                m_draw->DrawText(item.description, boxCenterX, textY, "Segoe UI", descFontSz,
                                m_config.colors.textSecondary, m_config.colors.textShadow,
                                m_config.outlineThickness, MinimalD3D11::TextAlign::Center);
            }

            // Draw distance at configured position (independent of box)
            if (hasDistStr) {
                float distX = item.screenPos.x;
                float distY;
                float distFontSz = ScaledFontSize(14.0f);
                float distTextH = m_draw->MeasureTextHeight("Segoe UI", distFontSz, outline);

                switch (cfg.distancePosition) {
                    case DistancePosition::AboveName:
                        distY = boxY - distTextH - 2;
                        distX = labelPos.x;
                        break;
                    case DistancePosition::BelowName:
                        distY = boxY + boxHeight + 4;
                        distX = labelPos.x;
                        break;
                    case DistancePosition::BelowIcon:
                        distY = item.screenPos.y + cfg.iconSize + 4;
                        break;
                    default:
                        return;
                }

                m_draw->DrawText(distStr, distX, distY, "Segoe UI", distFontSz, m_config.colors.textSecondary,
                                m_config.colors.textShadow, m_config.outlineThickness,
                                MinimalD3D11::TextAlign::Center);
            }
        }

        // Legacy function for compatibility
        void RenderItem(const ItemData& item) {
            RenderItemVisual(item);
            RenderItemLabels(item);
        }

        void RenderItemMinimal(const ItemData& item, const MinimalD3D11::Color& color) {
            float size = m_config.itemESP.iconSize * 0.5f;
            m_draw->DrawCircle(item.screenPos.x, item.screenPos.y, size, color);
        }

        void RenderItemIcon(const ItemData& item, const MinimalD3D11::Color& color) {
            float size = m_config.itemESP.iconSize;

            // Draw glow if enabled
            if (m_config.itemESP.showRarityGlow && item.rarity >= ItemRarity::Rare) {
                MinimalD3D11::Color glowColor = ApplyAlpha(color, m_config.itemESP.glowIntensity);
                m_draw->DrawCircle(item.screenPos.x, item.screenPos.y, size * 1.5f, glowColor);
            }

            m_draw->DrawCircle(item.screenPos.x, item.screenPos.y, size, color);
            m_draw->DrawCircleOutline(item.screenPos.x, item.screenPos.y, size, 1.0f,
                              ApplyAlpha(m_config.colors.borderColor, 1.0f));
        }

        // ========================================================================
        // PLAYER ESP RENDERING
        // ========================================================================

        void RenderPlayers() {
            if (m_playerCount == 0) return;
            for (int i = 0; i < m_playerCount; i++) {
                const PlayerData& player = m_players[i];

                // Filter checks
                if (!ShouldShowRelation(player.relation)) continue;
                if (player.worldDistance > m_config.playerESP.maxDisplayDistance) continue;
                if (m_config.respectOcclusion && !player.isVisible) continue;

                RenderPlayer(player);
            }
        }

        void RenderPlayer(const PlayerData& player) {
            const auto& cfg = m_config.playerESP;
            MinimalD3D11::Color boxColor = GetPlayerBoxColor(player.relation);

            // Draw snaplines first (behind everything else)
            if (cfg.showSnaplines) {
                RenderPlayerSnapline(player, boxColor);
            }

            // Draw box
            RenderPlayerBox(player, boxColor);

            // Draw health bar
            if (cfg.showHealthBar && player.maxHealth > 0) {
                RenderPlayerHealthBar(player);
            }

            // Draw mana bar
            if (cfg.showManaBar && player.maxMana > 0) {
                RenderPlayerManaBar(player);
            }

            // Draw name
            if (cfg.showName) {
                RenderPlayerName(player, boxColor);
            }

            // Draw distance
            if (cfg.showDistance) {
                RenderPlayerDistance(player);
            }

            // Draw head dot
            if (cfg.showHeadDot) {
                m_draw->DrawCircle(player.headPos.x, player.headPos.y,
                                  cfg.headDotSize, boxColor);
            }
        }

        void RenderPlayerBox(const PlayerData& player, const MinimalD3D11::Color& color) {
            const auto& cfg = m_config.playerESP;
            const Rect& box = player.screenBox;

            // Fill if enabled
            if (cfg.boxFilled) {
                MinimalD3D11::Color fillColor = ApplyAlpha(color, cfg.boxFillAlpha);
                m_draw->DrawRect(box.x, box.y, box.width, box.height, fillColor);
            }

            switch (cfg.boxStyle) {
                case BoxStyle::Full:
                    m_draw->DrawRectOutline(box.x, box.y, box.width, box.height, cfg.boxThickness, color);
                    break;

                case BoxStyle::Corners:
                    RenderCornerBox(box, color, cfg.cornerLength, cfg.boxThickness);
                    break;

                case BoxStyle::Dashed:
                    RenderDashedBox(box, color, cfg.boxThickness);
                    break;

                case BoxStyle::Rounded:
                    // For now, just draw regular box - rounded would need more complex rendering
                    m_draw->DrawRectOutline(box.x, box.y, box.width, box.height, cfg.boxThickness, color);
                    break;

                case BoxStyle::None:
                default:
                    break;
            }
        }

        void RenderCornerBox(const Rect& box, const MinimalD3D11::Color& color, float cornerLen, float thickness) {
            float x = box.x, y = box.y, w = box.width, h = box.height;
            float len = (std::min)(cornerLen, (std::min)(w, h) / 3);
            float t = thickness;

            // Top-left corner (horizontal includes corner, vertical starts below)
            m_draw->DrawRect(x, y, len, t, color);
            m_draw->DrawRect(x, y + t, t, len - t, color);

            // Top-right corner
            m_draw->DrawRect(x + w - len, y, len, t, color);
            m_draw->DrawRect(x + w - t, y + t, t, len - t, color);

            // Bottom-left corner (horizontal includes corner, vertical ends above)
            m_draw->DrawRect(x, y + h - t, len, t, color);
            m_draw->DrawRect(x, y + h - len, t, len - t, color);

            // Bottom-right corner
            m_draw->DrawRect(x + w - len, y + h - t, len, t, color);
            m_draw->DrawRect(x + w - t, y + h - len, t, len - t, color);
        }

        void RenderDashedBox(const Rect& box, const MinimalD3D11::Color& color, float thickness) {
            float x = box.x, y = box.y, w = box.width, h = box.height;
            float dashLen = 8.0f, gapLen = 4.0f;

            // Top edge
            for (float dx = 0; dx < w; dx += dashLen + gapLen) {
                float endX = (std::min)(dx + dashLen, w);
                m_draw->DrawLine(x + dx, y, x + endX, y, thickness, color);
            }
            // Bottom edge
            for (float dx = 0; dx < w; dx += dashLen + gapLen) {
                float endX = (std::min)(dx + dashLen, w);
                m_draw->DrawLine(x + dx, y + h, x + endX, y + h, thickness, color);
            }
            // Left edge
            for (float dy = 0; dy < h; dy += dashLen + gapLen) {
                float endY = (std::min)(dy + dashLen, h);
                m_draw->DrawLine(x, y + dy, x, y + endY, thickness, color);
            }
            // Right edge
            for (float dy = 0; dy < h; dy += dashLen + gapLen) {
                float endY = (std::min)(dy + dashLen, h);
                m_draw->DrawLine(x + w, y + dy, x + w, y + endY, thickness, color);
            }
        }

        void Render3DBox(const Rect& box, const MinimalD3D11::Color& color, float thickness) {
            float x = box.x, y = box.y, w = box.width, h = box.height;
            float depth = (std::min)(w, h) * 0.15f;

            // Front face
            m_draw->DrawRectOutline(x, y, w, h, thickness, color);

            // Back face offset
            m_draw->DrawRectOutline(x + depth, y - depth, w, h, thickness, ApplyAlpha(color, 0.5f));

            // Connecting lines
            m_draw->DrawLine(x, y, x + depth, y - depth, thickness, ApplyAlpha(color, 0.5f));
            m_draw->DrawLine(x + w, y, x + w + depth, y - depth, thickness, ApplyAlpha(color, 0.5f));
            m_draw->DrawLine(x, y + h, x + depth, y + h - depth, thickness, ApplyAlpha(color, 0.5f));
            m_draw->DrawLine(x + w, y + h, x + w + depth, y + h - depth, thickness, ApplyAlpha(color, 0.5f));
        }

        void RenderDiamondBox(const Rect& box, const MinimalD3D11::Color& color, float thickness) {
            Vec2 center = box.Center();
            float hw = box.width / 2, hh = box.height / 2;

            // Diamond points
            Vec2 top(center.x, center.y - hh);
            Vec2 right(center.x + hw, center.y);
            Vec2 bottom(center.x, center.y + hh);
            Vec2 left(center.x - hw, center.y);

            m_draw->DrawLine(top.x, top.y, right.x, right.y, thickness, color);
            m_draw->DrawLine(right.x, right.y, bottom.x, bottom.y, thickness, color);
            m_draw->DrawLine(bottom.x, bottom.y, left.x, left.y, thickness, color);
            m_draw->DrawLine(left.x, left.y, top.x, top.y, thickness, color);
        }

        // Calculate vertical offset for stacking elements (accounts for bars on same side)
        float GetBarStackOffset(BarPosition pos, bool isHealth, const PlayerESPConfig& cfg) {
            // If both bars are on the same position, stack them
            if (isHealth) return 0.0f;  // Health bar is always first

            // Mana bar needs to stack if on same position as health
            if (cfg.showHealthBar && cfg.healthBarPosition == pos) {
                bool isVertical = (pos == BarPosition::Left || pos == BarPosition::Right);
                return isVertical ? cfg.healthBarWidth + 2.0f : cfg.healthBarWidth + 2.0f;
            }
            return 0.0f;
        }

        void RenderPlayerHealthBar(const PlayerData& player) {
            const auto& cfg = m_config.playerESP;
            if (cfg.healthBarPosition == BarPosition::Hidden) return;

            const Rect& box = player.screenBox;
            float healthPercent = player.currentHealth / player.maxHealth;
            MinimalD3D11::Color healthColor = cfg.healthColorByValue ?
                                               GetHealthColor(healthPercent) : m_config.colors.healthHigh;

            float barX, barY, barW, barH;
            bool isVertical = (cfg.healthBarPosition == BarPosition::Left || cfg.healthBarPosition == BarPosition::Right);

            if (isVertical) {
                barW = cfg.healthBarWidth;
                barH = box.height;
                barY = box.y;

                if (cfg.healthBarPosition == BarPosition::Left) {
                    barX = box.x - cfg.healthBarOffset - cfg.healthBarWidth;
                } else {
                    barX = box.x + box.width + cfg.healthBarOffset;
                }

                // Background
                if (cfg.healthBarBackground) {
                    m_draw->DrawRect(barX, barY, barW, barH, m_config.colors.healthBackground);
                }
                // Health fill (from bottom up)
                float fillH = barH * healthPercent;
                m_draw->DrawRect(barX, barY + barH - fillH, barW, fillH, healthColor);
                // Border
                m_draw->DrawRectOutline(barX, barY, barW, barH, 1.0f, ApplyAlpha(m_config.colors.borderColor, 0.8f));
            } else {
                barW = box.width;
                barH = cfg.healthBarWidth;
                barX = box.x;

                if (cfg.healthBarPosition == BarPosition::Top) {
                    barY = box.y - cfg.healthBarOffset - cfg.healthBarWidth;
                } else {
                    barY = box.y + box.height + cfg.healthBarOffset;
                }

                // Background
                if (cfg.healthBarBackground) {
                    m_draw->DrawRect(barX, barY, barW, barH, m_config.colors.healthBackground);
                }
                // Health fill (from left)
                float fillW = barW * healthPercent;
                m_draw->DrawRect(barX, barY, fillW, barH, healthColor);
                // Border
                m_draw->DrawRectOutline(barX, barY, barW, barH, 1.0f, ApplyAlpha(m_config.colors.borderColor, 0.8f));
            }

            // Health text
            if (cfg.showHealthText) {
                char hpStr[32];
                snprintf(hpStr, sizeof(hpStr), "%.0f%%", healthPercent * 100);
                float textX = box.x + box.width / 2;
                float textY = isVertical ? barY + barH / 2 : barY + barH + 2;
                m_draw->DrawText(hpStr, textX, textY, "Segoe UI", ScaledFontSize(14.0f), m_config.colors.textPrimary,
                                m_config.colors.textShadow, m_config.outlineThickness, MinimalD3D11::TextAlign::Center);
            }
        }

        void RenderPlayerManaBar(const PlayerData& player) {
            const auto& cfg = m_config.playerESP;
            if (cfg.manaBarPosition == BarPosition::Hidden) return;

            const Rect& box = player.screenBox;
            float manaPercent = player.currentMana / player.maxMana;
            float stackOffset = GetBarStackOffset(cfg.manaBarPosition, false, cfg);

            float barX, barY, barW, barH;
            bool isVertical = (cfg.manaBarPosition == BarPosition::Left || cfg.manaBarPosition == BarPosition::Right);

            if (isVertical) {
                barW = cfg.manaBarWidth;
                barH = box.height;
                barY = box.y;

                if (cfg.manaBarPosition == BarPosition::Left) {
                    barX = box.x - cfg.manaBarOffset - cfg.manaBarWidth - stackOffset;
                } else {
                    barX = box.x + box.width + cfg.manaBarOffset + stackOffset;
                }

                // Background
                m_draw->DrawRect(barX, barY, barW, barH, m_config.colors.manaBackground);
                // Mana fill (from bottom up)
                float fillH = barH * manaPercent;
                m_draw->DrawRect(barX, barY + barH - fillH, barW, fillH, m_config.colors.manaFull);
                // Border
                m_draw->DrawRectOutline(barX, barY, barW, barH, 1.0f, ApplyAlpha(m_config.colors.borderColor, 0.8f));
            } else {
                barW = box.width;
                barH = cfg.manaBarWidth;
                barX = box.x;

                if (cfg.manaBarPosition == BarPosition::Top) {
                    barY = box.y - cfg.manaBarOffset - cfg.manaBarWidth - stackOffset;
                } else {
                    barY = box.y + box.height + cfg.manaBarOffset + stackOffset;
                }

                // Background
                m_draw->DrawRect(barX, barY, barW, barH, m_config.colors.manaBackground);
                // Mana fill (from left)
                float fillW = barW * manaPercent;
                m_draw->DrawRect(barX, barY, fillW, barH, m_config.colors.manaFull);
                // Border
                m_draw->DrawRectOutline(barX, barY, barW, barH, 1.0f, ApplyAlpha(m_config.colors.borderColor, 0.8f));
            }
        }

        // Get Y offset for text elements considering bar positions
        float GetTextYOffset(PlayerTextPosition textPos, const Rect& box, const PlayerESPConfig& cfg, float textHeight) {
            float offset = 0.0f;

            if (textPos == PlayerTextPosition::AboveBox) {
                offset = -cfg.nameOffset - textHeight;
                // Account for bars above
                if (cfg.showHealthBar && cfg.healthBarPosition == BarPosition::Top) {
                    offset -= cfg.healthBarWidth + cfg.healthBarOffset + 2;
                }
                if (cfg.showManaBar && cfg.manaBarPosition == BarPosition::Top) {
                    offset -= cfg.manaBarWidth + cfg.manaBarOffset + 2;
                }
            } else if (textPos == PlayerTextPosition::BelowBox) {
                offset = box.height + cfg.distanceOffset;
                // Account for bars below
                if (cfg.showHealthBar && cfg.healthBarPosition == BarPosition::Bottom) {
                    offset += cfg.healthBarWidth + cfg.healthBarOffset + 2;
                }
                if (cfg.showManaBar && cfg.manaBarPosition == BarPosition::Bottom) {
                    offset += cfg.manaBarWidth + cfg.manaBarOffset + 2;
                }
            } else if (textPos == PlayerTextPosition::InsideTop) {
                offset = 4;
            } else if (textPos == PlayerTextPosition::InsideBottom) {
                offset = box.height - textHeight - 4;
            }
            return offset;
        }

        void RenderPlayerName(const PlayerData& player, const MinimalD3D11::Color& color) {
            const auto& cfg = m_config.playerESP;
            if (cfg.namePosition == PlayerTextPosition::Hidden) return;

            const Rect& box = player.screenBox;
            float fontSize = ScaledFontSize(cfg.fontSize);
            float textHeight = m_draw->MeasureTextHeight("Segoe UI", fontSize, m_config.outlineThickness);

            // Build display string buffer
            char displayText[NAME_MAX_LEN + 32];
            if (cfg.distanceWithName && cfg.showDistance && cfg.distancePosition != PlayerTextPosition::Hidden) {
                snprintf(displayText, sizeof(displayText), "%s [%.0fm]", player.name, player.worldDistance);
            } else {
                SafeStrCopy(displayText, player.name, sizeof(displayText));
            }

            float textX = box.x + box.width / 2;
            float textY = box.y + GetTextYOffset(cfg.namePosition, box, cfg, textHeight);

            m_draw->DrawText(displayText, textX, textY, "Segoe UI", fontSize, color,
                            m_config.colors.textShadow, m_config.outlineThickness, MinimalD3D11::TextAlign::Center);
        }

        void RenderPlayerDistance(const PlayerData& player) {
            const auto& cfg = m_config.playerESP;
            // Skip if hidden or combined with name
            if (cfg.distancePosition == PlayerTextPosition::Hidden) return;
            if (cfg.distanceWithName) return;

            const Rect& box = player.screenBox;
            float distFontSz = ScaledFontSize(15.0f);
            float textHeight = m_draw->MeasureTextHeight("Segoe UI", distFontSz, m_config.outlineThickness);

            char distStr[32];
            snprintf(distStr, sizeof(distStr), "%.0fm", player.worldDistance);

            float textX = box.x + box.width / 2;
            float textY = box.y + GetTextYOffset(cfg.distancePosition, box, cfg, textHeight);

            // Offset if name is at same position
            if (cfg.showName && cfg.namePosition == cfg.distancePosition) {
                float nameFontSz = ScaledFontSize(cfg.fontSize);
                float nameHeight = m_draw->MeasureTextHeight("Segoe UI", nameFontSz, m_config.outlineThickness);
                textY += (cfg.distancePosition == PlayerTextPosition::AboveBox) ? -nameHeight - 2 : nameHeight + 2;
            }

            m_draw->DrawText(distStr, textX, textY, "Segoe UI", distFontSz, m_config.colors.textSecondary,
                            m_config.colors.textShadow, m_config.outlineThickness, MinimalD3D11::TextAlign::Center);
        }

        void RenderPlayerSnapline(const PlayerData& player, const MinimalD3D11::Color& color) {
            const auto& cfg = m_config.playerESP;

            // Calculate origin point
            float originX = m_screenWidth / 2.0f;
            float originY;
            switch (cfg.snaplineOrigin) {
                case SnaplineOrigin::Top: originY = 0; break;
                case SnaplineOrigin::Bottom: originY = (float)m_screenHeight; break;
                default: originY = m_screenHeight / 2.0f; break;
            }

            // Draw line to bottom center of player box
            Vec2 target(player.screenBox.x + player.screenBox.width / 2,
                       player.screenBox.y + player.screenBox.height);

            MinimalD3D11::Color lineColor = ApplyAlpha(color, 0.5f);

            if (cfg.snaplineStyle == SnaplineStyle::Dashed) {
                // Draw dashed line
                float dx = target.x - originX;
                float dy = target.y - originY;
                float length = sqrtf(dx * dx + dy * dy);
                float dashLen = 10.0f, gapLen = 5.0f;
                float nx = dx / length, ny = dy / length;

                for (float d = 0; d < length; d += dashLen + gapLen) {
                    float startX = originX + nx * d;
                    float startY = originY + ny * d;
                    float endD = (std::min)(d + dashLen, length);
                    float endX = originX + nx * endD;
                    float endY = originY + ny * endD;
                    m_draw->DrawLine(startX, startY, endX, endY, cfg.snaplineThickness, lineColor);
                }
            } else {
                m_draw->DrawLine(originX, originY, target.x, target.y, cfg.snaplineThickness, lineColor);
            }
        }

        // ========================================================================
        // WAYPOINT RENDERING
        // ========================================================================

        void RenderWaypoints() {
            if (m_waypointCount == 0) return;
            for (int i = 0; i < m_waypointCount; i++) {
                const WaypointData& wp = m_waypoints[i];

                if (m_config.respectOcclusion && !wp.isVisible) continue;

                // Draw waypoint marker
                float size = m_config.worldESP.waypointIconSize;

                // Diamond shape
                m_draw->DrawLine(wp.screenPos.x, wp.screenPos.y - size/2,
                                wp.screenPos.x + size/2, wp.screenPos.y, 1.0f, wp.color);
                m_draw->DrawLine(wp.screenPos.x + size/2, wp.screenPos.y,
                                wp.screenPos.x, wp.screenPos.y + size/2, 1.0f, wp.color);
                m_draw->DrawLine(wp.screenPos.x, wp.screenPos.y + size/2,
                                wp.screenPos.x - size/2, wp.screenPos.y, 1.0f, wp.color);
                m_draw->DrawLine(wp.screenPos.x - size/2, wp.screenPos.y,
                                wp.screenPos.x, wp.screenPos.y - size/2, 1.0f, wp.color);

                // Name
                DrawTextWithOutline(wp.screenPos.x, wp.screenPos.y - size/2 - 16,
                                   wp.name, wp.color, true);

                // Distance
                if (m_config.worldESP.showWaypointDistance && wp.worldDistance > 0) {
                    char distStr[32];
                    snprintf(distStr, sizeof(distStr), "%.0fm", wp.worldDistance);
                    DrawTextWithOutline(wp.screenPos.x, wp.screenPos.y + size/2 + 4,
                                       distStr, m_config.colors.textSecondary, true);
                }
            }
        }

        // ========================================================================
        // TIMER UPDATES
        // ========================================================================

        void UpdateTimers(float deltaTime) {
            // Update FPS counter
            m_frameCount++;
            m_fpsTimer += deltaTime;
            if (m_fpsTimer >= 1.0f) {
                m_fps = m_frameCount;
                m_frameCount = 0;
                m_fpsTimer = 0.0f;
            }

            // Update hit marker
            if (m_hitMarkerTimer > 0) {
                m_hitMarkerTimer -= deltaTime;
            }

            // Update damage flash
            if (m_damageFlashTimer > 0) {
                m_damageFlashTimer -= deltaTime;
            }

            // Update alerts and compact expired ones
            int newAlertCount = 0;
            for (int i = 0; i < m_alertCount; i++) {
                AlertData& alert = m_alerts[i];
                alert.timeRemaining -= deltaTime;

                // Skip expired alerts (compaction)
                if (alert.timeRemaining <= 0) continue;

                // Fade in
                if (alert.alpha < 1.0f) {
                    alert.alpha += deltaTime * m_config.alerts.animationSpeed;
                    if (alert.alpha > 1.0f) alert.alpha = 1.0f;
                }
                // Fade out near end
                if (alert.timeRemaining < 0.5f && m_config.alerts.fadeOut) {
                    alert.alpha = alert.timeRemaining / 0.5f;
                }

                // Keep this alert (compact in place)
                if (newAlertCount != i) {
                    m_alerts[newAlertCount] = m_alerts[i];
                }
                newAlertCount++;
            }
            m_alertCount = newAlertCount;

            // Update kill feed and compact expired ones
            int newKillFeedCount = 0;
            for (int i = 0; i < m_killFeedCount; i++) {
                KillFeedEntry& entry = m_killFeed[i];
                entry.timeRemaining -= deltaTime;

                // Skip expired entries (compaction)
                if (entry.timeRemaining <= 0) continue;

                if (entry.timeRemaining < 1.0f && m_config.killFeed.fadeOut) {
                    entry.alpha = entry.timeRemaining;
                }

                // Keep this entry (compact in place)
                if (newKillFeedCount != i) {
                    m_killFeed[newKillFeedCount] = m_killFeed[i];
                }
                newKillFeedCount++;
            }
            m_killFeedCount = newKillFeedCount;
        }

        // ========================================================================
        // RADAR RENDERING
        // ========================================================================

        void RenderRadar() {
            const auto& cfg = m_config.radar;
            float cx = cfg.posX + cfg.radius;
            float cy = cfg.posY + cfg.radius;

            // Background
            if (cfg.showBackground) {
                if (cfg.circular) {
                    m_draw->DrawCircle(cx, cy, cfg.radius,
                        ApplyAlpha(cfg.backgroundColor, cfg.backgroundAlpha));
                } else {
                    m_draw->DrawRect(cfg.posX, cfg.posY, cfg.radius * 2, cfg.radius * 2,
                        ApplyAlpha(cfg.backgroundColor, cfg.backgroundAlpha));
                }
            }

            // Distance rings
            if (cfg.showRings) {
                for (int i = 1; i <= cfg.ringCount; i++) {
                    float ringRadius = cfg.radius * i / (cfg.ringCount + 1);
                    m_draw->DrawCircleOutline(cx, cy, ringRadius, 1.0f, cfg.ringColor);
                }
            }

            // Crosshair
            if (cfg.showCrosshair) {
                m_draw->DrawLine(cx - cfg.radius * 0.8f, cy, cx + cfg.radius * 0.8f, cy, 1.0f, cfg.crosshairColor);
                m_draw->DrawLine(cx, cy - cfg.radius * 0.8f, cx, cy + cfg.radius * 0.8f, 1.0f, cfg.crosshairColor);
            }

            // Cardinal directions - properly measured and centered
            if (cfg.showCardinals) {
                float angle = cfg.rotateWithPlayer ? -m_playerFacing : 0;
                float fontSize = ScaledFontSize(16.0f);
                float outline = m_config.outlineThickness;

                // Cache cardinal widths and height - only remeasure if font size or outline changed
                if (m_cachedCardinalFontSize != fontSize || m_cachedCardinalOutline != outline) {
                    m_cachedCardinalWidths[0] = m_draw->MeasureText("N", "Segoe UI", fontSize, outline);
                    m_cachedCardinalWidths[1] = m_draw->MeasureText("S", "Segoe UI", fontSize, outline);
                    m_cachedCardinalWidths[2] = m_draw->MeasureText("E", "Segoe UI", fontSize, outline);
                    m_cachedCardinalWidths[3] = m_draw->MeasureText("W", "Segoe UI", fontSize, outline);
                    m_cachedCardinalTextHeight = m_draw->MeasureTextHeight("Segoe UI", fontSize, outline);
                    m_cachedCardinalFontSize = fontSize;
                    m_cachedCardinalOutline = outline;
                }

                float nWidth = m_cachedCardinalWidths[0];
                float sWidth = m_cachedCardinalWidths[1];
                float eWidth = m_cachedCardinalWidths[2];
                float wWidth = m_cachedCardinalWidths[3];

                // To vertically center text: use half of measured text height
                float centerOffsetY = m_cachedCardinalTextHeight * 0.5f;

                // Same offset from edge for all cardinals
                const float edgePad = 10.0f;
                float offset = cfg.radius - edgePad;

                // N - at top
                float nx = cx + sinf(angle) * offset;
                float ny = cy - cosf(angle) * offset;
                m_draw->DrawText("N", nx - nWidth * 0.5f, ny - centerOffsetY, "Segoe UI", fontSize, cfg.cardinalColor,
                                m_config.colors.textShadow, outline);

                // S - at bottom
                float sx = cx + sinf(angle + 3.14159f) * offset;
                float sy = cy - cosf(angle + 3.14159f) * offset;
                m_draw->DrawText("S", sx - sWidth * 0.5f, sy - centerOffsetY, "Segoe UI", fontSize, cfg.cardinalColor,
                                m_config.colors.textShadow, outline);

                // E - at right
                float ex = cx + sinf(angle + 1.5708f) * offset;
                float ey = cy - cosf(angle + 1.5708f) * offset;
                m_draw->DrawText("E", ex - eWidth * 0.5f, ey - centerOffsetY, "Segoe UI", fontSize, cfg.cardinalColor,
                                m_config.colors.textShadow, outline);

                // W - at left
                float wx = cx + sinf(angle - 1.5708f) * offset;
                float wy = cy - cosf(angle - 1.5708f) * offset;
                m_draw->DrawText("W", wx - wWidth * 0.5f, wy - centerOffsetY, "Segoe UI", fontSize, cfg.cardinalColor,
                                m_config.colors.textShadow, outline);
            }

            // Render blips
            for (int i = 0; i < m_radarBlipCount; i++) {
                const RadarBlip& blip = m_radarBlips[i];
                Vec2 relPos = blip.worldPos;

                // Rotate if needed
                if (cfg.rotateWithPlayer) {
                    float cosA = cosf(-m_playerFacing);
                    float sinA = sinf(-m_playerFacing);
                    float rx = relPos.x * cosA - relPos.y * sinA;
                    float ry = relPos.x * sinA + relPos.y * cosA;
                    relPos = Vec2(rx, ry);
                }

                // Scale to radar (worldScale = world units that fill the radar radius)
                float blipX = cx + (relPos.x / cfg.worldScale) * cfg.radius;
                float blipY = cy + (relPos.y / cfg.worldScale) * cfg.radius;

                // Check bounds
                float dist = sqrtf((blipX - cx) * (blipX - cx) + (blipY - cy) * (blipY - cy));
                if (dist > cfg.radius) {
                    // Clamp to edge
                    float scale = cfg.radius / dist;
                    blipX = cx + (blipX - cx) * scale;
                    blipY = cy + (blipY - cy) * scale;
                }

                // Calculate alpha for distant blips
                float alpha = 1.0f;
                if (cfg.fadeDistantBlips && dist > cfg.radius * 0.7f) {
                    alpha = 1.0f - (dist - cfg.radius * 0.7f) / (cfg.radius * 0.3f);
                }

                MinimalD3D11::Color blipColor = ApplyAlpha(blip.color, alpha);
                m_draw->DrawCircle(blipX, blipY, blip.size, blipColor);

                // Direction arrow for players
                if (blip.showDirection) {
                    float arrowAngle = blip.facingAngle;
                    if (cfg.rotateWithPlayer) arrowAngle -= m_playerFacing;
                    float arrowLen = blip.size * 2;
                    float ax = blipX + sinf(arrowAngle) * arrowLen;
                    float ay = blipY - cosf(arrowAngle) * arrowLen;
                    m_draw->DrawLine(blipX, blipY, ax, ay, 1.0f, blipColor);
                }
            }

            // Self indicator (center)
            m_draw->DrawCircle(cx, cy, cfg.selfBlipSize, cfg.selfColor);

            // Border
            if (cfg.showBorder) {
                if (cfg.circular) {
                    m_draw->DrawCircleOutline(cx, cy, cfg.radius, cfg.borderThickness, cfg.borderColor);
                } else {
                    m_draw->DrawRectOutline(cfg.posX, cfg.posY, cfg.radius * 2, cfg.radius * 2, cfg.borderThickness, cfg.borderColor);
                }
            }
        }

        // ========================================================================
        // COMPASS RENDERING
        // ========================================================================

        void RenderCompass() {
            const auto& cfg = m_config.compass;
            float centerX = m_screenWidth / 2.0f;
            float left = centerX - cfg.width / 2;
            (void)(centerX + cfg.width / 2);  // right - unused but kept for reference

            // Background
            if (cfg.showBackground) {
                m_draw->DrawRect(left, cfg.posY, cfg.width, cfg.height,
                    ApplyAlpha(cfg.backgroundColor, cfg.backgroundAlpha));
            }

            // Push clip rect to prevent text from bleeding outside compass bounds
            m_draw->PushClipRect(left, cfg.posY, cfg.width, cfg.height);

            // Calculate visible angle range
            float halfFov = cfg.fieldOfView / 2.0f;
            float playerDeg = m_playerFacing * 180.0f / 3.14159f;

            // Vertical layout: degrees at top, cardinals at bottom with clear separation
            float degreeY = cfg.posY + 3;                           // Top row for degrees
            float cardinalY = cfg.posY + cfg.height - 16;           // Bottom row for cardinals

            // Draw degree markers (top row)
            if (cfg.showDegrees) {
                for (int deg = 0; deg < 360; deg += cfg.degreeInterval) {
                    float angleDiff = (float)deg - playerDeg;
                    while (angleDiff > 180) angleDiff -= 360;
                    while (angleDiff < -180) angleDiff += 360;

                    // Skip if outside visible range
                    if (fabsf(angleDiff) > halfFov) continue;

                    // Calculate X position
                    float xPos = centerX + (angleDiff / halfFov) * (cfg.width / 2);

                    char degStr[8];
                    snprintf(degStr, sizeof(degStr), "%d", deg);

                    m_draw->DrawText(degStr, xPos, degreeY, "Segoe UI", ScaledFontSize(14.0f), cfg.degreeColor,
                                    m_config.colors.textShadow, m_config.outlineThickness,
                                    MinimalD3D11::TextAlign::Center);
                }
            }

            // Draw cardinals (bottom row, larger font)
            if (cfg.showCardinals) {
                const char* cardinals[] = {"N", "E", "S", "W"};
                float cardinalDegs[] = {0, 90, 180, 270};

                for (int i = 0; i < 4; i++) {
                    float angleDiff = cardinalDegs[i] - playerDeg;
                    while (angleDiff > 180) angleDiff -= 360;
                    while (angleDiff < -180) angleDiff += 360;

                    // Skip if outside visible range
                    if (fabsf(angleDiff) > halfFov) continue;

                    // Calculate X position
                    float xPos = centerX + (angleDiff / halfFov) * (cfg.width / 2);

                    m_draw->DrawText(cardinals[i], xPos, cardinalY, "Segoe UI", ScaledFontSize(14.0f), cfg.cardinalColor,
                                    m_config.colors.textShadow, m_config.outlineThickness,
                                    MinimalD3D11::TextAlign::Center);
                }
            }

            // Pop clip rect
            m_draw->PopClipRect();

            // Center marker (triangle pointing down) - drawn after clip so it's always visible
            m_draw->DrawLine(centerX - 5, cfg.posY - 2, centerX, cfg.posY + 6, 2.0f, cfg.cardinalColor);
            m_draw->DrawLine(centerX + 5, cfg.posY - 2, centerX, cfg.posY + 6, 2.0f, cfg.cardinalColor);

            // Border
            if (cfg.showBorder) {
                m_draw->DrawRectOutline(left, cfg.posY, cfg.width, cfg.height, 1.0f, cfg.borderColor);
            }
        }

        // ========================================================================
        // CROSSHAIR RENDERING
        // ========================================================================

        void RenderCrosshair() {
            const auto& cfg = m_config.crosshair;
            float cx = m_screenWidth / 2.0f;
            float cy = m_screenHeight / 2.0f;

            float size = cfg.size;
            if (cfg.dynamicSpread) {
                size += cfg.currentSpread * cfg.spreadMultiplier;
            }

            auto drawLine = [&](float x1, float y1, float x2, float y2) {
                if (cfg.outline) {
                    m_draw->DrawLine(x1 - 1, y1, x2 - 1, y2, cfg.outlineThickness, cfg.outlineColor);
                    m_draw->DrawLine(x1 + 1, y1, x2 + 1, y2, cfg.outlineThickness, cfg.outlineColor);
                    m_draw->DrawLine(x1, y1 - 1, x2, y2 - 1, cfg.outlineThickness, cfg.outlineColor);
                    m_draw->DrawLine(x1, y1 + 1, x2, y2 + 1, cfg.outlineThickness, cfg.outlineColor);
                }
                m_draw->DrawLine(x1, y1, x2, y2, cfg.thickness, cfg.color);
            };

            switch (cfg.style) {
                case CrosshairStyle::Cross:
                    // Top
                    drawLine(cx, cy - size, cx, cy - cfg.gap);
                    // Bottom
                    drawLine(cx, cy + cfg.gap, cx, cy + size);
                    // Left
                    drawLine(cx - size, cy, cx - cfg.gap, cy);
                    // Right
                    drawLine(cx + cfg.gap, cy, cx + size, cy);
                    break;

                case CrosshairStyle::Dot:
                    if (cfg.outline) {
                        m_draw->DrawCircle(cx, cy, cfg.dotSize + 1, cfg.outlineColor);
                    }
                    m_draw->DrawCircle(cx, cy, cfg.dotSize, cfg.color);
                    break;

                case CrosshairStyle::Circle:
                    if (cfg.outline) {
                        m_draw->DrawCircleOutline(cx, cy, size + 1, cfg.outlineThickness, cfg.outlineColor);
                    }
                    m_draw->DrawCircleOutline(cx, cy, size, cfg.thickness, cfg.color);
                    break;

                case CrosshairStyle::CircleDot:
                    if (cfg.outline) {
                        m_draw->DrawCircleOutline(cx, cy, size + 1, cfg.outlineThickness, cfg.outlineColor);
                    }
                    m_draw->DrawCircleOutline(cx, cy, size, cfg.thickness, cfg.color);
                    m_draw->DrawCircle(cx, cy, cfg.dotSize, cfg.dotColor);
                    break;

                case CrosshairStyle::Chevron:
                    drawLine(cx - size, cy + size * 0.5f, cx, cy - size * 0.5f);
                    drawLine(cx, cy - size * 0.5f, cx + size, cy + size * 0.5f);
                    break;

                case CrosshairStyle::Triangle:
                    drawLine(cx, cy - size, cx - size * 0.7f, cy + size * 0.5f);
                    drawLine(cx - size * 0.7f, cy + size * 0.5f, cx + size * 0.7f, cy + size * 0.5f);
                    drawLine(cx + size * 0.7f, cy + size * 0.5f, cx, cy - size);
                    break;

                case CrosshairStyle::TShape:
                    drawLine(cx - size, cy - size, cx + size, cy - size);
                    drawLine(cx, cy - size, cx, cy + size);
                    break;

                default:
                    break;
            }

            // Center dot
            if (cfg.dot && cfg.style != CrosshairStyle::Dot && cfg.style != CrosshairStyle::CircleDot) {
                m_draw->DrawCircle(cx, cy, cfg.dotSize, cfg.dotColor);
            }

            // Hit marker
            if (cfg.showHitMarker && m_hitMarkerTimer > 0) {
                float alpha = m_hitMarkerTimer / cfg.hitMarkerDuration;
                MinimalD3D11::Color hitColor = m_hitMarkerHeadshot ? cfg.headshotColor : cfg.hitMarkerColor;
                hitColor = ApplyAlpha(hitColor, alpha);

                float hs = cfg.hitMarkerSize;
                m_draw->DrawLine(cx - hs, cy - hs, cx - hs * 0.4f, cy - hs * 0.4f, 2.0f, hitColor);
                m_draw->DrawLine(cx + hs, cy - hs, cx + hs * 0.4f, cy - hs * 0.4f, 2.0f, hitColor);
                m_draw->DrawLine(cx - hs, cy + hs, cx - hs * 0.4f, cy + hs * 0.4f, 2.0f, hitColor);
                m_draw->DrawLine(cx + hs, cy + hs, cx + hs * 0.4f, cy + hs * 0.4f, 2.0f, hitColor);
            }
        }

        // ========================================================================
        // INFO PANEL RENDERING
        // ========================================================================

        void RenderInfoPanel() {
            const auto& cfg = m_config.infoPanel;

            // Background
            float height = cfg.minHeight;
            int lineCount = 0;
            if (cfg.showFPS) lineCount++;
            if (cfg.showPlayerCount) lineCount++;
            if (cfg.showItemCount) lineCount++;
            if (cfg.showCoordinates) lineCount++;
            height = cfg.padding * 2 + lineCount * cfg.lineHeight + (cfg.showTitle ? 20 : 0);

            if (cfg.showBackground) {
                m_draw->DrawRect(cfg.posX, cfg.posY, cfg.width, height,
                    ApplyAlpha(cfg.backgroundColor, cfg.backgroundAlpha));
            }
            if (cfg.showBorder) {
                m_draw->DrawRectOutline(cfg.posX, cfg.posY, cfg.width, height, 1.0f, cfg.borderColor);
            }

            float textX = cfg.posX + cfg.padding;
            float textY = cfg.posY + cfg.padding;

            // Title
            if (cfg.showTitle) {
                DrawTextWithOutline(textX, textY, "ESP INFO", cfg.titleColor, false);
                textY += 20;
            }

            // FPS
            if (cfg.showFPS) {
                char buf[64];
                snprintf(buf, sizeof(buf), "FPS: %d", m_fps);
                DrawTextWithOutline(textX, textY, buf, cfg.textColor, false);
                textY += cfg.lineHeight;
            }

            // Player count
            if (cfg.showPlayerCount) {
                char buf[64];
                snprintf(buf, sizeof(buf), "Players: %d", m_playerCount);
                DrawTextWithOutline(textX, textY, buf, cfg.textColor, false);
                textY += cfg.lineHeight;
            }

            // Item count
            if (cfg.showItemCount) {
                char buf[64];
                snprintf(buf, sizeof(buf), "Items: %d", m_itemCount);
                DrawTextWithOutline(textX, textY, buf, cfg.textColor, false);
                textY += cfg.lineHeight;
            }

            // Coordinates
            if (cfg.showCoordinates) {
                char buf[64];
                snprintf(buf, sizeof(buf), "Pos: %.0f, %.0f", m_playerWorldPos.x, m_playerWorldPos.y);
                DrawTextWithOutline(textX, textY, buf, cfg.textColor, false);
            }
        }

        // ========================================================================
        // ALERT RENDERING
        // ========================================================================

        void RenderAlerts() {
            const auto& cfg = m_config.alerts;
            if (m_alertCount == 0) return;

            float startY;
            float centerX = m_screenWidth / 2.0f;

            switch (cfg.position) {
                case AlertPosition::TopCenter: startY = 50; break;
                case AlertPosition::TopLeft: startY = 50; centerX = 200; break;
                case AlertPosition::TopRight: startY = 50; centerX = m_screenWidth - 200.0f; break;
                case AlertPosition::BottomCenter: startY = m_screenHeight - 150.0f; break;
                case AlertPosition::Center: startY = m_screenHeight / 2.0f - 50; break;
                default: startY = 50; break;
            }

            float y = startY;
            for (int i = 0; i < m_alertCount; i++) {
                const AlertData& alert = m_alerts[i];

                MinimalD3D11::Color typeColor;
                switch (alert.type) {
                    case AlertType::Warning: typeColor = cfg.warningColor; break;
                    case AlertType::Danger: typeColor = cfg.dangerColor; break;
                    case AlertType::Success: typeColor = cfg.successColor; break;
                    case AlertType::Custom: typeColor = alert.customColor; break;
                    default: typeColor = cfg.infoColor; break;
                }

                float alertFontSz = ScaledFontSize(16.0f);
                float outline = m_config.outlineThickness;
                float alertTextH = m_draw->MeasureTextHeight("Segoe UI", alertFontSz, outline);
                float textWidth = m_draw->MeasureText(alert.message, "Segoe UI", alertFontSz, outline);
                float boxWidth = (std::min)(textWidth + outline * 2 + cfg.padding * 2 + 8, cfg.maxWidth);  // +8 for left accent bar
                float boxHeight = alertTextH + 14.0f;

                float boxX = centerX - boxWidth / 2;
                float boxY = y;

                // Calculate fade progress (1.0 = fully visible, 0.0 = gone)
                // When fading out (timeRemaining < 0.5), use that as the scale factor
                float fadeScale = 1.0f;
                if (alert.timeRemaining < 0.5f && cfg.fadeOut) {
                    fadeScale = alert.timeRemaining / 0.5f;
                    fadeScale = (std::max)(0.0f, fadeScale);
                }

                // Slide animation for new alerts fading in
                if (cfg.slideIn && alert.alpha < 1.0f && alert.timeRemaining > 0.5f) {
                    boxY -= (1.0f - alert.alpha) * 20.0f;
                }

                // Slide down animation when fading out
                if (fadeScale < 1.0f) {
                    boxY += (1.0f - fadeScale) * 15.0f;
                }

                // Background
                if (cfg.showBackground) {
                    m_draw->DrawRect(boxX, boxY, boxWidth, boxHeight,
                        ApplyAlpha(cfg.backgroundColor, alert.alpha * 0.9f));
                }

                // Left accent bar
                m_draw->DrawRect(boxX, boxY, 4, boxHeight, ApplyAlpha(typeColor, alert.alpha));

                // Border
                if (cfg.showBorder) {
                    m_draw->DrawRectOutline(boxX, boxY, boxWidth, boxHeight, 1.0f,
                        ApplyAlpha(typeColor, alert.alpha * 0.5f));
                }

                // Text
                DrawTextWithOutline(boxX + cfg.padding + 4, boxY + (boxHeight - alertTextH) / 2,
                    alert.message, ApplyAlpha(m_config.colors.textPrimary, alert.alpha), false);

                // Space contribution scales with fade - alerts below smoothly move up as this one fades
                float spaceContribution = (boxHeight + cfg.spacing) * fadeScale;
                y += spaceContribution;
            }
        }

        // ========================================================================
        // KILL FEED RENDERING
        // ========================================================================

        void RenderKillFeed() {
            const auto& cfg = m_config.killFeed;
            if (m_killFeedCount == 0) return;

            float posX = cfg.posX;
            if (posX < 0) posX = m_screenWidth + posX - cfg.width;

            float y = cfg.posY;

            for (int i = 0; i < m_killFeedCount; i++) {
                const KillFeedEntry& entry = m_killFeed[i];
                float alpha = entry.alpha;

                // Background
                if (cfg.showBackground) {
                    m_draw->DrawRect(posX, y, cfg.width, cfg.entryHeight,
                        ApplyAlpha(cfg.backgroundColor, alpha * cfg.backgroundAlpha));
                }

                float textX = posX + 8;

                // Killer name
                MinimalD3D11::Color killerColor = entry.isSelfKill ? cfg.selfKillColor : cfg.killerColor;
                DrawTextWithOutline(textX, y + 4, entry.killerName, ApplyAlpha(killerColor, alpha), false);
                textX += m_draw->MeasureText(entry.killerName, "Segoe UI", ScaledFontSize(16.0f), m_config.outlineThickness) + 10;

                // Weapon
                if (entry.weaponName[0] != '\0') {
                    char weaponText[NAME_MAX_LEN + 8];
                    if (entry.headshot) {
                        snprintf(weaponText, sizeof(weaponText), "[%s] HS", entry.weaponName);
                    } else {
                        snprintf(weaponText, sizeof(weaponText), "[%s]", entry.weaponName);
                    }
                    DrawTextWithOutline(textX, y + 4, weaponText, ApplyAlpha(cfg.weaponColor, alpha), false);
                    textX += m_draw->MeasureText(weaponText, "Segoe UI", ScaledFontSize(16.0f), m_config.outlineThickness) + 10;
                }

                // Victim name
                DrawTextWithOutline(textX, y + 4, entry.victimName, ApplyAlpha(cfg.victimColor, alpha), false);

                y += cfg.entryHeight + cfg.spacing;
            }
        }

        // ========================================================================
        // THREAT INDICATOR RENDERING
        // ========================================================================

        void RenderThreatIndicators() {
            // Early out if nothing to render
            if (m_threatCount == 0 && m_damageFlashTimer <= 0) return;

            const auto& cfg = m_config.threatIndicator;
            float cx = m_screenWidth / 2.0f;
            float cy = m_screenHeight / 2.0f;

            // Damage flash overlay
            if (cfg.showDamageIndicator && m_damageFlashTimer > 0) {
                float alpha = (m_damageFlashTimer / cfg.damageFlashDuration) * cfg.damageFlashAlpha;
                MinimalD3D11::Color flashColor = ApplyAlpha(cfg.damageColor, alpha);

                if (cfg.directionalDamage) {
                    // Draw directional indicator
                    float angle = m_lastDamageAngle;
                    float dist = 100.0f;
                    (void)(cx + sinf(angle) * dist);  // ax - unused
                    (void)(cy - cosf(angle) * dist);  // ay - unused

                    // Draw arc segment
                    for (int i = -20; i <= 20; i += 5) {
                        float a1 = angle + i * 0.0174533f;
                        float a2 = angle + (i + 5) * 0.0174533f;
                        m_draw->DrawLine(
                            cx + sinf(a1) * dist, cy - cosf(a1) * dist,
                            cx + sinf(a2) * dist, cy - cosf(a2) * dist, 3.0f,
                            flashColor);
                    }
                } else {
                    // Full screen flash (vignette effect approximation)
                    m_draw->DrawRect(0, 0, 50, (float)m_screenHeight, flashColor);
                    m_draw->DrawRect((float)m_screenWidth - 50, 0, 50, (float)m_screenHeight, flashColor);
                }
            }

            // Threat arrows
            if (cfg.showArrows) {
                for (int i = 0; i < m_threatCount; i++) {
                    const ThreatData& threat = m_threats[i];
                    float alpha = threat.intensity;
                    if (cfg.arrowFade) {
                        alpha *= 1.0f - (threat.distance / 100.0f);
                    }
                    if (alpha <= 0) continue;

                    MinimalD3D11::Color arrowColor = ApplyAlpha(cfg.arrowColor, alpha);

                    float angle = threat.angle;
                    float ax = cx + sinf(angle) * cfg.arrowDistance;
                    float ay = cy - cosf(angle) * cfg.arrowDistance;

                    // Draw arrow pointing inward
                    float arrowAngle = angle + 3.14159f;
                    float tipX = ax + sinf(arrowAngle) * cfg.arrowSize;
                    float tipY = ay - cosf(arrowAngle) * cfg.arrowSize;

                    m_draw->DrawLine(ax, ay, tipX, tipY, cfg.arrowThickness, arrowColor);

                    // Arrow head
                    float headAngle1 = arrowAngle + 0.5f;
                    float headAngle2 = arrowAngle - 0.5f;
                    float headLen = cfg.arrowSize * 0.4f;
                    m_draw->DrawLine(tipX, tipY,
                        tipX - sinf(headAngle1) * headLen, tipY + cosf(headAngle1) * headLen, cfg.arrowThickness, arrowColor);
                    m_draw->DrawLine(tipX, tipY,
                        tipX - sinf(headAngle2) * headLen, tipY + cosf(headAngle2) * headLen, cfg.arrowThickness, arrowColor);
                }
            }
        }

        // ========================================================================
        // TRACER RENDERING
        // ========================================================================

        void RenderTracers() {
            if (m_projectileCount == 0) return;
            const auto& cfg = m_config.tracers;

            for (int i = 0; i < m_projectileCount; i++) {
                const ProjectileData& proj = m_projectiles[i];
                m_draw->DrawLine(proj.startPos.x, proj.startPos.y, proj.endPos.x, proj.endPos.y, cfg.projectileThickness, proj.color);
            }
        }

        // ========================================================================
        // SKELETON RENDERING
        // ========================================================================

        void RenderSkeletons() {
            if (m_skeletonCount == 0) return;
            const auto& cfg = m_config.playerESP;
            if (!cfg.showSkeleton) return;

            // Check if occlusion is enabled and we have geometry
            const bool doOcclusion = cfg.skeletonOcclusion && m_levelGeometry != nullptr;

            for (int s = 0; s < m_skeletonCount; s++) {
                const SkeletonData& skeleton = m_skeletons[s];

                // Draw connections
                for (int c = 0; c < skeleton.connectionCount; c++) {
                    const SkeletonConnection& conn = skeleton.connections[c];
                    if (conn.jointA < 0 || conn.jointA >= skeleton.jointCount) continue;
                    if (conn.jointB < 0 || conn.jointB >= skeleton.jointCount) continue;

                    const BoneJoint& j1 = skeleton.joints[conn.jointA];
                    const BoneJoint& j2 = skeleton.joints[conn.jointB];

                    // Early exit: both joints off-screen
                    if (!j1.isVisible || !j2.isVisible) continue;

                    // Determine bone color based on occlusion
                    MinimalD3D11::Color boneColor = skeleton.color;

                    if (doOcclusion && j1.hasWorldPos && j2.hasWorldPos) {
                        // Check visibility of both joints (inline to avoid incomplete type issue)
                        bool vis1 = CheckPointVisible(j1.worldPos);
                        bool vis2 = CheckPointVisible(j2.worldPos);

                        if (!vis1 && !vis2) {
                            // Both occluded
                            if (cfg.skeletonHideFullyOccluded) continue;
                            boneColor = cfg.skeletonOccludedColor;
                        } else if (!vis1 || !vis2) {
                            // Partially occluded - blend colors
                            boneColor = MinimalD3D11::Color(
                                (cfg.skeletonVisibleColor.r + cfg.skeletonOccludedColor.r) / 2,
                                (cfg.skeletonVisibleColor.g + cfg.skeletonOccludedColor.g) / 2,
                                (cfg.skeletonVisibleColor.b + cfg.skeletonOccludedColor.b) / 2,
                                (cfg.skeletonVisibleColor.a + cfg.skeletonOccludedColor.a) / 2
                            );
                        } else {
                            // Both visible
                            boneColor = cfg.skeletonVisibleColor;
                        }
                    }

                    m_draw->DrawLine(j1.screenPos.x, j1.screenPos.y,
                                    j2.screenPos.x, j2.screenPos.y, cfg.skeletonThickness, boneColor);
                }

                // Draw joints
                for (int j = 0; j < skeleton.jointCount; j++) {
                    const BoneJoint& joint = skeleton.joints[j];
                    if (!joint.isVisible) continue;

                    MinimalD3D11::Color jointColor = skeleton.color;

                    if (doOcclusion && joint.hasWorldPos) {
                        bool vis = CheckPointVisible(joint.worldPos);
                        if (!vis) {
                            if (cfg.skeletonHideFullyOccluded) continue;
                            jointColor = cfg.skeletonOccludedColor;
                        } else {
                            jointColor = cfg.skeletonVisibleColor;
                        }
                    }

                    m_draw->DrawCircle(joint.screenPos.x, joint.screenPos.y, 3.0f, jointColor);
                }
            }
        }

        // ========================================================================
        // TEXT RENDERING HELPERS
        // ========================================================================

        // Basic text with outline - uses library's TextAlign
        void DrawTextWithOutline(float x, float y, const char* text,
                                const MinimalD3D11::Color& color, bool centered) {
            MinimalD3D11::TextAlign align = centered ? MinimalD3D11::TextAlign::Center : MinimalD3D11::TextAlign::Left;

            if (!m_config.drawOutlines) {
                m_draw->DrawText(text, x, y, "Segoe UI", ScaledFontSize(16.0f), color,
                                MinimalD3D11::Color(0, 0, 0, 0), 0.0f, align);
                return;
            }

            // Use library's outline support
            m_draw->DrawText(text, x, y, "Segoe UI", ScaledFontSize(16.0f), color,
                            m_config.colors.textShadow, m_config.outlineThickness, align);
        }

        // Note: Old RenderItemLabel removed - now using RenderItemTextLabel and RenderItemBoxLabel
    };

    // ============================================================================
    // PRESET CONFIGURATIONS
    // ============================================================================

    inline ESPConfig CreateDefaultConfig() {
        return ESPConfig();
    }

    inline ESPConfig CreateMinimalConfig() {
        ESPConfig cfg;
        cfg.itemESP.displayMode = ItemDisplayMode::Minimal;
        cfg.itemESP.showDescription = false;
        cfg.itemESP.showDistance = false;
        cfg.playerESP.boxStyle = BoxStyle::Corners;
        cfg.playerESP.showManaBar = false;
        cfg.playerESP.showName = true;
        cfg.playerESP.showDistance = false;
        cfg.drawOutlines = false;
        return cfg;
    }

    inline ESPConfig CreateDetailedConfig() {
        ESPConfig cfg;
        cfg.itemESP.displayMode = ItemDisplayMode::Full;
        cfg.itemESP.showDescription = true;
        cfg.itemESP.showDistance = true;
        cfg.itemESP.showRarityGlow = true;
        cfg.playerESP.boxStyle = BoxStyle::Full;
        cfg.playerESP.showHealthBar = true;
        cfg.playerESP.showManaBar = true;
        cfg.playerESP.showName = true;
        cfg.playerESP.showDistance = true;
        cfg.playerESP.showSnaplines = true;
        return cfg;
    }

    inline ESPConfig CreateStreamFriendlyConfig() {
        ESPConfig cfg;
        cfg.globalAlpha = 0.7f;
        cfg.itemESP.displayMode = ItemDisplayMode::NameOnly;
        cfg.itemESP.maxVisibleItems = 20;
        cfg.playerESP.boxStyle = BoxStyle::Corners;
        cfg.playerESP.showHealthBar = true;
        cfg.playerESP.showManaBar = false;
        cfg.playerESP.showSnaplines = false;
        return cfg;
    }

    // Clean/modern style with fancy boxes and anti-clutter
    inline ESPConfig CreateCleanModernConfig() {
        ESPConfig cfg;
        cfg.itemESP.displayMode = ItemDisplayMode::LineToFancyBox;
        cfg.itemESP.fancyBoxGradient = true;
        cfg.itemESP.fancyBoxShadow = true;
        cfg.itemESP.showDistance = true;
        cfg.itemESP.distancePosition = DistancePosition::BelowName;
        cfg.itemESP.lineLength = 80.0f;
        cfg.playerESP.boxStyle = BoxStyle::Corners;
        cfg.playerESP.cornerLength = 15.0f;
        cfg.playerESP.showHealthBar = true;
        cfg.playerESP.healthBarPosition = BarPosition::Left;
        cfg.playerESP.showManaBar = false;
        cfg.playerESP.showName = true;
        cfg.drawOutlines = true;
        return cfg;
    }

    // Anti-clutter style with anti-overlap enabled (works with any display mode)
    inline ESPConfig CreateAntiClutterConfig() {
        ESPConfig cfg;
        cfg.itemESP.displayMode = ItemDisplayMode::DotWithName;
        cfg.itemESP.enableAntiOverlap = true;  // Key setting - prevents label overlap
        cfg.itemESP.showDistance = true;
        cfg.itemESP.distancePosition = DistancePosition::BelowName;
        cfg.itemESP.lineLength = 60.0f;
        cfg.itemESP.minLabelSpacing = 25.0f;
        cfg.playerESP.boxStyle = BoxStyle::Corners;
        cfg.playerESP.showHealthBar = true;
        cfg.playerESP.showManaBar = false;
        cfg.playerESP.showName = true;
        cfg.playerESP.showSnaplines = false;
        cfg.drawOutlines = true;
        return cfg;
    }

    // Simple dot + name style for minimal visual clutter
    inline ESPConfig CreateSimpleDotConfig() {
        ESPConfig cfg;
        cfg.itemESP.displayMode = ItemDisplayMode::DotWithName;
        cfg.itemESP.showDistance = true;
        cfg.itemESP.distancePosition = DistancePosition::BelowIcon;
        cfg.itemESP.iconSize = 6.0f;
        cfg.playerESP.boxStyle = BoxStyle::None;
        cfg.playerESP.showHeadDot = true;
        cfg.playerESP.headDotSize = 8.0f;
        cfg.playerESP.showHealthBar = false;
        cfg.playerESP.showManaBar = false;
        cfg.playerESP.showName = true;
        cfg.playerESP.showDistance = true;
        cfg.drawOutlines = true;
        return cfg;
    }

    // PvP-focused with enemy highlighting
    inline ESPConfig CreatePvPConfig() {
        ESPConfig cfg;
        cfg.itemESP.enabled = false; // Hide items in PvP
        cfg.playerESP.boxStyle = BoxStyle::Full;
        cfg.playerESP.boxThickness = 2.5f;
        cfg.playerESP.showHealthBar = true;
        cfg.playerESP.healthBarPosition = BarPosition::Bottom;
        cfg.playerESP.showManaBar = false;
        cfg.playerESP.showName = true;
        cfg.playerESP.showDistance = true;
        cfg.playerESP.showSnaplines = true;
        cfg.playerESP.snaplineThickness = 1.5f;
        cfg.playerESP.showHeadDot = true;
        cfg.playerESP.showFriendly = false; // Only show enemies
        cfg.playerESP.showNeutral = false;
        cfg.crosshair.enabled = true;
        cfg.crosshair.style = CrosshairStyle::Cross;
        cfg.drawOutlines = true;
        return cfg;
    }

    // Loot-focused for farming/exploration
    inline ESPConfig CreateLootFocusedConfig() {
        ESPConfig cfg;
        cfg.itemESP.displayMode = ItemDisplayMode::Full;
        cfg.itemESP.showDistance = true;
        cfg.itemESP.distancePosition = DistancePosition::BelowName;
        cfg.itemESP.showRarityGlow = true;
        cfg.itemESP.showCommon = false; // Hide common loot
        cfg.itemESP.showJunk = false;
        cfg.itemESP.maxVisibleItems = 30;
        cfg.playerESP.enabled = false; // Focus on items
        cfg.radar.enabled = true;
        cfg.drawOutlines = true;
        return cfg;
    }

    // ============================================================================
    // LEVEL GEOMETRY & VISIBILITY CHECKING SYSTEM
    // ============================================================================
    //
    // High-performance 3D level geometry for visibility (raycast) checks.
    // Uses BVH (Bounding Volume Hierarchy) with SAH construction for fast ray queries.
    //
    // Supported primitives:
    //   - AABB (Axis-Aligned Bounding Box) - fastest, good for rectangular rooms/walls
    //   - Sphere - fast, good for round obstacles
    //   - OBB (Oriented Bounding Box) - rotated boxes, good for angled walls
    //   - Capsule - cylinder with hemispherical ends, good for pillars
    //
    // Usage:
    //   LevelGeometry level;
    //   level.AddAABB(Vec3(-10, 0, -10), Vec3(10, 3, -9));  // Wall
    //   level.AddSphere(Vec3(0, 1, 0), 2.0f);               // Pillar
    //   level.Build();  // Build BVH acceleration structure
    //
    //   // In your ESP frame:
    //   bool canSee = level.IsVisible(playerPos, targetPos);
    //
    // ============================================================================

    // Capacity constants for level geometry
    // Sized for battle royale scale: ~16k primitives supports a large map with
    // hundreds of buildings, each decomposed into multiple collision shapes.
    // Memory: ~3MB for primitives + ~1MB for BVH = ~4MB total (acceptable)
    static constexpr int MAX_LEVEL_PRIMITIVES = 16384;
    static constexpr int MAX_BVH_NODES = MAX_LEVEL_PRIMITIVES * 2;
    static constexpr int BVH_LEAF_SIZE = 8;  // Larger leaves = shallower tree, better cache

    // ============================================================================
    // PRIMITIVE TYPES
    // ============================================================================

    enum class PrimitiveType : uint8_t {
        AABB,       // Axis-aligned bounding box
        Sphere,     // Sphere
        OBB,        // Oriented bounding box
        Capsule,    // Capsule (cylinder + hemispheres)
        Cylinder,   // Flat-topped cylinder (barrels, pillars, pipes)
        Wedge,      // Triangular prism (ramps, stairs, slopes)
        Cone,       // Cone (tapered shapes, funnels)
        Plane,      // Infinite plane / finite quad (floors, walls, roofs)
        ConvexHull  // Convex polyhedron (UE-compatible convex collision)
    };

    // Ray structure for intersection tests
    struct Ray {
        Vec3 origin;
        Vec3 direction;
        Vec3 invDirection;  // 1/direction (precomputed for AABB intersection)
        float tMin;
        float tMax;
        int signX, signY, signZ;  // Direction signs for AABB slab test

        Ray() : tMin(0.0001f), tMax(1e30f) {}

        Ray(const Vec3& o, const Vec3& d, float maxDist = 1e30f)
            : origin(o), direction(d), tMin(0.0001f), tMax(maxDist) {
            // Precompute inverse direction (handle division by zero)
            invDirection.x = (fabsf(d.x) > 1e-8f) ? 1.0f / d.x : (d.x >= 0 ? 1e30f : -1e30f);
            invDirection.y = (fabsf(d.y) > 1e-8f) ? 1.0f / d.y : (d.y >= 0 ? 1e30f : -1e30f);
            invDirection.z = (fabsf(d.z) > 1e-8f) ? 1.0f / d.z : (d.z >= 0 ? 1e30f : -1e30f);
            signX = (invDirection.x < 0) ? 1 : 0;
            signY = (invDirection.y < 0) ? 1 : 0;
            signZ = (invDirection.z < 0) ? 1 : 0;
        }
    };

    // AABB for BVH nodes and AABB primitives
    // Note: Using minPt/maxPt to avoid Windows min/max macro conflicts
    struct AABB {
        Vec3 minPt;
        Vec3 maxPt;

        AABB() : minPt(1e30f, 1e30f, 1e30f), maxPt(-1e30f, -1e30f, -1e30f) {}
        AABB(const Vec3& mn, const Vec3& mx) : minPt(mn), maxPt(mx) {}

        Vec3 Center() const {
            return Vec3((minPt.x + maxPt.x) * 0.5f, (minPt.y + maxPt.y) * 0.5f, (minPt.z + maxPt.z) * 0.5f);
        }

        Vec3 Extent() const {
            return Vec3(maxPt.x - minPt.x, maxPt.y - minPt.y, maxPt.z - minPt.z);
        }

        float SurfaceArea() const {
            Vec3 e = Extent();
            return 2.0f * (e.x * e.y + e.y * e.z + e.z * e.x);
        }

        void Expand(const Vec3& p) {
            minPt.x = fminf(minPt.x, p.x); minPt.y = fminf(minPt.y, p.y); minPt.z = fminf(minPt.z, p.z);
            maxPt.x = fmaxf(maxPt.x, p.x); maxPt.y = fmaxf(maxPt.y, p.y); maxPt.z = fmaxf(maxPt.z, p.z);
        }

        void Expand(const AABB& other) {
            minPt.x = fminf(minPt.x, other.minPt.x); minPt.y = fminf(minPt.y, other.minPt.y); minPt.z = fminf(minPt.z, other.minPt.z);
            maxPt.x = fmaxf(maxPt.x, other.maxPt.x); maxPt.y = fmaxf(maxPt.y, other.maxPt.y); maxPt.z = fmaxf(maxPt.z, other.maxPt.z);
        }

        // Fast ray-AABB intersection (slab method with precomputed inverse direction)
        // Returns true if ray intersects AABB within [tMin, tMax]
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            const Vec3* bounds[2] = { &minPt, &maxPt };

            float txMin = (bounds[ray.signX]->x - ray.origin.x) * ray.invDirection.x;
            float txMax = (bounds[1 - ray.signX]->x - ray.origin.x) * ray.invDirection.x;
            float tyMin = (bounds[ray.signY]->y - ray.origin.y) * ray.invDirection.y;
            float tyMax = (bounds[1 - ray.signY]->y - ray.origin.y) * ray.invDirection.y;

            if (txMin > tyMax || tyMin > txMax) return false;

            tNear = fmaxf(txMin, tyMin);
            tFar = fminf(txMax, tyMax);

            float tzMin = (bounds[ray.signZ]->z - ray.origin.z) * ray.invDirection.z;
            float tzMax = (bounds[1 - ray.signZ]->z - ray.origin.z) * ray.invDirection.z;

            if (tNear > tzMax || tzMin > tFar) return false;

            tNear = fmaxf(tNear, tzMin);
            tFar = fminf(tFar, tzMax);

            return tNear <= tFar && tFar >= ray.tMin && tNear <= ray.tMax;
        }

        // Quick intersection test (no t values needed)
        bool IntersectFast(const Ray& ray) const {
            float tNear, tFar;
            return Intersect(ray, tNear, tFar);
        }
    };

    // OBB (Oriented Bounding Box)
    struct OBB {
        Vec3 center;
        Vec3 halfExtents;
        Vec3 axisX, axisY, axisZ;  // Orthonormal basis vectors

        OBB() : halfExtents(1, 1, 1), axisX(1, 0, 0), axisY(0, 1, 0), axisZ(0, 0, 1) {}

        // Create OBB from center, half-extents, and rotation (yaw in radians around Y axis)
        static OBB FromYawRotation(const Vec3& center, const Vec3& halfExt, float yaw) {
            OBB obb;
            obb.center = center;
            obb.halfExtents = halfExt;
            float c = cosf(yaw), s = sinf(yaw);
            obb.axisX = Vec3(c, 0, s);
            obb.axisY = Vec3(0, 1, 0);
            obb.axisZ = Vec3(-s, 0, c);
            return obb;
        }

        // Create OBB from full rotation matrix (column vectors)
        static OBB FromRotation(const Vec3& center, const Vec3& halfExt,
                                const Vec3& ax, const Vec3& ay, const Vec3& az) {
            OBB obb;
            obb.center = center;
            obb.halfExtents = halfExt;
            obb.axisX = ax;
            obb.axisY = ay;
            obb.axisZ = az;
            return obb;
        }

        AABB GetAABB() const {
            // Compute AABB that encloses the OBB
            Vec3 absX(fabsf(axisX.x), fabsf(axisX.y), fabsf(axisX.z));
            Vec3 absY(fabsf(axisY.x), fabsf(axisY.y), fabsf(axisY.z));
            Vec3 absZ(fabsf(axisZ.x), fabsf(axisZ.y), fabsf(axisZ.z));

            float ex = halfExtents.x * absX.x + halfExtents.y * absY.x + halfExtents.z * absZ.x;
            float ey = halfExtents.x * absX.y + halfExtents.y * absY.y + halfExtents.z * absZ.y;
            float ez = halfExtents.x * absX.z + halfExtents.y * absY.z + halfExtents.z * absZ.z;

            return AABB(Vec3(center.x - ex, center.y - ey, center.z - ez),
                       Vec3(center.x + ex, center.y + ey, center.z + ez));
        }

        // Ray-OBB intersection using slab method in OBB local space
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            // Transform ray to OBB local space
            Vec3 delta = ray.origin - center;
            Vec3 localOrigin(
                delta.x * axisX.x + delta.y * axisX.y + delta.z * axisX.z,
                delta.x * axisY.x + delta.y * axisY.y + delta.z * axisY.z,
                delta.x * axisZ.x + delta.y * axisZ.y + delta.z * axisZ.z
            );
            Vec3 localDir(
                ray.direction.x * axisX.x + ray.direction.y * axisX.y + ray.direction.z * axisX.z,
                ray.direction.x * axisY.x + ray.direction.y * axisY.y + ray.direction.z * axisY.z,
                ray.direction.x * axisZ.x + ray.direction.y * axisZ.y + ray.direction.z * axisZ.z
            );

            // Now do standard AABB slab test with half-extents
            tNear = ray.tMin;
            tFar = ray.tMax;

            // X slab
            if (fabsf(localDir.x) > 1e-8f) {
                float invD = 1.0f / localDir.x;
                float t1 = (-halfExtents.x - localOrigin.x) * invD;
                float t2 = (halfExtents.x - localOrigin.x) * invD;
                if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
                tNear = fmaxf(tNear, t1);
                tFar = fminf(tFar, t2);
                if (tNear > tFar) return false;
            } else if (localOrigin.x < -halfExtents.x || localOrigin.x > halfExtents.x) {
                return false;
            }

            // Y slab
            if (fabsf(localDir.y) > 1e-8f) {
                float invD = 1.0f / localDir.y;
                float t1 = (-halfExtents.y - localOrigin.y) * invD;
                float t2 = (halfExtents.y - localOrigin.y) * invD;
                if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
                tNear = fmaxf(tNear, t1);
                tFar = fminf(tFar, t2);
                if (tNear > tFar) return false;
            } else if (localOrigin.y < -halfExtents.y || localOrigin.y > halfExtents.y) {
                return false;
            }

            // Z slab
            if (fabsf(localDir.z) > 1e-8f) {
                float invD = 1.0f / localDir.z;
                float t1 = (-halfExtents.z - localOrigin.z) * invD;
                float t2 = (halfExtents.z - localOrigin.z) * invD;
                if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
                tNear = fmaxf(tNear, t1);
                tFar = fminf(tFar, t2);
                if (tNear > tFar) return false;
            } else if (localOrigin.z < -halfExtents.z || localOrigin.z > halfExtents.z) {
                return false;
            }

            return tFar >= ray.tMin && tNear <= ray.tMax;
        }
    };

    // Sphere primitive
    struct Sphere {
        Vec3 center;
        float radius;

        Sphere() : radius(1.0f) {}
        Sphere(const Vec3& c, float r) : center(c), radius(r) {}

        AABB GetAABB() const {
            return AABB(Vec3(center.x - radius, center.y - radius, center.z - radius),
                       Vec3(center.x + radius, center.y + radius, center.z + radius));
        }

        // Ray-Sphere intersection (geometric method - fast)
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            Vec3 oc(ray.origin.x - center.x, ray.origin.y - center.y, ray.origin.z - center.z);

            // Quadratic coefficients: at^2 + bt + c = 0
            // a = 1 (direction is normalized conceptually, but we don't require it)
            float a = ray.direction.x * ray.direction.x +
                      ray.direction.y * ray.direction.y +
                      ray.direction.z * ray.direction.z;
            float b = 2.0f * (oc.x * ray.direction.x + oc.y * ray.direction.y + oc.z * ray.direction.z);
            float c = oc.x * oc.x + oc.y * oc.y + oc.z * oc.z - radius * radius;

            float discriminant = b * b - 4.0f * a * c;
            if (discriminant < 0) return false;

            float sqrtD = sqrtf(discriminant);
            float invA = 0.5f / a;
            tNear = (-b - sqrtD) * invA;
            tFar = (-b + sqrtD) * invA;

            return tFar >= ray.tMin && tNear <= ray.tMax;
        }
    };

    // Capsule primitive (cylinder with hemispherical caps)
    struct Capsule {
        Vec3 pointA;    // Center of first hemisphere
        Vec3 pointB;    // Center of second hemisphere
        float radius;

        Capsule() : radius(1.0f) {}
        Capsule(const Vec3& a, const Vec3& b, float r) : pointA(a), pointB(b), radius(r) {}

        AABB GetAABB() const {
            AABB box;
            box.Expand(Vec3(pointA.x - radius, pointA.y - radius, pointA.z - radius));
            box.Expand(Vec3(pointA.x + radius, pointA.y + radius, pointA.z + radius));
            box.Expand(Vec3(pointB.x - radius, pointB.y - radius, pointB.z - radius));
            box.Expand(Vec3(pointB.x + radius, pointB.y + radius, pointB.z + radius));
            return box;
        }

        // Ray-Capsule intersection
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            // Capsule axis
            Vec3 ab(pointB.x - pointA.x, pointB.y - pointA.y, pointB.z - pointA.z);
            float abLen2 = ab.x * ab.x + ab.y * ab.y + ab.z * ab.z;

            // If degenerate (points are same), treat as sphere
            if (abLen2 < 1e-8f) {
                Sphere sph(pointA, radius);
                return sph.Intersect(ray, tNear, tFar);
            }

            Vec3 ao(ray.origin.x - pointA.x, ray.origin.y - pointA.y, ray.origin.z - pointA.z);

            // Project ray onto capsule axis
            float abDotD = ab.x * ray.direction.x + ab.y * ray.direction.y + ab.z * ray.direction.z;
            float abDotAO = ab.x * ao.x + ab.y * ao.y + ab.z * ao.z;

            // Coefficients for infinite cylinder intersection
            float m = abDotD / abLen2;
            float n = abDotAO / abLen2;

            Vec3 q(ray.direction.x - ab.x * m, ray.direction.y - ab.y * m, ray.direction.z - ab.z * m);
            Vec3 r(ao.x - ab.x * n, ao.y - ab.y * n, ao.z - ab.z * n);

            float a = q.x * q.x + q.y * q.y + q.z * q.z;
            float b = 2.0f * (q.x * r.x + q.y * r.y + q.z * r.z);
            float c = r.x * r.x + r.y * r.y + r.z * r.z - radius * radius;

            // Check cylinder body
            float discriminant = b * b - 4.0f * a * c;
            float tBody = ray.tMax;

            if (discriminant >= 0 && a > 1e-8f) {
                float sqrtD = sqrtf(discriminant);
                float invA = 0.5f / a;
                float t0 = (-b - sqrtD) * invA;
                float t1 = (-b + sqrtD) * invA;

                // Check if intersection is within capsule body (not caps)
                for (float t : {t0, t1}) {
                    if (t >= ray.tMin && t <= ray.tMax) {
                        float y = n + t * m;  // Parameter along capsule axis
                        if (y >= 0.0f && y <= 1.0f) {
                            if (t < tBody) {
                                tBody = t;
                            }
                        }
                    }
                }
            }

            // Check hemisphere caps
            float tCap = ray.tMax;
            Sphere capA(pointA, radius);
            Sphere capB(pointB, radius);
            float tCapNear, tCapFar;

            if (capA.Intersect(ray, tCapNear, tCapFar) && tCapNear < tCap) {
                // Verify intersection is on the correct hemisphere (pointing away from B)
                Vec3 hitPt(ray.origin.x + ray.direction.x * tCapNear,
                          ray.origin.y + ray.direction.y * tCapNear,
                          ray.origin.z + ray.direction.z * tCapNear);
                Vec3 hitToA(hitPt.x - pointA.x, hitPt.y - pointA.y, hitPt.z - pointA.z);
                float dotAB = hitToA.x * ab.x + hitToA.y * ab.y + hitToA.z * ab.z;
                if (dotAB <= 0) tCap = tCapNear;
            }

            if (capB.Intersect(ray, tCapNear, tCapFar) && tCapNear < tCap) {
                Vec3 hitPt(ray.origin.x + ray.direction.x * tCapNear,
                          ray.origin.y + ray.direction.y * tCapNear,
                          ray.origin.z + ray.direction.z * tCapNear);
                Vec3 hitToB(hitPt.x - pointB.x, hitPt.y - pointB.y, hitPt.z - pointB.z);
                float dotBA = -(hitToB.x * ab.x + hitToB.y * ab.y + hitToB.z * ab.z);
                if (dotBA <= 0) tCap = tCapNear;
            }

            tNear = fminf(tBody, tCap);
            tFar = tNear;  // For visibility we only care about first hit
            return tNear < ray.tMax;
        }
    };

    // Cylinder primitive (flat-topped, no hemispherical caps)
    struct Cylinder {
        Vec3 baseCenter;  // Center of bottom circle
        Vec3 axis;        // Normalized axis direction (usually up)
        float height;     // Height along axis
        float radius;

        Cylinder() : axis(0, 1, 0), height(1.0f), radius(1.0f) {}
        Cylinder(const Vec3& base, float h, float r, const Vec3& ax = Vec3(0, 1, 0))
            : baseCenter(base), height(h), radius(r) {
            // Normalize axis
            float len = sqrtf(ax.x * ax.x + ax.y * ax.y + ax.z * ax.z);
            if (len > 1e-6f) {
                axis = Vec3(ax.x / len, ax.y / len, ax.z / len);
            } else {
                axis = Vec3(0, 1, 0);
            }
        }

        // Create vertical cylinder (most common case)
        static Cylinder Vertical(const Vec3& baseCenter, float height, float radius) {
            return Cylinder(baseCenter, height, radius, Vec3(0, 1, 0));
        }

        Vec3 GetTopCenter() const {
            return Vec3(baseCenter.x + axis.x * height,
                       baseCenter.y + axis.y * height,
                       baseCenter.z + axis.z * height);
        }

        AABB GetAABB() const {
            // Compute tight AABB for oriented cylinder
            Vec3 top = GetTopCenter();

            // For vertical cylinders, this is simple
            if (fabsf(axis.y) > 0.999f) {
                float minY = fminf(baseCenter.y, top.y);
                float maxY = fmaxf(baseCenter.y, top.y);
                return AABB(Vec3(baseCenter.x - radius, minY, baseCenter.z - radius),
                           Vec3(baseCenter.x + radius, maxY, baseCenter.z + radius));
            }

            // For tilted cylinders, compute perpendicular radius extension
            // The AABB needs to account for the radius perpendicular to the axis
            float axisExtX = fabsf(axis.x) * height * 0.5f;
            float axisExtY = fabsf(axis.y) * height * 0.5f;
            float axisExtZ = fabsf(axis.z) * height * 0.5f;

            // Perpendicular extent from radius
            float perpExtX = sqrtf(1.0f - axis.x * axis.x) * radius;
            float perpExtY = sqrtf(1.0f - axis.y * axis.y) * radius;
            float perpExtZ = sqrtf(1.0f - axis.z * axis.z) * radius;

            Vec3 center((baseCenter.x + top.x) * 0.5f,
                       (baseCenter.y + top.y) * 0.5f,
                       (baseCenter.z + top.z) * 0.5f);

            return AABB(Vec3(center.x - axisExtX - perpExtX, center.y - axisExtY - perpExtY, center.z - axisExtZ - perpExtZ),
                       Vec3(center.x + axisExtX + perpExtX, center.y + axisExtY + perpExtY, center.z + axisExtZ + perpExtZ));
        }

        // Ray-Cylinder intersection
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            // Transform ray into cylinder-local space where axis is Y
            Vec3 ao(ray.origin.x - baseCenter.x, ray.origin.y - baseCenter.y, ray.origin.z - baseCenter.z);

            // Project onto axis
            float aoDotAxis = ao.x * axis.x + ao.y * axis.y + ao.z * axis.z;
            float dDotAxis = ray.direction.x * axis.x + ray.direction.y * axis.y + ray.direction.z * axis.z;

            // Perpendicular components (for infinite cylinder test)
            Vec3 aoPerp(ao.x - axis.x * aoDotAxis, ao.y - axis.y * aoDotAxis, ao.z - axis.z * aoDotAxis);
            Vec3 dPerp(ray.direction.x - axis.x * dDotAxis, ray.direction.y - axis.y * dDotAxis, ray.direction.z - axis.z * dDotAxis);

            // Quadratic coefficients for infinite cylinder
            float a = dPerp.x * dPerp.x + dPerp.y * dPerp.y + dPerp.z * dPerp.z;
            float b = 2.0f * (aoPerp.x * dPerp.x + aoPerp.y * dPerp.y + aoPerp.z * dPerp.z);
            float c = aoPerp.x * aoPerp.x + aoPerp.y * aoPerp.y + aoPerp.z * aoPerp.z - radius * radius;

            float closestT = ray.tMax;
            bool hit = false;

            // Check cylinder body (curved surface)
            float discriminant = b * b - 4.0f * a * c;
            if (discriminant >= 0 && a > 1e-8f) {
                float sqrtD = sqrtf(discriminant);
                float invA = 0.5f / a;
                float t0 = (-b - sqrtD) * invA;
                float t1 = (-b + sqrtD) * invA;

                // Check if intersection is within cylinder height
                for (float t : {t0, t1}) {
                    if (t >= ray.tMin && t < closestT) {
                        float hitY = aoDotAxis + t * dDotAxis;
                        if (hitY >= 0.0f && hitY <= height) {
                            closestT = t;
                            hit = true;
                        }
                    }
                }
            }

            // Check top and bottom caps (disks)
            // Bottom cap at baseCenter
            if (fabsf(dDotAxis) > 1e-8f) {
                float tBottom = -aoDotAxis / dDotAxis;
                if (tBottom >= ray.tMin && tBottom < closestT) {
                    Vec3 hitPt(ao.x + ray.direction.x * tBottom,
                              ao.y + ray.direction.y * tBottom,
                              ao.z + ray.direction.z * tBottom);
                    float hitDotAxis = hitPt.x * axis.x + hitPt.y * axis.y + hitPt.z * axis.z;
                    Vec3 hitPerp(hitPt.x - axis.x * hitDotAxis, hitPt.y - axis.y * hitDotAxis, hitPt.z - axis.z * hitDotAxis);
                    float distSq = hitPerp.x * hitPerp.x + hitPerp.y * hitPerp.y + hitPerp.z * hitPerp.z;
                    if (distSq <= radius * radius) {
                        closestT = tBottom;
                        hit = true;
                    }
                }

                // Top cap
                float tTop = (height - aoDotAxis) / dDotAxis;
                if (tTop >= ray.tMin && tTop < closestT) {
                    Vec3 hitPt(ao.x + ray.direction.x * tTop,
                              ao.y + ray.direction.y * tTop,
                              ao.z + ray.direction.z * tTop);
                    float hitDotAxis = hitPt.x * axis.x + hitPt.y * axis.y + hitPt.z * axis.z;
                    Vec3 hitPerp(hitPt.x - axis.x * hitDotAxis, hitPt.y - axis.y * hitDotAxis, hitPt.z - axis.z * hitDotAxis);
                    float distSq = hitPerp.x * hitPerp.x + hitPerp.y * hitPerp.y + hitPerp.z * hitPerp.z;
                    if (distSq <= radius * radius) {
                        closestT = tTop;
                        hit = true;
                    }
                }
            }

            tNear = closestT;
            tFar = closestT;
            return hit;
        }
    };

    // Wedge primitive (triangular prism - for ramps, stairs, slopes)
    // The wedge is defined by a base rectangle and slopes up along one axis
    struct Wedge {
        Vec3 origin;      // Bottom corner (where the right angle is)
        Vec3 size;        // x = width, y = height (peak), z = depth
        float yawRadians; // Rotation around Y axis
        Vec3 axisX, axisZ; // Computed orientation (axisY is always up)

        Wedge() : size(1, 1, 1), yawRadians(0) {
            axisX = Vec3(1, 0, 0);
            axisZ = Vec3(0, 0, 1);
        }

        Wedge(const Vec3& org, const Vec3& sz, float yaw = 0.0f)
            : origin(org), size(sz), yawRadians(yaw) {
            float c = cosf(yaw), s = sinf(yaw);
            axisX = Vec3(c, 0, s);
            axisZ = Vec3(-s, 0, c);
        }

        AABB GetAABB() const {
            // Compute all 6 vertices of the wedge
            Vec3 vertices[6];
            // Bottom face (4 corners of rectangle)
            vertices[0] = origin;
            vertices[1] = Vec3(origin.x + axisX.x * size.x, origin.y, origin.z + axisX.z * size.x);
            vertices[2] = Vec3(origin.x + axisZ.x * size.z, origin.y, origin.z + axisZ.z * size.z);
            vertices[3] = Vec3(origin.x + axisX.x * size.x + axisZ.x * size.z, origin.y, origin.z + axisX.z * size.x + axisZ.z * size.z);
            // Top edge (2 points - the wedge peak runs along Z)
            vertices[4] = Vec3(origin.x + axisZ.x * size.z, origin.y + size.y, origin.z + axisZ.z * size.z);
            vertices[5] = Vec3(origin.x + axisX.x * size.x + axisZ.x * size.z, origin.y + size.y, origin.z + axisX.z * size.x + axisZ.z * size.z);

            AABB box;
            for (int i = 0; i < 6; i++) {
                box.Expand(vertices[i]);
            }
            return box;
        }

        // Ray-Wedge intersection (test against 5 faces)
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            float closestT = ray.tMax;
            bool hit = false;

            // Transform ray to local space
            Vec3 localOrigin(
                (ray.origin.x - origin.x) * axisX.x + (ray.origin.z - origin.z) * axisX.z,
                ray.origin.y - origin.y,
                (ray.origin.x - origin.x) * axisZ.x + (ray.origin.z - origin.z) * axisZ.z
            );
            Vec3 localDir(
                ray.direction.x * axisX.x + ray.direction.z * axisX.z,
                ray.direction.y,
                ray.direction.x * axisZ.x + ray.direction.z * axisZ.z
            );

            // In local space: X: 0 to size.x, Y: 0 to size.y (at Z=size.z), Z: 0 to size.z
            // The slope goes from Y=0 at Z=0 to Y=size.y at Z=size.z

            // Face 1: Bottom (Y = 0, rect from 0,0 to size.x, size.z)
            if (fabsf(localDir.y) > 1e-8f) {
                float t = -localOrigin.y / localDir.y;
                if (t >= ray.tMin && t < closestT) {
                    float hx = localOrigin.x + localDir.x * t;
                    float hz = localOrigin.z + localDir.z * t;
                    if (hx >= 0 && hx <= size.x && hz >= 0 && hz <= size.z) {
                        closestT = t;
                        hit = true;
                    }
                }
            }

            // Face 2: Back (Z = size.z, rect from 0,0 to size.x, size.y)
            if (fabsf(localDir.z) > 1e-8f) {
                float t = (size.z - localOrigin.z) / localDir.z;
                if (t >= ray.tMin && t < closestT) {
                    float hx = localOrigin.x + localDir.x * t;
                    float hy = localOrigin.y + localDir.y * t;
                    if (hx >= 0 && hx <= size.x && hy >= 0 && hy <= size.y) {
                        closestT = t;
                        hit = true;
                    }
                }
            }

            // Face 3: Left side (X = 0, triangle)
            if (fabsf(localDir.x) > 1e-8f) {
                float t = -localOrigin.x / localDir.x;
                if (t >= ray.tMin && t < closestT) {
                    float hy = localOrigin.y + localDir.y * t;
                    float hz = localOrigin.z + localDir.z * t;
                    // Triangle: Y must be <= (hz / size.z) * size.y
                    if (hz >= 0 && hz <= size.z && hy >= 0) {
                        float maxY = (hz / size.z) * size.y;
                        if (hy <= maxY) {
                            closestT = t;
                            hit = true;
                        }
                    }
                }
            }

            // Face 4: Right side (X = size.x, triangle)
            if (fabsf(localDir.x) > 1e-8f) {
                float t = (size.x - localOrigin.x) / localDir.x;
                if (t >= ray.tMin && t < closestT) {
                    float hy = localOrigin.y + localDir.y * t;
                    float hz = localOrigin.z + localDir.z * t;
                    if (hz >= 0 && hz <= size.z && hy >= 0) {
                        float maxY = (hz / size.z) * size.y;
                        if (hy <= maxY) {
                            closestT = t;
                            hit = true;
                        }
                    }
                }
            }

            // Face 5: Slope face (the ramp surface)
            // Plane equation: Y = (Z / size.z) * size.y, or: size.y * Z - size.z * Y = 0
            // Normal: (0, -size.z, size.y) normalized
            float slopeNormY = -size.z;
            float slopeNormZ = size.y;
            float slopeLen = sqrtf(slopeNormY * slopeNormY + slopeNormZ * slopeNormZ);
            slopeNormY /= slopeLen;
            slopeNormZ /= slopeLen;

            float dDotN = localDir.y * slopeNormY + localDir.z * slopeNormZ;
            if (fabsf(dDotN) > 1e-8f) {
                // Point on plane: (0, 0, 0) works
                float oDotN = localOrigin.y * slopeNormY + localOrigin.z * slopeNormZ;
                float t = -oDotN / dDotN;
                if (t >= ray.tMin && t < closestT) {
                    float hx = localOrigin.x + localDir.x * t;
                    float hz = localOrigin.z + localDir.z * t;
                    if (hx >= 0 && hx <= size.x && hz >= 0 && hz <= size.z) {
                        closestT = t;
                        hit = true;
                    }
                }
            }

            tNear = closestT;
            tFar = closestT;
            return hit;
        }
    };

    // Cone primitive (point at top, circular base)
    struct Cone {
        Vec3 baseCenter;  // Center of the circular base
        Vec3 apex;        // Point at the top
        float radius;     // Radius of the base

        Cone() : apex(0, 1, 0), radius(1.0f) {}
        Cone(const Vec3& base, const Vec3& tip, float r) : baseCenter(base), apex(tip), radius(r) {}

        // Create vertical cone (most common)
        static Cone Vertical(const Vec3& baseCenter, float height, float radius) {
            return Cone(baseCenter, Vec3(baseCenter.x, baseCenter.y + height, baseCenter.z), radius);
        }

        Vec3 GetAxis() const {
            Vec3 ax(apex.x - baseCenter.x, apex.y - baseCenter.y, apex.z - baseCenter.z);
            float len = sqrtf(ax.x * ax.x + ax.y * ax.y + ax.z * ax.z);
            if (len > 1e-6f) {
                return Vec3(ax.x / len, ax.y / len, ax.z / len);
            }
            return Vec3(0, 1, 0);
        }

        float GetHeight() const {
            Vec3 d(apex.x - baseCenter.x, apex.y - baseCenter.y, apex.z - baseCenter.z);
            return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        }

        AABB GetAABB() const {
            Vec3 axis = GetAxis();

            // For vertical cones
            if (fabsf(axis.y) > 0.999f) {
                float minY = fminf(baseCenter.y, apex.y);
                float maxY = fmaxf(baseCenter.y, apex.y);
                return AABB(Vec3(baseCenter.x - radius, minY, baseCenter.z - radius),
                           Vec3(baseCenter.x + radius, maxY, baseCenter.z + radius));
            }

            // General case
            AABB box;
            box.Expand(apex);
            // Add base circle points
            float perpExtX = sqrtf(1.0f - axis.x * axis.x) * radius;
            float perpExtY = sqrtf(1.0f - axis.y * axis.y) * radius;
            float perpExtZ = sqrtf(1.0f - axis.z * axis.z) * radius;
            box.Expand(Vec3(baseCenter.x - perpExtX, baseCenter.y - perpExtY, baseCenter.z - perpExtZ));
            box.Expand(Vec3(baseCenter.x + perpExtX, baseCenter.y + perpExtY, baseCenter.z + perpExtZ));
            return box;
        }

        // Ray-Cone intersection
        // Uses the standard cone equation: ||P - apex||² * cos²(θ) = ((P - apex) · axis)²
        // where θ is the half-angle of the cone
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            Vec3 axis = GetAxis();  // Unit vector from base to apex
            float height = GetHeight();
            if (height < 1e-6f) return false;

            // cos²(θ) where θ is the half-angle
            // tan(θ) = radius / height, so cos²(θ) = height² / (height² + radius²)
            float cosSq = (height * height) / (height * height + radius * radius);

            // Vector from apex to ray origin
            Vec3 co(ray.origin.x - apex.x, ray.origin.y - apex.y, ray.origin.z - apex.z);

            // Dot products
            float dDotV = ray.direction.x * axis.x + ray.direction.y * axis.y + ray.direction.z * axis.z;
            float coDotV = co.x * axis.x + co.y * axis.y + co.z * axis.z;
            float dDotD = ray.direction.x * ray.direction.x + ray.direction.y * ray.direction.y + ray.direction.z * ray.direction.z;
            float coDotCo = co.x * co.x + co.y * co.y + co.z * co.z;
            float dDotCo = ray.direction.x * co.x + ray.direction.y * co.y + ray.direction.z * co.z;

            // Quadratic coefficients for cone surface
            // The equation is: cosSq * ||ray(t) - apex||² = (ray(t) - apex) · axis)²
            // Expanding: cosSq * (d·d*t² + 2*d·co*t + co·co) = (dDotV*t + coDotV)²
            // Rearranging: (cosSq*d·d - dDotV²)*t² + 2*(cosSq*d·co - dDotV*coDotV)*t + (cosSq*co·co - coDotV²) = 0
            float a = cosSq * dDotD - dDotV * dDotV;
            float b = 2.0f * (cosSq * dDotCo - dDotV * coDotV);
            float c = cosSq * coDotCo - coDotV * coDotV;

            float closestT = ray.tMax;
            bool hit = false;

            // Check cone surface
            float discriminant = b * b - 4.0f * a * c;
            if (discriminant >= 0) {
                float sqrtD = sqrtf(discriminant);

                if (fabsf(a) > 1e-8f) {
                    float inv2A = 0.5f / a;
                    float t0 = (-b - sqrtD) * inv2A;
                    float t1 = (-b + sqrtD) * inv2A;

                    for (float t : {t0, t1}) {
                        if (t >= ray.tMin && t < closestT) {
                            // Check if within cone height (from apex towards base)
                            // hitDist is distance along axis from apex
                            float hitDist = coDotV + t * dDotV;
                            // Must be between apex (0) and base (height), but axis points FROM base TO apex
                            // So we need the hit to be on the NEGATIVE side of apex (towards base)
                            if (hitDist <= 0 && hitDist >= -height) {
                                closestT = t;
                                hit = true;
                            }
                        }
                    }
                }
            }

            // Check base cap (disk)
            // The base is at distance -height from apex along axis
            if (fabsf(dDotV) > 1e-8f) {
                float tBase = (-height - coDotV) / dDotV;
                if (tBase >= ray.tMin && tBase < closestT) {
                    // Hit point in world space
                    Vec3 hitWorld(ray.origin.x + ray.direction.x * tBase,
                                 ray.origin.y + ray.direction.y * tBase,
                                 ray.origin.z + ray.direction.z * tBase);
                    // Distance from hit point to base center
                    Vec3 toHit(hitWorld.x - baseCenter.x,
                              hitWorld.y - baseCenter.y,
                              hitWorld.z - baseCenter.z);
                    float distSq = toHit.x * toHit.x + toHit.y * toHit.y + toHit.z * toHit.z;
                    if (distSq <= radius * radius) {
                        closestT = tBase;
                        hit = true;
                    }
                }
            }

            tNear = closestT;
            tFar = closestT;
            return hit;
        }
    };

    // Plane primitive (finite quad for floors, walls, ceilings)
    struct Plane {
        Vec3 origin;      // One corner of the quad
        Vec3 axisU;       // First edge direction (defines width)
        Vec3 axisV;       // Second edge direction (defines height)
        Vec3 normal;      // Precomputed normal (U cross V)
        float width;      // Length along U
        float height;     // Length along V
        bool doubleSided; // Whether to hit from both sides

        Plane() : axisU(1, 0, 0), axisV(0, 1, 0), normal(0, 0, 1), width(1), height(1), doubleSided(true) {}

        // Create plane from origin, two edge vectors
        Plane(const Vec3& org, const Vec3& u, const Vec3& v, bool twoSided = true)
            : origin(org), doubleSided(twoSided) {
            // Normalize and store axes
            width = sqrtf(u.x * u.x + u.y * u.y + u.z * u.z);
            height = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);

            if (width > 1e-6f) {
                axisU = Vec3(u.x / width, u.y / width, u.z / width);
            } else {
                axisU = Vec3(1, 0, 0);
                width = 1;
            }

            if (height > 1e-6f) {
                axisV = Vec3(v.x / height, v.y / height, v.z / height);
            } else {
                axisV = Vec3(0, 1, 0);
                height = 1;
            }

            // Compute normal (U cross V)
            normal = Vec3(
                axisU.y * axisV.z - axisU.z * axisV.y,
                axisU.z * axisV.x - axisU.x * axisV.z,
                axisU.x * axisV.y - axisU.y * axisV.x
            );
        }

        // Create horizontal plane (floor/ceiling)
        static Plane Horizontal(const Vec3& center, float w, float h, float yaw = 0.0f) {
            float c = cosf(yaw), s = sinf(yaw);
            Vec3 u(c * w, 0, s * w);
            Vec3 v(-s * h, 0, c * h);
            Vec3 origin(center.x - u.x * 0.5f - v.x * 0.5f,
                       center.y,
                       center.z - u.z * 0.5f - v.z * 0.5f);
            return Plane(origin, u, v);
        }

        // Create vertical plane (wall)
        static Plane Vertical(const Vec3& bottomLeft, float w, float h, float yaw = 0.0f) {
            float c = cosf(yaw), s = sinf(yaw);
            Vec3 u(c * w, 0, s * w);  // Horizontal edge
            Vec3 v(0, h, 0);          // Vertical edge
            return Plane(bottomLeft, u, v);
        }

        AABB GetAABB() const {
            AABB box;
            // Four corners
            Vec3 corners[4] = {
                origin,
                Vec3(origin.x + axisU.x * width, origin.y + axisU.y * width, origin.z + axisU.z * width),
                Vec3(origin.x + axisV.x * height, origin.y + axisV.y * height, origin.z + axisV.z * height),
                Vec3(origin.x + axisU.x * width + axisV.x * height,
                    origin.y + axisU.y * width + axisV.y * height,
                    origin.z + axisU.z * width + axisV.z * height)
            };
            for (int i = 0; i < 4; i++) {
                box.Expand(corners[i]);
            }
            // Expand slightly to give the plane some thickness for BVH
            float epsilon = 0.01f;
            box.minPt.x -= epsilon; box.minPt.y -= epsilon; box.minPt.z -= epsilon;
            box.maxPt.x += epsilon; box.maxPt.y += epsilon; box.maxPt.z += epsilon;
            return box;
        }

        // Ray-Plane intersection (Moller-Trumbore style)
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            // Check if ray is parallel to plane
            float dDotN = ray.direction.x * normal.x + ray.direction.y * normal.y + ray.direction.z * normal.z;

            if (!doubleSided && dDotN > 0) return false;  // Back-face culling
            if (fabsf(dDotN) < 1e-8f) return false;  // Parallel

            // Distance from ray origin to plane
            Vec3 toOrigin(origin.x - ray.origin.x, origin.y - ray.origin.y, origin.z - ray.origin.z);
            float t = (toOrigin.x * normal.x + toOrigin.y * normal.y + toOrigin.z * normal.z) / dDotN;

            if (t < ray.tMin || t > ray.tMax) return false;

            // Compute hit point in local coordinates
            Vec3 hitPt(ray.origin.x + ray.direction.x * t - origin.x,
                      ray.origin.y + ray.direction.y * t - origin.y,
                      ray.origin.z + ray.direction.z * t - origin.z);

            // Project onto U and V axes
            float u = hitPt.x * axisU.x + hitPt.y * axisU.y + hitPt.z * axisU.z;
            float v = hitPt.x * axisV.x + hitPt.y * axisV.y + hitPt.z * axisV.z;

            // Check bounds
            if (u < 0 || u > width || v < 0 || v > height) return false;

            tNear = t;
            tFar = t;
            return true;
        }
    };

    // Convex hull primitive (UE-compatible convex collision shape)
    // Stores vertices and precomputed face planes for fast ray intersection
    // UE typically uses 16-32 verts per hull, 64 is generous for complex shapes
    static const int MAX_CONVEX_VERTICES = 64;
    static const int MAX_CONVEX_FACES = 64;

    struct ConvexHull {
        Vec3 vertices[MAX_CONVEX_VERTICES];
        int vertexCount;

        // Face planes stored as (normal.x, normal.y, normal.z, distance)
        // Point P is inside if dot(P, normal) <= distance for all faces
        Vec3 faceNormals[MAX_CONVEX_FACES];
        float faceDistances[MAX_CONVEX_FACES];
        int faceCount;

        // Edge connectivity for rendering (pairs of vertex indices)
        uint8_t edges[MAX_CONVEX_FACES * 3][2];
        int edgeCount;

        ConvexHull() : vertexCount(0), faceCount(0), edgeCount(0) {}

        // Build from vertices array - computes faces automatically using gift wrapping
        // For simple cases, you can also use the factory methods below
        void BuildFromVertices(const Vec3* verts, int count) {
            vertexCount = count < MAX_CONVEX_VERTICES ? count : MAX_CONVEX_VERTICES;
            for (int i = 0; i < vertexCount; i++) {
                vertices[i] = verts[i];
            }
            ComputeFacesAndEdges();
        }

        // Factory: Create box (8 vertices, 6 faces)
        static ConvexHull Box(const Vec3& center, const Vec3& halfExtents, float yaw = 0.0f) {
            ConvexHull hull;
            float c = cosf(yaw), s = sinf(yaw);

            // Local axes after rotation
            Vec3 axisX(c, 0, s);
            Vec3 axisZ(-s, 0, c);
            Vec3 axisY(0, 1, 0);

            // 8 corners
            for (int i = 0; i < 8; i++) {
                float sx = (i & 1) ? 1.0f : -1.0f;
                float sy = (i & 2) ? 1.0f : -1.0f;
                float sz = (i & 4) ? 1.0f : -1.0f;
                hull.vertices[i] = Vec3(
                    center.x + axisX.x * halfExtents.x * sx + axisZ.x * halfExtents.z * sz,
                    center.y + halfExtents.y * sy,
                    center.z + axisX.z * halfExtents.x * sx + axisZ.z * halfExtents.z * sz
                );
            }
            hull.vertexCount = 8;

            // 6 face planes (box faces)
            hull.faceNormals[0] = Vec3(axisX.x, 0, axisX.z);   // +X
            hull.faceNormals[1] = Vec3(-axisX.x, 0, -axisX.z); // -X
            hull.faceNormals[2] = Vec3(0, 1, 0);               // +Y
            hull.faceNormals[3] = Vec3(0, -1, 0);              // -Y
            hull.faceNormals[4] = Vec3(axisZ.x, 0, axisZ.z);   // +Z
            hull.faceNormals[5] = Vec3(-axisZ.x, 0, -axisZ.z); // -Z

            hull.faceDistances[0] = center.x * axisX.x + center.z * axisX.z + halfExtents.x;
            hull.faceDistances[1] = -(center.x * axisX.x + center.z * axisX.z) + halfExtents.x;
            hull.faceDistances[2] = center.y + halfExtents.y;
            hull.faceDistances[3] = -center.y + halfExtents.y;
            hull.faceDistances[4] = center.x * axisZ.x + center.z * axisZ.z + halfExtents.z;
            hull.faceDistances[5] = -(center.x * axisZ.x + center.z * axisZ.z) + halfExtents.z;
            hull.faceCount = 6;

            // 12 edges for box
            int edgeList[12][2] = {
                {0,1}, {2,3}, {4,5}, {6,7},  // X-aligned
                {0,2}, {1,3}, {4,6}, {5,7},  // Y-aligned
                {0,4}, {1,5}, {2,6}, {3,7}   // Z-aligned
            };
            for (int i = 0; i < 12; i++) {
                hull.edges[i][0] = edgeList[i][0];
                hull.edges[i][1] = edgeList[i][1];
            }
            hull.edgeCount = 12;

            return hull;
        }

        // Factory: Create pyramid (5 vertices, 5 faces)
        static ConvexHull Pyramid(const Vec3& baseCenter, float baseSize, float height) {
            ConvexHull hull;

            // Base vertices (square)
            float half = baseSize * 0.5f;
            hull.vertices[0] = Vec3(baseCenter.x - half, baseCenter.y, baseCenter.z - half);
            hull.vertices[1] = Vec3(baseCenter.x + half, baseCenter.y, baseCenter.z - half);
            hull.vertices[2] = Vec3(baseCenter.x + half, baseCenter.y, baseCenter.z + half);
            hull.vertices[3] = Vec3(baseCenter.x - half, baseCenter.y, baseCenter.z + half);
            // Apex
            hull.vertices[4] = Vec3(baseCenter.x, baseCenter.y + height, baseCenter.z);
            hull.vertexCount = 5;

            hull.ComputeFacesAndEdges();
            return hull;
        }

        // Factory: Create wedge/ramp shape (6 vertices, 5 faces)
        static ConvexHull Wedge(const Vec3& origin, float width, float height, float depth, float yaw = 0.0f) {
            ConvexHull hull;
            float c = cosf(yaw), s = sinf(yaw);

            // Local X and Z axes
            Vec3 axisX(c, 0, s);
            Vec3 axisZ(-s, 0, c);

            // 6 vertices: bottom quad + top edge (triangular prism)
            // Bottom face
            hull.vertices[0] = Vec3(origin.x, origin.y, origin.z);
            hull.vertices[1] = Vec3(origin.x + axisX.x * width, origin.y, origin.z + axisX.z * width);
            hull.vertices[2] = Vec3(origin.x + axisZ.x * depth, origin.y, origin.z + axisZ.z * depth);
            hull.vertices[3] = Vec3(origin.x + axisX.x * width + axisZ.x * depth, origin.y, origin.z + axisX.z * width + axisZ.z * depth);
            // Top edge (only 2 vertices - at the back)
            hull.vertices[4] = Vec3(origin.x + axisZ.x * depth, origin.y + height, origin.z + axisZ.z * depth);
            hull.vertices[5] = Vec3(origin.x + axisX.x * width + axisZ.x * depth, origin.y + height, origin.z + axisX.z * width + axisZ.z * depth);
            hull.vertexCount = 6;

            hull.ComputeFacesAndEdges();
            return hull;
        }

        // Compute face planes from vertices using simple convex hull algorithm
        void ComputeFacesAndEdges() {
            if (vertexCount < 4) return;

            faceCount = 0;
            edgeCount = 0;

            // Compute centroid
            Vec3 centroid(0, 0, 0);
            for (int i = 0; i < vertexCount; i++) {
                centroid.x += vertices[i].x;
                centroid.y += vertices[i].y;
                centroid.z += vertices[i].z;
            }
            centroid.x /= vertexCount;
            centroid.y /= vertexCount;
            centroid.z /= vertexCount;

            // Find faces by testing all vertex triplets
            // A triplet forms a face if all other vertices are on the same side
            bool usedEdge[MAX_CONVEX_VERTICES][MAX_CONVEX_VERTICES] = {{false}};

            for (int i = 0; i < vertexCount && faceCount < MAX_CONVEX_FACES; i++) {
                for (int j = i + 1; j < vertexCount && faceCount < MAX_CONVEX_FACES; j++) {
                    for (int k = j + 1; k < vertexCount && faceCount < MAX_CONVEX_FACES; k++) {
                        // Compute plane from three vertices
                        Vec3 v0 = vertices[i];
                        Vec3 v1 = vertices[j];
                        Vec3 v2 = vertices[k];

                        Vec3 e1(v1.x - v0.x, v1.y - v0.y, v1.z - v0.z);
                        Vec3 e2(v2.x - v0.x, v2.y - v0.y, v2.z - v0.z);

                        // Normal = e1 x e2
                        Vec3 normal(
                            e1.y * e2.z - e1.z * e2.y,
                            e1.z * e2.x - e1.x * e2.z,
                            e1.x * e2.y - e1.y * e2.x
                        );
                        float len = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
                        if (len < 1e-6f) continue;
                        normal.x /= len; normal.y /= len; normal.z /= len;

                        // Distance from origin
                        float dist = normal.x * v0.x + normal.y * v0.y + normal.z * v0.z;

                        // Check if all other vertices are on the same side (or on the plane)
                        bool allOnSameSide = true;
                        int side = 0;
                        for (int m = 0; m < vertexCount && allOnSameSide; m++) {
                            if (m == i || m == j || m == k) continue;
                            float d = normal.x * vertices[m].x + normal.y * vertices[m].y + normal.z * vertices[m].z - dist;
                            if (fabsf(d) > 1e-4f) {
                                int s = d > 0 ? 1 : -1;
                                if (side == 0) side = s;
                                else if (side != s) allOnSameSide = false;
                            }
                        }

                        if (allOnSameSide) {
                            // Ensure normal points outward (away from centroid)
                            float centroidDist = normal.x * centroid.x + normal.y * centroid.y + normal.z * centroid.z - dist;
                            if (centroidDist > 0) {
                                normal.x = -normal.x; normal.y = -normal.y; normal.z = -normal.z;
                                dist = -dist;
                            }

                            // Check if this face already exists (avoid duplicates)
                            bool duplicate = false;
                            for (int f = 0; f < faceCount; f++) {
                                float dot = faceNormals[f].x * normal.x + faceNormals[f].y * normal.y + faceNormals[f].z * normal.z;
                                if (dot > 0.999f && fabsf(faceDistances[f] - dist) < 0.01f) {
                                    duplicate = true;
                                    break;
                                }
                            }

                            if (!duplicate) {
                                faceNormals[faceCount] = normal;
                                faceDistances[faceCount] = dist;
                                faceCount++;

                                // Add edges for this face
                                int faceVerts[3] = {i, j, k};
                                for (int e = 0; e < 3; e++) {
                                    int a = faceVerts[e];
                                    int b = faceVerts[(e + 1) % 3];
                                    if (a > b) { int t = a; a = b; b = t; }
                                    if (!usedEdge[a][b] && edgeCount < MAX_CONVEX_FACES * 3) {
                                        usedEdge[a][b] = true;
                                        edges[edgeCount][0] = (uint8_t)a;
                                        edges[edgeCount][1] = (uint8_t)b;
                                        edgeCount++;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        AABB GetAABB() const {
            AABB box;
            for (int i = 0; i < vertexCount; i++) {
                box.Expand(vertices[i]);
            }
            return box;
        }

        // Ray-ConvexHull intersection using slab method
        // For each face plane, compute ray entry/exit and track furthest entry, nearest exit
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            if (faceCount == 0) return false;

            float tEnter = ray.tMin;
            float tExit = ray.tMax;

            for (int i = 0; i < faceCount; i++) {
                const Vec3& n = faceNormals[i];
                float d = faceDistances[i];

                // Plane equation: dot(P, n) = d
                // Ray: P = origin + t * direction
                // dot(origin + t * dir, n) = d
                // dot(origin, n) + t * dot(dir, n) = d
                // t = (d - dot(origin, n)) / dot(dir, n)

                float denom = n.x * ray.direction.x + n.y * ray.direction.y + n.z * ray.direction.z;
                float numer = d - (n.x * ray.origin.x + n.y * ray.origin.y + n.z * ray.origin.z);

                if (fabsf(denom) < 1e-8f) {
                    // Ray parallel to plane
                    if (numer < 0) {
                        // Ray origin is outside this plane, no intersection
                        return false;
                    }
                    // Ray origin is inside or on plane, continue
                } else {
                    float t = numer / denom;
                    if (denom < 0) {
                        // Entering half-space (front face)
                        if (t > tEnter) tEnter = t;
                    } else {
                        // Exiting half-space (back face)
                        if (t < tExit) tExit = t;
                    }

                    if (tEnter > tExit) return false;
                }
            }

            if (tEnter > ray.tMax || tExit < ray.tMin) return false;

            tNear = tEnter;
            tFar = tExit;
            return true;
        }
    };

    // ============================================================================
    // LEVEL PRIMITIVE - Unified container for all primitive types
    // ============================================================================

    struct LevelPrimitive {
        PrimitiveType type;
        AABB bounds;  // Cached AABB for BVH

        union {
            struct { Vec3 aabbMin, aabbMax; } aabb;
            struct { Vec3 center; float radius; } sphere;
            struct {
                Vec3 center, halfExtents;
                Vec3 axisX, axisY, axisZ;
            } obb;
            struct { Vec3 pointA, pointB; float radius; } capsule;
            struct { Vec3 baseCenter, axis; float height, radius; } cylinder;
            struct { Vec3 origin, size, axisX, axisZ; float yawRadians; } wedge;
            struct { Vec3 baseCenter, apex; float radius; } cone;
            struct { Vec3 origin, axisU, axisV, normal; float width, height; bool doubleSided; } plane;
            struct { int hullIndex; } convexHull;  // Index into LevelGeometry's convex hull array
        };

        // Debug visualization color (optional)
        MinimalD3D11::Color debugColor;
        bool debugEnabled;

        LevelPrimitive() : type(PrimitiveType::AABB), debugColor(255, 0, 0, 100), debugEnabled(true) {
            memset(&aabb, 0, sizeof(aabb));
        }

        // Ray intersection dispatcher
        bool Intersect(const Ray& ray, float& tNear, float& tFar) const {
            // Skip disabled primitives - they shouldn't block rays
            if (!debugEnabled) return false;

            switch (type) {
                case PrimitiveType::AABB: {
                    AABB box(aabb.aabbMin, aabb.aabbMax);
                    return box.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::Sphere: {
                    Sphere sph(sphere.center, sphere.radius);
                    return sph.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::OBB: {
                    OBB obbPrim;
                    obbPrim.center = obb.center;
                    obbPrim.halfExtents = obb.halfExtents;
                    obbPrim.axisX = obb.axisX;
                    obbPrim.axisY = obb.axisY;
                    obbPrim.axisZ = obb.axisZ;
                    return obbPrim.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::Capsule: {
                    Capsule cap(capsule.pointA, capsule.pointB, capsule.radius);
                    return cap.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::Cylinder: {
                    Cylinder cyl(cylinder.baseCenter, cylinder.height, cylinder.radius, cylinder.axis);
                    return cyl.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::Wedge: {
                    Wedge w(wedge.origin, wedge.size, wedge.yawRadians);
                    return w.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::Cone: {
                    Cone c(cone.baseCenter, cone.apex, cone.radius);
                    return c.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::Plane: {
                    Plane p;
                    p.origin = plane.origin;
                    p.axisU = plane.axisU;
                    p.axisV = plane.axisV;
                    p.normal = plane.normal;
                    p.width = plane.width;
                    p.height = plane.height;
                    p.doubleSided = plane.doubleSided;
                    return p.Intersect(ray, tNear, tFar);
                }
                case PrimitiveType::ConvexHull:
                    // ConvexHull intersection handled externally via IntersectConvexHull()
                    // because hull data is stored in LevelGeometry
                    return false;
            }
            return false;
        }

        // Special intersection for convex hull (needs external hull data)
        bool IntersectConvexHull(const Ray& ray, float& tNear, float& tFar, const ConvexHull& hull) const {
            if (!debugEnabled) return false;
            return hull.Intersect(ray, tNear, tFar);
        }
    };

    // ============================================================================
    // BVH NODE
    // ============================================================================

    struct BVHNode {
        AABB bounds;
        int leftChild;      // Index of left child (-1 if leaf)
        int rightChild;     // Index of right child (-1 if leaf)
        int firstPrimitive; // First primitive index (if leaf)
        int primitiveCount; // Number of primitives (if leaf, 0 otherwise)

        bool IsLeaf() const { return primitiveCount > 0; }
    };

    // ============================================================================
    // LEVEL GEOMETRY - Main container with BVH acceleration
    // ============================================================================

    // Convex hulls are larger structs (~3KB each), so we store fewer than primitives
    // 2048 hulls * 3KB = ~6MB - reasonable for BR with many decomposed meshes
    static const int MAX_CONVEX_HULLS = 2048;

    class LevelGeometry {
    private:
        LevelPrimitive m_primitives[MAX_LEVEL_PRIMITIVES];
        int m_primitiveCount;

        // Convex hull storage (separate due to large size)
        ConvexHull m_convexHulls[MAX_CONVEX_HULLS];
        int m_convexHullCount;

        // BVH structure
        BVHNode m_bvhNodes[MAX_BVH_NODES];
        int m_bvhNodeCount;
        int m_bvhRoot;

        // Primitive indices for BVH (reordered during build)
        int m_primitiveIndices[MAX_LEVEL_PRIMITIVES];

        // Build state
        bool m_built;

        // Statistics
        mutable int m_rayTests;
        mutable int m_primitiveTests;
        mutable int m_nodeTests;

    public:
        LevelGeometry() : m_primitiveCount(0), m_convexHullCount(0), m_bvhNodeCount(0), m_bvhRoot(-1), m_built(false),
                          m_rayTests(0), m_primitiveTests(0), m_nodeTests(0) {}

        // Get convex hull by index (for rendering)
        const ConvexHull* GetConvexHull(int index) const {
            if (index < 0 || index >= m_convexHullCount) return nullptr;
            return &m_convexHulls[index];
        }

        // ====================================================================
        // PRIMITIVE ADDITION
        // ====================================================================

        // Add AABB (Axis-Aligned Bounding Box)
        int AddAABB(const Vec3& min, const Vec3& max,
                    const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 100, 100, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::AABB;
            prim.aabb.aabbMin = min;
            prim.aabb.aabbMax = max;
            prim.bounds = AABB(min, max);
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add Sphere
        int AddSphere(const Vec3& center, float radius,
                      const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(100, 100, 255, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::Sphere;
            prim.sphere.center = center;
            prim.sphere.radius = radius;
            prim.bounds = Sphere(center, radius).GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add OBB (Oriented Bounding Box) with yaw rotation
        int AddOBB(const Vec3& center, const Vec3& halfExtents, float yawRadians,
                   const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(100, 255, 100, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            OBB obb = OBB::FromYawRotation(center, halfExtents, yawRadians);

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::OBB;
            prim.obb.center = center;
            prim.obb.halfExtents = halfExtents;
            prim.obb.axisX = obb.axisX;
            prim.obb.axisY = obb.axisY;
            prim.obb.axisZ = obb.axisZ;
            prim.bounds = obb.GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add OBB with full rotation
        int AddOBBRotated(const Vec3& center, const Vec3& halfExtents,
                          const Vec3& axisX, const Vec3& axisY, const Vec3& axisZ,
                          const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(100, 255, 100, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::OBB;
            prim.obb.center = center;
            prim.obb.halfExtents = halfExtents;
            prim.obb.axisX = axisX;
            prim.obb.axisY = axisY;
            prim.obb.axisZ = axisZ;
            prim.bounds = OBB::FromRotation(center, halfExtents, axisX, axisY, axisZ).GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add Capsule (cylinder with hemispherical ends)
        int AddCapsule(const Vec3& pointA, const Vec3& pointB, float radius,
                       const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 255, 100, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::Capsule;
            prim.capsule.pointA = pointA;
            prim.capsule.pointB = pointB;
            prim.capsule.radius = radius;
            prim.bounds = Capsule(pointA, pointB, radius).GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add Cylinder (flat-topped, no hemispherical caps)
        int AddCylinder(const Vec3& baseCenter, float height, float radius,
                        const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 0, 80)) {
            return AddCylinderOriented(baseCenter, height, radius, Vec3(0, 1, 0), debugColor);
        }

        // Add Cylinder with custom axis orientation
        int AddCylinderOriented(const Vec3& baseCenter, float height, float radius, const Vec3& axis,
                                const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 0, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            Cylinder cyl(baseCenter, height, radius, axis);

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::Cylinder;
            prim.cylinder.baseCenter = baseCenter;
            prim.cylinder.axis = cyl.axis;
            prim.cylinder.height = height;
            prim.cylinder.radius = radius;
            prim.bounds = cyl.GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add Wedge (triangular prism / ramp)
        // origin: bottom corner where right angle is
        // size: x=width, y=height at peak, z=depth (ramp length)
        // yawRadians: rotation around Y axis
        int AddWedge(const Vec3& origin, const Vec3& size, float yawRadians = 0.0f,
                     const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(128, 255, 128, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            Wedge w(origin, size, yawRadians);

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::Wedge;
            prim.wedge.origin = origin;
            prim.wedge.size = size;
            prim.wedge.yawRadians = yawRadians;
            prim.wedge.axisX = w.axisX;
            prim.wedge.axisZ = w.axisZ;
            prim.bounds = w.GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add Cone (circular base, point at apex)
        int AddCone(const Vec3& baseCenter, float height, float radius,
                    const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 100, 255, 80)) {
            Vec3 apex(baseCenter.x, baseCenter.y + height, baseCenter.z);
            return AddConeApex(baseCenter, apex, radius, debugColor);
        }

        // Add Cone with explicit apex position
        int AddConeApex(const Vec3& baseCenter, const Vec3& apex, float radius,
                        const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 100, 255, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            Cone c(baseCenter, apex, radius);

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::Cone;
            prim.cone.baseCenter = baseCenter;
            prim.cone.apex = apex;
            prim.cone.radius = radius;
            prim.bounds = c.GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add Plane (finite quad)
        // origin: one corner of the quad
        // u: first edge vector (defines width and direction)
        // v: second edge vector (defines height and direction)
        int AddPlane(const Vec3& origin, const Vec3& u, const Vec3& v, bool doubleSided = true,
                     const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(100, 200, 255, 60)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;

            Plane p(origin, u, v, doubleSided);

            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::Plane;
            prim.plane.origin = p.origin;
            prim.plane.axisU = p.axisU;
            prim.plane.axisV = p.axisV;
            prim.plane.normal = p.normal;
            prim.plane.width = p.width;
            prim.plane.height = p.height;
            prim.plane.doubleSided = doubleSided;
            prim.bounds = p.GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add horizontal plane (floor/ceiling)
        int AddFloor(const Vec3& center, float width, float depth, float yaw = 0.0f,
                     const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(100, 200, 255, 60)) {
            Plane p = Plane::Horizontal(center, width, depth, yaw);
            Vec3 u(p.axisU.x * p.width, p.axisU.y * p.width, p.axisU.z * p.width);
            Vec3 v(p.axisV.x * p.height, p.axisV.y * p.height, p.axisV.z * p.height);
            return AddPlane(p.origin, u, v, true, debugColor);
        }

        // Add vertical plane (wall)
        int AddWall(const Vec3& bottomLeft, float width, float height, float yaw = 0.0f,
                    const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(100, 200, 255, 60)) {
            Plane p = Plane::Vertical(bottomLeft, width, height, yaw);
            Vec3 u(p.axisU.x * p.width, p.axisU.y * p.width, p.axisU.z * p.width);
            Vec3 v(p.axisV.x * p.height, p.axisV.y * p.height, p.axisV.z * p.height);
            return AddPlane(p.origin, u, v, true, debugColor);
        }

        // Add ConvexHull from pre-built hull
        int AddConvexHull(const ConvexHull& hull,
                          const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 255, 80)) {
            if (m_primitiveCount >= MAX_LEVEL_PRIMITIVES) return -1;
            if (m_convexHullCount >= MAX_CONVEX_HULLS) return -1;

            // Store the hull
            int hullIndex = m_convexHullCount++;
            m_convexHulls[hullIndex] = hull;

            // Create primitive reference
            LevelPrimitive& prim = m_primitives[m_primitiveCount];
            prim.type = PrimitiveType::ConvexHull;
            prim.convexHull.hullIndex = hullIndex;
            prim.bounds = hull.GetAABB();
            prim.debugColor = debugColor;
            prim.debugEnabled = true;
            m_built = false;
            return m_primitiveCount++;
        }

        // Add ConvexHull box (rotated box as convex hull)
        int AddConvexBox(const Vec3& center, const Vec3& halfExtents, float yaw = 0.0f,
                         const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 255, 80)) {
            ConvexHull hull = ConvexHull::Box(center, halfExtents, yaw);
            return AddConvexHull(hull, debugColor);
        }

        // Add ConvexHull pyramid
        int AddConvexPyramid(const Vec3& baseCenter, float baseSize, float height,
                             const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 255, 80)) {
            ConvexHull hull = ConvexHull::Pyramid(baseCenter, baseSize, height);
            return AddConvexHull(hull, debugColor);
        }

        // Add ConvexHull wedge/ramp
        int AddConvexWedge(const Vec3& origin, float width, float height, float depth, float yaw = 0.0f,
                           const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 255, 80)) {
            ConvexHull hull = ConvexHull::Wedge(origin, width, height, depth, yaw);
            return AddConvexHull(hull, debugColor);
        }

        // Add ConvexHull from raw vertices (auto-computes faces)
        int AddConvexHullFromVertices(const Vec3* vertices, int vertexCount,
                                      const MinimalD3D11::Color& debugColor = MinimalD3D11::Color(255, 128, 255, 80)) {
            ConvexHull hull;
            hull.BuildFromVertices(vertices, vertexCount);
            return AddConvexHull(hull, debugColor);
        }

        // Clear all primitives
        void Clear() {
            m_primitiveCount = 0;
            m_convexHullCount = 0;
            m_bvhNodeCount = 0;
            m_bvhRoot = -1;
            m_built = false;
        }

        // Get primitive count
        int GetPrimitiveCount() const { return m_primitiveCount; }

        // Get primitive by index
        const LevelPrimitive* GetPrimitive(int index) const {
            if (index < 0 || index >= m_primitiveCount) return nullptr;
            return &m_primitives[index];
        }

        // Modify primitive debug settings
        void SetPrimitiveDebug(int index, bool enabled, const MinimalD3D11::Color& color) {
            if (index >= 0 && index < m_primitiveCount) {
                m_primitives[index].debugEnabled = enabled;
                m_primitives[index].debugColor = color;
            }
        }

        // ====================================================================
        // BVH BUILDING - SAH (Surface Area Heuristic) based
        // ====================================================================

        void Build() {
            if (m_primitiveCount == 0) {
                m_built = true;
                m_bvhRoot = -1;
                return;
            }

            // Initialize primitive indices
            for (int i = 0; i < m_primitiveCount; i++) {
                m_primitiveIndices[i] = i;
            }

            m_bvhNodeCount = 0;
            m_bvhRoot = BuildBVHRecursive(0, m_primitiveCount);
            m_built = true;
        }

    private:
        int BuildBVHRecursive(int start, int end) {
            if (m_bvhNodeCount >= MAX_BVH_NODES) return -1;

            int nodeIndex = m_bvhNodeCount++;
            BVHNode& node = m_bvhNodes[nodeIndex];
            node.leftChild = -1;
            node.rightChild = -1;

            // Compute bounds for all primitives in range
            node.bounds = AABB();
            for (int i = start; i < end; i++) {
                node.bounds.Expand(m_primitives[m_primitiveIndices[i]].bounds);
            }

            int count = end - start;

            // Create leaf if few primitives
            if (count <= BVH_LEAF_SIZE) {
                node.firstPrimitive = start;
                node.primitiveCount = count;
                return nodeIndex;
            }

            // Find best split using SAH
            int bestAxis = 0;
            int bestSplit = start + count / 2;
            float bestCost = 1e30f;

            // Compute centroids for binning
            AABB centroidBounds;
            for (int i = start; i < end; i++) {
                centroidBounds.Expand(m_primitives[m_primitiveIndices[i]].bounds.Center());
            }

            Vec3 extent = centroidBounds.Extent();

            // Try each axis
            for (int axis = 0; axis < 3; axis++) {
                float axisExtent = (axis == 0) ? extent.x : ((axis == 1) ? extent.y : extent.z);
                if (axisExtent < 1e-4f) continue;

                // Sort primitives along axis
                const int sortAxis = axis;
                std::sort(m_primitiveIndices + start, m_primitiveIndices + end,
                    [this, sortAxis](int a, int b) {
                        Vec3 ca = m_primitives[a].bounds.Center();
                        Vec3 cb = m_primitives[b].bounds.Center();
                        float va = (sortAxis == 0) ? ca.x : ((sortAxis == 1) ? ca.y : ca.z);
                        float vb = (sortAxis == 0) ? cb.x : ((sortAxis == 1) ? cb.y : cb.z);
                        return va < vb;
                    });

                // Evaluate SAH cost at each potential split
                // Precompute left-to-right and right-to-left bounds
                AABB leftBounds[BVH_LEAF_SIZE * 2 + 1];
                AABB rightBounds[BVH_LEAF_SIZE * 2 + 1];

                // For efficiency, only check a limited number of splits
                int numChecks = (std::min)(count - 1, 16);

                for (int s = 1; s <= numChecks; s++) {
                    int splitIdx = start + (count * s) / (numChecks + 1);
                    if (splitIdx <= start || splitIdx >= end) continue;

                    // Compute left and right bounds
                    AABB leftB, rightB;
                    for (int i = start; i < splitIdx; i++) {
                        leftB.Expand(m_primitives[m_primitiveIndices[i]].bounds);
                    }
                    for (int i = splitIdx; i < end; i++) {
                        rightB.Expand(m_primitives[m_primitiveIndices[i]].bounds);
                    }

                    // SAH cost
                    int leftCount = splitIdx - start;
                    int rightCount = end - splitIdx;
                    float cost = 0.125f + // Traversal cost
                                (leftCount * leftB.SurfaceArea() + rightCount * rightB.SurfaceArea()) /
                                node.bounds.SurfaceArea();

                    if (cost < bestCost) {
                        bestCost = cost;
                        bestAxis = axis;
                        bestSplit = splitIdx;
                    }
                }
            }

            // Re-sort by best axis if needed
            if (bestAxis != 2) {  // 2 was the last axis sorted
                const int sortAxis = bestAxis;
                std::sort(m_primitiveIndices + start, m_primitiveIndices + end,
                    [this, sortAxis](int a, int b) {
                        Vec3 ca = m_primitives[a].bounds.Center();
                        Vec3 cb = m_primitives[b].bounds.Center();
                        float va = (sortAxis == 0) ? ca.x : ((sortAxis == 1) ? ca.y : ca.z);
                        float vb = (sortAxis == 0) ? cb.x : ((sortAxis == 1) ? cb.y : cb.z);
                        return va < vb;
                    });
            }

            // If no good split found, create leaf
            float leafCost = (float)count;
            if (bestCost >= leafCost) {
                node.firstPrimitive = start;
                node.primitiveCount = count;
                return nodeIndex;
            }

            // Create interior node
            node.primitiveCount = 0;
            node.leftChild = BuildBVHRecursive(start, bestSplit);
            node.rightChild = BuildBVHRecursive(bestSplit, end);

            return nodeIndex;
        }

    public:
        // ====================================================================
        // VISIBILITY CHECKING - Main API
        // ====================================================================

        // Check if there's a clear line of sight between two 3D points
        // Returns true if NO geometry blocks the path (target is visible)
        // Returns false if geometry blocks the path (target is occluded)
        bool IsVisible(const Vec3& from, const Vec3& to) const {
            if (!m_built || m_bvhRoot < 0) return true;  // No geometry = always visible

            // Create ray from 'from' to 'to'
            Vec3 dir(to.x - from.x, to.y - from.y, to.z - from.z);
            float dist = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);

            if (dist < 1e-6f) return true;  // Same point

            // Normalize direction
            float invDist = 1.0f / dist;
            dir.x *= invDist;
            dir.y *= invDist;
            dir.z *= invDist;

            Ray ray(from, dir, dist);

            m_rayTests++;
            return !TraceRayBVH(ray);  // Visible if ray does NOT hit anything
        }

        // Check visibility with a small offset from surfaces (to avoid self-intersection)
        bool IsVisibleWithOffset(const Vec3& from, const Vec3& to, float offset = 0.01f) const {
            Vec3 dir(to.x - from.x, to.y - from.y, to.z - from.z);
            float dist = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (dist < 1e-6f) return true;

            float invDist = 1.0f / dist;
            dir.x *= invDist;
            dir.y *= invDist;
            dir.z *= invDist;

            Vec3 offsetFrom(from.x + dir.x * offset, from.y + dir.y * offset, from.z + dir.z * offset);
            Vec3 offsetTo(to.x - dir.x * offset, to.y - dir.y * offset, to.z - dir.z * offset);

            return IsVisible(offsetFrom, offsetTo);
        }

        // Raycast - returns true if hit, writes hit distance to tHit
        bool Raycast(const Vec3& origin, const Vec3& direction, float maxDistance, float& tHit) const {
            if (!m_built || m_bvhRoot < 0) {
                tHit = maxDistance;
                return false;
            }

            Ray ray(origin, direction, maxDistance);
            m_rayTests++;

            float closestT = maxDistance;
            bool hit = TraceRayBVHClosest(ray, closestT);
            tHit = closestT;
            return hit;
        }

        // Raycast from point A to point B - returns hit info
        // If hit, hitPoint contains the 3D collision location
        bool RaycastTo(const Vec3& from, const Vec3& to, Vec3& hitPoint, float& hitDistance) const {
            Vec3 dir(to.x - from.x, to.y - from.y, to.z - from.z);
            float dist = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (dist < 1e-6f) {
                hitDistance = 0;
                hitPoint = from;
                return false;
            }

            float invDist = 1.0f / dist;
            dir.x *= invDist;
            dir.y *= invDist;
            dir.z *= invDist;

            float tHit;
            bool hit = Raycast(from, dir, dist, tHit);
            if (hit) {
                hitPoint = Vec3(from.x + dir.x * tHit, from.y + dir.y * tHit, from.z + dir.z * tHit);
                hitDistance = tHit;
            } else {
                hitPoint = to;
                hitDistance = dist;
            }
            return hit;
        }

        // ====================================================================
        // STATISTICS
        // ====================================================================

        void ResetStats() const {
            m_rayTests = 0;
            m_primitiveTests = 0;
            m_nodeTests = 0;
        }

        int GetRayTestCount() const { return m_rayTests; }
        int GetPrimitiveTestCount() const { return m_primitiveTests; }
        int GetNodeTestCount() const { return m_nodeTests; }

    private:
        // BVH traversal - returns true if ANY hit (for occlusion query)
        bool TraceRayBVH(const Ray& ray) const {
            // Stack-based traversal (no recursion for performance)
            int stack[64];
            int stackPtr = 0;
            stack[stackPtr++] = m_bvhRoot;

            while (stackPtr > 0) {
                int nodeIdx = stack[--stackPtr];
                const BVHNode& node = m_bvhNodes[nodeIdx];

                m_nodeTests++;

                // Test ray against node bounds
                float tNear, tFar;
                if (!node.bounds.Intersect(ray, tNear, tFar)) continue;

                if (node.IsLeaf()) {
                    // Test all primitives in leaf
                    for (int i = 0; i < node.primitiveCount; i++) {
                        m_primitiveTests++;
                        int primIdx = m_primitiveIndices[node.firstPrimitive + i];
                        const LevelPrimitive& prim = m_primitives[primIdx];
                        float primTNear, primTFar;

                        bool hit = false;
                        if (prim.type == PrimitiveType::ConvexHull) {
                            // Special handling for convex hull
                            hit = prim.IntersectConvexHull(ray, primTNear, primTFar, m_convexHulls[prim.convexHull.hullIndex]);
                        } else {
                            hit = prim.Intersect(ray, primTNear, primTFar);
                        }

                        if (hit && primTNear <= ray.tMax && primTFar >= ray.tMin) {
                            return true;  // Early exit - any hit is enough
                        }
                    }
                } else {
                    // Push children (closer first for better early exit)
                    if (node.leftChild >= 0) stack[stackPtr++] = node.leftChild;
                    if (node.rightChild >= 0) stack[stackPtr++] = node.rightChild;
                }
            }

            return false;
        }

        // BVH traversal - returns closest hit distance
        bool TraceRayBVHClosest(const Ray& ray, float& closestT) const {
            int stack[64];
            int stackPtr = 0;
            stack[stackPtr++] = m_bvhRoot;
            bool anyHit = false;

            while (stackPtr > 0) {
                int nodeIdx = stack[--stackPtr];
                const BVHNode& node = m_bvhNodes[nodeIdx];

                m_nodeTests++;

                float tNear, tFar;
                if (!node.bounds.Intersect(ray, tNear, tFar)) continue;
                if (tNear > closestT) continue;  // Node is farther than current closest

                if (node.IsLeaf()) {
                    for (int i = 0; i < node.primitiveCount; i++) {
                        m_primitiveTests++;
                        int primIdx = m_primitiveIndices[node.firstPrimitive + i];
                        const LevelPrimitive& prim = m_primitives[primIdx];
                        float primTNear, primTFar;

                        bool hit = false;
                        if (prim.type == PrimitiveType::ConvexHull) {
                            // Special handling for convex hull
                            hit = prim.IntersectConvexHull(ray, primTNear, primTFar, m_convexHulls[prim.convexHull.hullIndex]);
                        } else {
                            hit = prim.Intersect(ray, primTNear, primTFar);
                        }

                        if (hit && primTNear < closestT && primTNear >= ray.tMin) {
                            closestT = primTNear;
                            anyHit = true;
                        }
                    }
                } else {
                    // Push children
                    if (node.leftChild >= 0) stack[stackPtr++] = node.leftChild;
                    if (node.rightChild >= 0) stack[stackPtr++] = node.rightChild;
                }
            }

            return anyHit;
        }

    };

    // ============================================================================
    // ESPContext::CheckPointVisible - Defined after LevelGeometry
    // ============================================================================

    inline bool ESPContext::CheckPointVisible(const Vec3& worldPos) const {
        if (!m_levelGeometry) return true;
        return m_levelGeometry->IsVisible(m_cameraPos, worldPos);
    }

    // ============================================================================
    // LEVEL GEOMETRY RENDERER - Standalone rendering helper
    // ============================================================================
    //
    // Renders level geometry for visualization. Call this after BeginFrame()
    // and before EndFrame() in your render loop.
    //

    class LevelGeometryRenderer {
    public:
        // Render all primitives in the level geometry
        static void RenderLevel(MinimalD3D11::Context* draw, const LevelGeometry& level,
                               W2SFunc w2sFunc, void* w2sUserData, float lineThickness = 1.5f) {
            if (!draw || !w2sFunc) return;

            for (int i = 0; i < level.GetPrimitiveCount(); i++) {
                const LevelPrimitive* prim = level.GetPrimitive(i);
                if (!prim || !prim->debugEnabled) continue;

                switch (prim->type) {
                    case PrimitiveType::AABB:
                        RenderAABB(draw, w2sFunc, w2sUserData,
                                  prim->aabb.aabbMin, prim->aabb.aabbMax,
                                  prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::Sphere:
                        RenderSphere(draw, w2sFunc, w2sUserData,
                                    prim->sphere.center, prim->sphere.radius,
                                    prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::OBB:
                        RenderOBB(draw, w2sFunc, w2sUserData,
                                 prim->obb.center, prim->obb.halfExtents,
                                 prim->obb.axisX, prim->obb.axisY, prim->obb.axisZ,
                                 prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::Capsule:
                        RenderCapsule(draw, w2sFunc, w2sUserData,
                                     prim->capsule.pointA, prim->capsule.pointB,
                                     prim->capsule.radius, prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::Cylinder:
                        RenderCylinder(draw, w2sFunc, w2sUserData,
                                      prim->cylinder.baseCenter, prim->cylinder.axis,
                                      prim->cylinder.height, prim->cylinder.radius,
                                      prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::Wedge:
                        RenderWedge(draw, w2sFunc, w2sUserData,
                                   prim->wedge.origin, prim->wedge.size,
                                   prim->wedge.axisX, prim->wedge.axisZ,
                                   prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::Cone:
                        RenderCone(draw, w2sFunc, w2sUserData,
                                  prim->cone.baseCenter, prim->cone.apex,
                                  prim->cone.radius, prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::Plane:
                        RenderPlane(draw, w2sFunc, w2sUserData,
                                   prim->plane.origin, prim->plane.axisU, prim->plane.axisV,
                                   prim->plane.width, prim->plane.height,
                                   prim->debugColor, lineThickness);
                        break;
                    case PrimitiveType::ConvexHull:
                        {
                            const ConvexHull* hull = level.GetConvexHull(prim->convexHull.hullIndex);
                            if (hull) {
                                RenderConvexHull(draw, w2sFunc, w2sUserData, *hull,
                                                prim->debugColor, lineThickness);
                            }
                        }
                        break;
                }
            }
        }

        // Render a visibility ray (green = visible, red = blocked)
        // Draws a segmented line from 'from' to 'to' with proper handling of off-screen points
        static void RenderVisibilityRay(MinimalD3D11::Context* draw,
                                       W2SFunc w2sFunc, void* w2sUserData,
                                       const Vec3& from, const Vec3& to,
                                       bool isVisible, float thickness = 2.0f) {
            if (!draw || !w2sFunc) return;

            MinimalD3D11::Color color = isVisible ?
                MinimalD3D11::Color(0, 255, 0, 220) :
                MinimalD3D11::Color(255, 50, 50, 220);

            MinimalD3D11::Color endColor = isVisible ?
                MinimalD3D11::Color(100, 255, 100, 255) :
                MinimalD3D11::Color(255, 100, 100, 255);

            // Sample multiple points along the ray for better rendering when camera moves
            const int numSegments = 16;
            Vec2 screenPoints[numSegments + 1];
            bool visible[numSegments + 1];

            for (int i = 0; i <= numSegments; i++) {
                float t = (float)i / (float)numSegments;
                Vec3 worldPt(
                    from.x + (to.x - from.x) * t,
                    from.y + (to.y - from.y) * t,
                    from.z + (to.z - from.z) * t
                );
                visible[i] = w2sFunc(worldPt, screenPoints[i], w2sUserData);
            }

            // Draw line segments between consecutive visible points
            for (int i = 0; i < numSegments; i++) {
                if (visible[i] && visible[i + 1]) {
                    draw->DrawLine(screenPoints[i].x, screenPoints[i].y,
                                  screenPoints[i + 1].x, screenPoints[i + 1].y,
                                  thickness, color);
                }
            }

            // Draw start point (white circle - camera/origin)
            if (visible[0]) {
                draw->DrawCircle(screenPoints[0].x, screenPoints[0].y, 6.0f,
                               MinimalD3D11::Color(255, 255, 255, 255));
                draw->DrawCircleOutline(screenPoints[0].x, screenPoints[0].y, 6.0f, 1.5f,
                               MinimalD3D11::Color(0, 0, 0, 255));
            }

            // Draw end point (colored circle - target)
            if (visible[numSegments]) {
                draw->DrawCircle(screenPoints[numSegments].x, screenPoints[numSegments].y, 8.0f, endColor);
                draw->DrawCircleOutline(screenPoints[numSegments].x, screenPoints[numSegments].y, 8.0f, 2.0f,
                               MinimalD3D11::Color(0, 0, 0, 255));

                // Draw X if blocked
                if (!isVisible) {
                    float x = screenPoints[numSegments].x;
                    float y = screenPoints[numSegments].y;
                    MinimalD3D11::Color xColor(255, 255, 255, 255);
                    draw->DrawLine(x - 5, y - 5, x + 5, y + 5, 2.0f, xColor);
                    draw->DrawLine(x - 5, y + 5, x + 5, y - 5, 2.0f, xColor);
                }
            }
        }

        // Render a visibility ray WITH collision point visualization
        // Shows where the ray hits geometry (yellow/orange impact marker)
        static void RenderVisibilityRayWithHit(MinimalD3D11::Context* draw,
                                              W2SFunc w2sFunc, void* w2sUserData,
                                              const Vec3& from, const Vec3& to,
                                              bool isVisible, const Vec3& hitPoint,
                                              float thickness = 2.0f) {
            if (!draw || !w2sFunc) return;

            MinimalD3D11::Color visibleColor(0, 255, 0, 220);
            MinimalD3D11::Color blockedColor(255, 50, 50, 220);
            MinimalD3D11::Color hitMarkerColor(255, 200, 0, 255);  // Yellow/orange for hit point

            // If blocked, draw line from start to hit point (red), then dashed to target
            if (!isVisible) {
                // Draw solid red line from start to collision point
                const int numSegments = 12;
                Vec2 screenPoints[numSegments + 1];
                bool visible[numSegments + 1];

                for (int i = 0; i <= numSegments; i++) {
                    float t = (float)i / (float)numSegments;
                    Vec3 worldPt(
                        from.x + (hitPoint.x - from.x) * t,
                        from.y + (hitPoint.y - from.y) * t,
                        from.z + (hitPoint.z - from.z) * t
                    );
                    visible[i] = w2sFunc(worldPt, screenPoints[i], w2sUserData);
                }

                for (int i = 0; i < numSegments; i++) {
                    if (visible[i] && visible[i + 1]) {
                        draw->DrawLine(screenPoints[i].x, screenPoints[i].y,
                                      screenPoints[i + 1].x, screenPoints[i + 1].y,
                                      thickness, blockedColor);
                    }
                }

                // Draw collision point marker (large yellow/orange circle with X)
                Vec2 hitScreen;
                if (w2sFunc(hitPoint, hitScreen, w2sUserData)) {
                    // Outer glow
                    draw->DrawCircle(hitScreen.x, hitScreen.y, 14.0f,
                                   MinimalD3D11::Color(255, 100, 0, 100));
                    // Inner circle
                    draw->DrawCircle(hitScreen.x, hitScreen.y, 10.0f, hitMarkerColor);
                    draw->DrawCircleOutline(hitScreen.x, hitScreen.y, 10.0f, 2.0f,
                                   MinimalD3D11::Color(0, 0, 0, 255));
                    // Impact X
                    MinimalD3D11::Color xColor(0, 0, 0, 255);
                    draw->DrawLine(hitScreen.x - 6, hitScreen.y - 6, hitScreen.x + 6, hitScreen.y + 6, 2.5f, xColor);
                    draw->DrawLine(hitScreen.x - 6, hitScreen.y + 6, hitScreen.x + 6, hitScreen.y - 6, 2.5f, xColor);
                }

                // Draw dashed line from hit point to target (faded)
                MinimalD3D11::Color dashedColor(255, 50, 50, 80);
                const int dashSegments = 8;
                for (int i = 0; i < dashSegments; i += 2) {  // Skip every other segment for dashed effect
                    float t0 = (float)i / (float)dashSegments;
                    float t1 = (float)(i + 1) / (float)dashSegments;
                    Vec3 p0(hitPoint.x + (to.x - hitPoint.x) * t0,
                           hitPoint.y + (to.y - hitPoint.y) * t0,
                           hitPoint.z + (to.z - hitPoint.z) * t0);
                    Vec3 p1(hitPoint.x + (to.x - hitPoint.x) * t1,
                           hitPoint.y + (to.y - hitPoint.y) * t1,
                           hitPoint.z + (to.z - hitPoint.z) * t1);
                    Vec2 s0, s1;
                    if (w2sFunc(p0, s0, w2sUserData) && w2sFunc(p1, s1, w2sUserData)) {
                        draw->DrawLine(s0.x, s0.y, s1.x, s1.y, thickness * 0.5f, dashedColor);
                    }
                }

                // Draw target point (faded red with X)
                Vec2 targetScreen;
                if (w2sFunc(to, targetScreen, w2sUserData)) {
                    draw->DrawCircle(targetScreen.x, targetScreen.y, 6.0f,
                                   MinimalD3D11::Color(255, 100, 100, 150));
                    draw->DrawCircleOutline(targetScreen.x, targetScreen.y, 6.0f, 1.5f,
                                   MinimalD3D11::Color(0, 0, 0, 150));
                }
            } else {
                // Visible - draw green line all the way
                const int numSegments = 16;
                Vec2 screenPoints[numSegments + 1];
                bool visible[numSegments + 1];

                for (int i = 0; i <= numSegments; i++) {
                    float t = (float)i / (float)numSegments;
                    Vec3 worldPt(
                        from.x + (to.x - from.x) * t,
                        from.y + (to.y - from.y) * t,
                        from.z + (to.z - from.z) * t
                    );
                    visible[i] = w2sFunc(worldPt, screenPoints[i], w2sUserData);
                }

                for (int i = 0; i < numSegments; i++) {
                    if (visible[i] && visible[i + 1]) {
                        draw->DrawLine(screenPoints[i].x, screenPoints[i].y,
                                      screenPoints[i + 1].x, screenPoints[i + 1].y,
                                      thickness, visibleColor);
                    }
                }

                // Draw target (green checkmark circle)
                if (visible[numSegments]) {
                    draw->DrawCircle(screenPoints[numSegments].x, screenPoints[numSegments].y, 8.0f,
                                   MinimalD3D11::Color(100, 255, 100, 255));
                    draw->DrawCircleOutline(screenPoints[numSegments].x, screenPoints[numSegments].y, 8.0f, 2.0f,
                                   MinimalD3D11::Color(0, 0, 0, 255));
                }
            }

            // Draw start point (white)
            Vec2 startScreen;
            if (w2sFunc(from, startScreen, w2sUserData)) {
                draw->DrawCircle(startScreen.x, startScreen.y, 5.0f,
                               MinimalD3D11::Color(255, 255, 255, 255));
                draw->DrawCircleOutline(startScreen.x, startScreen.y, 5.0f, 1.5f,
                               MinimalD3D11::Color(0, 0, 0, 255));
            }
        }

    private:
        static void RenderAABB(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                              const Vec3& min, const Vec3& max,
                              const MinimalD3D11::Color& color, float thickness) {
            // 8 corners
            Vec3 corners[8] = {
                Vec3(min.x, min.y, min.z), Vec3(max.x, min.y, min.z),
                Vec3(max.x, min.y, max.z), Vec3(min.x, min.y, max.z),
                Vec3(min.x, max.y, min.z), Vec3(max.x, max.y, min.z),
                Vec3(max.x, max.y, max.z), Vec3(min.x, max.y, max.z)
            };

            Vec2 screen[8];
            bool vis[8];
            for (int i = 0; i < 8; i++) {
                vis[i] = w2sFunc(corners[i], screen[i], userData);
            }

            // 12 edges
            static const int edges[12][2] = {
                {0,1}, {1,2}, {2,3}, {3,0},
                {4,5}, {5,6}, {6,7}, {7,4},
                {0,4}, {1,5}, {2,6}, {3,7}
            };

            for (int i = 0; i < 12; i++) {
                int a = edges[i][0], b = edges[i][1];
                if (vis[a] && vis[b]) {
                    draw->DrawLine(screen[a].x, screen[a].y, screen[b].x, screen[b].y, thickness, color);
                }
            }

            // Draw filled faces with transparency
            MinimalD3D11::Color fillColor(color.r, color.g, color.b, (uint8_t)(color.a / 3));

            // Draw quads for each face (only if all 4 corners visible)
            static const int faces[6][4] = {
                {0, 1, 2, 3}, // bottom
                {4, 5, 6, 7}, // top
                {0, 1, 5, 4}, // front
                {2, 3, 7, 6}, // back
                {0, 3, 7, 4}, // left
                {1, 2, 6, 5}  // right
            };

            for (int f = 0; f < 6; f++) {
                int i0 = faces[f][0], i1 = faces[f][1], i2 = faces[f][2], i3 = faces[f][3];
                if (vis[i0] && vis[i1] && vis[i2] && vis[i3]) {
                    // Draw as two triangles
                    draw->DrawTriangle(screen[i0].x, screen[i0].y,
                                      screen[i1].x, screen[i1].y,
                                      screen[i2].x, screen[i2].y, fillColor);
                    draw->DrawTriangle(screen[i0].x, screen[i0].y,
                                      screen[i2].x, screen[i2].y,
                                      screen[i3].x, screen[i3].y, fillColor);
                }
            }
        }

        static void RenderSphere(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                                const Vec3& center, float radius,
                                const MinimalD3D11::Color& color, float thickness) {
            const int segments = 24;
            const float pi = 3.14159265f;

            // Draw 3 great circles (XY, XZ, YZ planes through center)
            Vec2 prevXY, prevXZ, prevYZ;
            bool prevXYVis = false, prevXZVis = false, prevYZVis = false;

            for (int i = 0; i <= segments; i++) {
                float angle = (float)i / segments * 2.0f * pi;
                float c = cosf(angle) * radius;
                float s = sinf(angle) * radius;

                // XY circle (horizontal at center height)
                Vec3 pXY(center.x + c, center.y, center.z + s);
                Vec2 screenXY;
                bool visXY = w2sFunc(pXY, screenXY, userData);
                if (i > 0 && visXY && prevXYVis) {
                    draw->DrawLine(prevXY.x, prevXY.y, screenXY.x, screenXY.y, thickness, color);
                }
                prevXY = screenXY;
                prevXYVis = visXY;

                // XZ circle (vertical front-back)
                Vec3 pXZ(center.x + c, center.y + s, center.z);
                Vec2 screenXZ;
                bool visXZ = w2sFunc(pXZ, screenXZ, userData);
                if (i > 0 && visXZ && prevXZVis) {
                    draw->DrawLine(prevXZ.x, prevXZ.y, screenXZ.x, screenXZ.y, thickness, color);
                }
                prevXZ = screenXZ;
                prevXZVis = visXZ;

                // YZ circle (vertical left-right)
                Vec3 pYZ(center.x, center.y + c, center.z + s);
                Vec2 screenYZ;
                bool visYZ = w2sFunc(pYZ, screenYZ, userData);
                if (i > 0 && visYZ && prevYZVis) {
                    draw->DrawLine(prevYZ.x, prevYZ.y, screenYZ.x, screenYZ.y, thickness, color);
                }
                prevYZ = screenYZ;
                prevYZVis = visYZ;
            }

            // Draw center dot
            Vec2 screenCenter;
            if (w2sFunc(center, screenCenter, userData)) {
                draw->DrawCircle(screenCenter.x, screenCenter.y, 3.0f, color);
            }
        }

        static void RenderOBB(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                             const Vec3& center, const Vec3& halfExt,
                             const Vec3& axisX, const Vec3& axisY, const Vec3& axisZ,
                             const MinimalD3D11::Color& color, float thickness) {
            // Compute 8 corners in world space
            Vec3 corners[8];
            float signs[8][3] = {
                {-1,-1,-1}, {1,-1,-1}, {1,-1,1}, {-1,-1,1},
                {-1,1,-1}, {1,1,-1}, {1,1,1}, {-1,1,1}
            };

            for (int i = 0; i < 8; i++) {
                corners[i] = Vec3(
                    center.x + signs[i][0] * halfExt.x * axisX.x + signs[i][1] * halfExt.y * axisY.x + signs[i][2] * halfExt.z * axisZ.x,
                    center.y + signs[i][0] * halfExt.x * axisX.y + signs[i][1] * halfExt.y * axisY.y + signs[i][2] * halfExt.z * axisZ.y,
                    center.z + signs[i][0] * halfExt.x * axisX.z + signs[i][1] * halfExt.y * axisY.z + signs[i][2] * halfExt.z * axisZ.z
                );
            }

            Vec2 screen[8];
            bool vis[8];
            for (int i = 0; i < 8; i++) {
                vis[i] = w2sFunc(corners[i], screen[i], userData);
            }

            static const int edges[12][2] = {
                {0,1}, {1,2}, {2,3}, {3,0},
                {4,5}, {5,6}, {6,7}, {7,4},
                {0,4}, {1,5}, {2,6}, {3,7}
            };

            for (int i = 0; i < 12; i++) {
                int a = edges[i][0], b = edges[i][1];
                if (vis[a] && vis[b]) {
                    draw->DrawLine(screen[a].x, screen[a].y, screen[b].x, screen[b].y, thickness, color);
                }
            }

            // Draw filled faces
            MinimalD3D11::Color fillColor(color.r, color.g, color.b, (uint8_t)(color.a / 3));
            static const int faces[6][4] = {
                {0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
                {2, 3, 7, 6}, {0, 3, 7, 4}, {1, 2, 6, 5}
            };

            for (int f = 0; f < 6; f++) {
                int i0 = faces[f][0], i1 = faces[f][1], i2 = faces[f][2], i3 = faces[f][3];
                if (vis[i0] && vis[i1] && vis[i2] && vis[i3]) {
                    draw->DrawTriangle(screen[i0].x, screen[i0].y,
                                      screen[i1].x, screen[i1].y,
                                      screen[i2].x, screen[i2].y, fillColor);
                    draw->DrawTriangle(screen[i0].x, screen[i0].y,
                                      screen[i2].x, screen[i2].y,
                                      screen[i3].x, screen[i3].y, fillColor);
                }
            }
        }

        static void RenderCapsule(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                                 const Vec3& pointA, const Vec3& pointB, float radius,
                                 const MinimalD3D11::Color& color, float thickness) {
            const float pi = 3.14159265f;

            // Draw the two endpoint spheres (simplified as circles)
            RenderSphere(draw, w2sFunc, userData, pointA, radius, color, thickness * 0.5f);
            RenderSphere(draw, w2sFunc, userData, pointB, radius, color, thickness * 0.5f);

            // Compute perpendicular vectors to capsule axis
            Vec3 axis(pointB.x - pointA.x, pointB.y - pointA.y, pointB.z - pointA.z);
            float axisLen = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
            if (axisLen < 0.001f) return;

            axis.x /= axisLen;
            axis.y /= axisLen;
            axis.z /= axisLen;

            // Find perpendicular vectors
            Vec3 perp1, perp2;
            if (fabsf(axis.y) < 0.9f) {
                perp1 = Vec3(-axis.z, 0, axis.x);
            } else {
                perp1 = Vec3(1, 0, 0);
            }
            float len = sqrtf(perp1.x * perp1.x + perp1.y * perp1.y + perp1.z * perp1.z);
            perp1.x /= len; perp1.y /= len; perp1.z /= len;

            perp2 = Vec3(
                axis.y * perp1.z - axis.z * perp1.y,
                axis.z * perp1.x - axis.x * perp1.z,
                axis.x * perp1.y - axis.y * perp1.x
            );

            // Draw 4 lines connecting the spheres (cylinder edges)
            for (int i = 0; i < 4; i++) {
                float angle = i * pi / 2.0f;
                float c = cosf(angle) * radius;
                float s = sinf(angle) * radius;

                Vec3 offsetA(
                    pointA.x + c * perp1.x + s * perp2.x,
                    pointA.y + c * perp1.y + s * perp2.y,
                    pointA.z + c * perp1.z + s * perp2.z
                );
                Vec3 offsetB(
                    pointB.x + c * perp1.x + s * perp2.x,
                    pointB.y + c * perp1.y + s * perp2.y,
                    pointB.z + c * perp1.z + s * perp2.z
                );

                Vec2 screenA, screenB;
                bool visA = w2sFunc(offsetA, screenA, userData);
                bool visB = w2sFunc(offsetB, screenB, userData);

                if (visA && visB) {
                    draw->DrawLine(screenA.x, screenA.y, screenB.x, screenB.y, thickness, color);
                }
            }
        }

        static void RenderCylinder(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                                   const Vec3& baseCenter, const Vec3& axis,
                                   float height, float radius,
                                   const MinimalD3D11::Color& color, float thickness) {
            const int segments = 16;
            const float pi = 3.14159265f;

            // Compute top center
            Vec3 topCenter(baseCenter.x + axis.x * height,
                          baseCenter.y + axis.y * height,
                          baseCenter.z + axis.z * height);

            // Find perpendicular vectors
            Vec3 perp1, perp2;
            if (fabsf(axis.y) < 0.9f) {
                perp1 = Vec3(-axis.z, 0, axis.x);
            } else {
                perp1 = Vec3(1, 0, 0);
            }
            float len = sqrtf(perp1.x * perp1.x + perp1.y * perp1.y + perp1.z * perp1.z);
            if (len > 1e-6f) { perp1.x /= len; perp1.y /= len; perp1.z /= len; }

            perp2 = Vec3(
                axis.y * perp1.z - axis.z * perp1.y,
                axis.z * perp1.x - axis.x * perp1.z,
                axis.x * perp1.y - axis.y * perp1.x
            );

            // Draw top and bottom circles
            Vec2 prevBottom, prevTop;
            bool prevBottomVis = false, prevTopVis = false;

            for (int i = 0; i <= segments; i++) {
                float angle = (float)i / segments * 2.0f * pi;
                float c = cosf(angle) * radius;
                float s = sinf(angle) * radius;

                Vec3 bottomPt(baseCenter.x + c * perp1.x + s * perp2.x,
                             baseCenter.y + c * perp1.y + s * perp2.y,
                             baseCenter.z + c * perp1.z + s * perp2.z);
                Vec3 topPt(topCenter.x + c * perp1.x + s * perp2.x,
                          topCenter.y + c * perp1.y + s * perp2.y,
                          topCenter.z + c * perp1.z + s * perp2.z);

                Vec2 screenBottom, screenTop;
                bool visBottom = w2sFunc(bottomPt, screenBottom, userData);
                bool visTop = w2sFunc(topPt, screenTop, userData);

                if (i > 0) {
                    if (visBottom && prevBottomVis) {
                        draw->DrawLine(prevBottom.x, prevBottom.y, screenBottom.x, screenBottom.y, thickness, color);
                    }
                    if (visTop && prevTopVis) {
                        draw->DrawLine(prevTop.x, prevTop.y, screenTop.x, screenTop.y, thickness, color);
                    }
                }

                prevBottom = screenBottom;
                prevTop = screenTop;
                prevBottomVis = visBottom;
                prevTopVis = visTop;
            }

            // Draw 4 vertical lines connecting top and bottom
            for (int i = 0; i < 4; i++) {
                float angle = i * pi / 2.0f;
                float c = cosf(angle) * radius;
                float s = sinf(angle) * radius;

                Vec3 bottomPt(baseCenter.x + c * perp1.x + s * perp2.x,
                             baseCenter.y + c * perp1.y + s * perp2.y,
                             baseCenter.z + c * perp1.z + s * perp2.z);
                Vec3 topPt(topCenter.x + c * perp1.x + s * perp2.x,
                          topCenter.y + c * perp1.y + s * perp2.y,
                          topCenter.z + c * perp1.z + s * perp2.z);

                Vec2 screenBottom, screenTop;
                bool visBottom = w2sFunc(bottomPt, screenBottom, userData);
                bool visTop = w2sFunc(topPt, screenTop, userData);

                if (visBottom && visTop) {
                    draw->DrawLine(screenBottom.x, screenBottom.y, screenTop.x, screenTop.y, thickness, color);
                }
            }

            // Draw center markers
            Vec2 screenBase, screenTopC;
            if (w2sFunc(baseCenter, screenBase, userData)) {
                draw->DrawCircle(screenBase.x, screenBase.y, 3.0f, color);
            }
            if (w2sFunc(topCenter, screenTopC, userData)) {
                draw->DrawCircle(screenTopC.x, screenTopC.y, 3.0f, color);
            }
        }

        static void RenderWedge(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                                const Vec3& origin, const Vec3& size,
                                const Vec3& axisX, const Vec3& axisZ,
                                const MinimalD3D11::Color& color, float thickness) {
            // Compute 6 vertices of the wedge
            Vec3 vertices[6];
            // Bottom face (4 corners)
            vertices[0] = origin;
            vertices[1] = Vec3(origin.x + axisX.x * size.x, origin.y, origin.z + axisX.z * size.x);
            vertices[2] = Vec3(origin.x + axisZ.x * size.z, origin.y, origin.z + axisZ.z * size.z);
            vertices[3] = Vec3(origin.x + axisX.x * size.x + axisZ.x * size.z, origin.y, origin.z + axisX.z * size.x + axisZ.z * size.z);
            // Top edge (2 points at peak)
            vertices[4] = Vec3(origin.x + axisZ.x * size.z, origin.y + size.y, origin.z + axisZ.z * size.z);
            vertices[5] = Vec3(origin.x + axisX.x * size.x + axisZ.x * size.z, origin.y + size.y, origin.z + axisX.z * size.x + axisZ.z * size.z);

            Vec2 screen[6];
            bool vis[6];
            for (int i = 0; i < 6; i++) {
                vis[i] = w2sFunc(vertices[i], screen[i], userData);
            }

            // Draw edges: bottom rect, top edge, slopes
            // Bottom rect: 0-1, 1-3, 3-2, 2-0
            static const int edges[9][2] = {
                {0, 1}, {1, 3}, {3, 2}, {2, 0},  // Bottom
                {4, 5},                           // Top edge
                {0, 4}, {1, 5}, {2, 4}, {3, 5}   // Vertical/slope edges
            };

            for (int i = 0; i < 9; i++) {
                int a = edges[i][0], b = edges[i][1];
                if (vis[a] && vis[b]) {
                    draw->DrawLine(screen[a].x, screen[a].y, screen[b].x, screen[b].y, thickness, color);
                }
            }

            // Draw filled faces with transparency
            MinimalD3D11::Color fillColor(color.r, color.g, color.b, (uint8_t)(color.a / 3));

            // Bottom face (quad: 0, 1, 3, 2)
            if (vis[0] && vis[1] && vis[3] && vis[2]) {
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[3].x, screen[3].y, fillColor);
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[3].x, screen[3].y, screen[2].x, screen[2].y, fillColor);
            }

            // Slope face (quad: 0, 1, 5, 4)
            if (vis[0] && vis[1] && vis[5] && vis[4]) {
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[5].x, screen[5].y, fillColor);
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[5].x, screen[5].y, screen[4].x, screen[4].y, fillColor);
            }

            // Back face (quad: 2, 3, 5, 4)
            if (vis[2] && vis[3] && vis[5] && vis[4]) {
                draw->DrawTriangle(screen[2].x, screen[2].y, screen[3].x, screen[3].y, screen[5].x, screen[5].y, fillColor);
                draw->DrawTriangle(screen[2].x, screen[2].y, screen[5].x, screen[5].y, screen[4].x, screen[4].y, fillColor);
            }

            // Left triangle (0, 2, 4)
            if (vis[0] && vis[2] && vis[4]) {
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[2].x, screen[2].y, screen[4].x, screen[4].y, fillColor);
            }

            // Right triangle (1, 3, 5)
            if (vis[1] && vis[3] && vis[5]) {
                draw->DrawTriangle(screen[1].x, screen[1].y, screen[3].x, screen[3].y, screen[5].x, screen[5].y, fillColor);
            }
        }

        static void RenderCone(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                               const Vec3& baseCenter, const Vec3& apex, float radius,
                               const MinimalD3D11::Color& color, float thickness) {
            const int segments = 16;
            const float pi = 3.14159265f;

            // Get axis direction
            Vec3 axis(apex.x - baseCenter.x, apex.y - baseCenter.y, apex.z - baseCenter.z);
            float axisLen = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
            if (axisLen < 0.001f) return;
            axis.x /= axisLen; axis.y /= axisLen; axis.z /= axisLen;

            // Find perpendicular vectors
            Vec3 perp1, perp2;
            if (fabsf(axis.y) < 0.9f) {
                perp1 = Vec3(-axis.z, 0, axis.x);
            } else {
                perp1 = Vec3(1, 0, 0);
            }
            float len = sqrtf(perp1.x * perp1.x + perp1.y * perp1.y + perp1.z * perp1.z);
            if (len > 1e-6f) { perp1.x /= len; perp1.y /= len; perp1.z /= len; }

            perp2 = Vec3(
                axis.y * perp1.z - axis.z * perp1.y,
                axis.z * perp1.x - axis.x * perp1.z,
                axis.x * perp1.y - axis.y * perp1.x
            );

            // Draw base circle
            Vec2 prevBase;
            bool prevBaseVis = false;

            for (int i = 0; i <= segments; i++) {
                float angle = (float)i / segments * 2.0f * pi;
                float c = cosf(angle) * radius;
                float s = sinf(angle) * radius;

                Vec3 basePt(baseCenter.x + c * perp1.x + s * perp2.x,
                           baseCenter.y + c * perp1.y + s * perp2.y,
                           baseCenter.z + c * perp1.z + s * perp2.z);

                Vec2 screenBase;
                bool visBase = w2sFunc(basePt, screenBase, userData);

                if (i > 0 && visBase && prevBaseVis) {
                    draw->DrawLine(prevBase.x, prevBase.y, screenBase.x, screenBase.y, thickness, color);
                }

                prevBase = screenBase;
                prevBaseVis = visBase;
            }

            // Draw lines from apex to base circle
            Vec2 screenApex;
            bool visApex = w2sFunc(apex, screenApex, userData);

            for (int i = 0; i < 4; i++) {
                float angle = i * pi / 2.0f;
                float c = cosf(angle) * radius;
                float s = sinf(angle) * radius;

                Vec3 basePt(baseCenter.x + c * perp1.x + s * perp2.x,
                           baseCenter.y + c * perp1.y + s * perp2.y,
                           baseCenter.z + c * perp1.z + s * perp2.z);

                Vec2 screenBase;
                bool visBase = w2sFunc(basePt, screenBase, userData);

                if (visApex && visBase) {
                    draw->DrawLine(screenApex.x, screenApex.y, screenBase.x, screenBase.y, thickness, color);
                }
            }

            // Draw apex marker
            if (visApex) {
                draw->DrawCircle(screenApex.x, screenApex.y, 4.0f, color);
            }

            // Draw base center marker
            Vec2 screenBaseCenter;
            if (w2sFunc(baseCenter, screenBaseCenter, userData)) {
                draw->DrawCircle(screenBaseCenter.x, screenBaseCenter.y, 3.0f, color);
            }
        }

        static void RenderPlane(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                                const Vec3& origin, const Vec3& axisU, const Vec3& axisV,
                                float width, float height,
                                const MinimalD3D11::Color& color, float thickness) {
            // Compute 4 corners
            Vec3 corners[4] = {
                origin,
                Vec3(origin.x + axisU.x * width, origin.y + axisU.y * width, origin.z + axisU.z * width),
                Vec3(origin.x + axisU.x * width + axisV.x * height,
                    origin.y + axisU.y * width + axisV.y * height,
                    origin.z + axisU.z * width + axisV.z * height),
                Vec3(origin.x + axisV.x * height, origin.y + axisV.y * height, origin.z + axisV.z * height)
            };

            Vec2 screen[4];
            bool vis[4];
            for (int i = 0; i < 4; i++) {
                vis[i] = w2sFunc(corners[i], screen[i], userData);
            }

            // Draw edges
            static const int edges[4][2] = { {0, 1}, {1, 2}, {2, 3}, {3, 0} };
            for (int i = 0; i < 4; i++) {
                int a = edges[i][0], b = edges[i][1];
                if (vis[a] && vis[b]) {
                    draw->DrawLine(screen[a].x, screen[a].y, screen[b].x, screen[b].y, thickness, color);
                }
            }

            // Draw diagonal for visual clarity
            if (vis[0] && vis[2]) {
                MinimalD3D11::Color diagColor(color.r, color.g, color.b, (uint8_t)(color.a / 2));
                draw->DrawLine(screen[0].x, screen[0].y, screen[2].x, screen[2].y, thickness * 0.5f, diagColor);
            }

            // Draw filled quad with transparency
            MinimalD3D11::Color fillColor(color.r, color.g, color.b, (uint8_t)(color.a / 3));
            if (vis[0] && vis[1] && vis[2] && vis[3]) {
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[2].x, screen[2].y, fillColor);
                draw->DrawTriangle(screen[0].x, screen[0].y, screen[2].x, screen[2].y, screen[3].x, screen[3].y, fillColor);
            }
        }

        // Render ConvexHull (wireframe edges)
        static void RenderConvexHull(MinimalD3D11::Context* draw, W2SFunc w2sFunc, void* userData,
                                     const ConvexHull& hull,
                                     const MinimalD3D11::Color& color, float thickness) {
            if (hull.vertexCount == 0 || hull.edgeCount == 0) return;

            // Project all vertices to screen
            Vec2 screenVerts[MAX_CONVEX_VERTICES];
            bool visible[MAX_CONVEX_VERTICES];

            for (int i = 0; i < hull.vertexCount; i++) {
                visible[i] = w2sFunc(hull.vertices[i], screenVerts[i], userData);
            }

            // Draw all edges
            for (int i = 0; i < hull.edgeCount; i++) {
                int a = hull.edges[i][0];
                int b = hull.edges[i][1];
                if (visible[a] && visible[b]) {
                    draw->DrawLine(screenVerts[a].x, screenVerts[a].y,
                                  screenVerts[b].x, screenVerts[b].y,
                                  thickness, color);
                }
            }

            // Draw vertices as small circles for clarity
            MinimalD3D11::Color vertColor(color.r, color.g, color.b, 255);
            for (int i = 0; i < hull.vertexCount; i++) {
                if (visible[i]) {
                    draw->DrawCircle(screenVerts[i].x, screenVerts[i].y, 3.0f, vertColor);
                }
            }
        }
    };

    // ============================================================================
    // LEVEL GEOMETRY CONFIGURATION
    // ============================================================================

    struct LevelGeometryConfig {
        bool debugRenderEnabled = true;
        float debugLineThickness = 1.0f;
        MinimalD3D11::Color debugAABBColor = MinimalD3D11::Color(255, 100, 100, 80);
        MinimalD3D11::Color debugSphereColor = MinimalD3D11::Color(100, 100, 255, 80);
        MinimalD3D11::Color debugOBBColor = MinimalD3D11::Color(100, 255, 100, 80);
        MinimalD3D11::Color debugCapsuleColor = MinimalD3D11::Color(255, 255, 100, 80);
        MinimalD3D11::Color debugCylinderColor = MinimalD3D11::Color(255, 128, 0, 80);
        MinimalD3D11::Color debugWedgeColor = MinimalD3D11::Color(128, 255, 128, 80);
        MinimalD3D11::Color debugConeColor = MinimalD3D11::Color(255, 100, 255, 80);
        MinimalD3D11::Color debugPlaneColor = MinimalD3D11::Color(100, 200, 255, 60);
        MinimalD3D11::Color visibleRayColor = MinimalD3D11::Color(0, 255, 0, 200);
        MinimalD3D11::Color blockedRayColor = MinimalD3D11::Color(255, 0, 0, 200);
    };

} // namespace D3D11ESP

// ============================================================================
// END OF D3D11 ESP OVERLAY LIBRARY
// ============================================================================
//
// REMINDER: This library is for AUTHORIZED game addons only.
// Do not use for cheating or violating game terms of service.
// Respect fair play and other players.
//
// ============================================================================
