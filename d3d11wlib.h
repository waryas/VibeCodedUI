#pragma once
//
// Ultra-Optimized D3D11 Drawing Library
// Single draw call per frame with triple-buffered persistent mapping
//
// USAGE EXAMPLE:
//   MinimalD3D11::Context draw;
//   draw.Init(device, context, swapChain);  // Pass swap chain, RTV handled internally
//
//   while (running) {
//       draw.BeginFrame();  // Clears screen, handles resize automatically
//       draw.DrawRect(10, 10, 100, 50, Color(255, 0, 0));
//       draw.DrawText("Hello", 50, 30, "Arial", 16, Color(255, 255, 255));
//       draw.Flush();  // Single draw call
//       swapChain->Present(1, 0);
//   }
//
//   draw.Shutdown();
//
#define NTSTATUS LONG
#include <d3dkmthk.h>
#include <d3d11.h>
#include <dxgi.h>
#include <stdint.h>
#include <memory>
#include <unordered_map>
#include <string>
#include <algorithm>
#include <cmath>
#include <wincodec.h>
#include <dwrite.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "dwrite.lib")
#undef DrawText

// Dynamic D3DCompiler function pointer
typedef HRESULT(WINAPI* pD3DCompile)(
    LPCVOID pSrcData,
    SIZE_T SrcDataSize,
    LPCSTR pSourceName,
    const D3D_SHADER_MACRO* pDefines,
    ID3DInclude* pInclude,
    LPCSTR pEntrypoint,
    LPCSTR pTarget,
    UINT Flags1,
    UINT Flags2,
    ID3DBlob** ppCode,
    ID3DBlob** ppErrorMsgs
    );

namespace MinimalD3D11 {

    // ============================================================================
    // PUBLIC API
    // ============================================================================

    // Math constants (pre-calculated for zero runtime overhead)
    constexpr float PI = 3.14159265359f;
    constexpr float PI_2 = 1.57079632679f;  // PI/2
    constexpr float PI_3_2 = 4.71238898038f;  // 3*PI/2
    constexpr float TAU = 6.28318530718f;  // 2*PI

    // ============================================================================
    // SIN/COS LOOKUP TABLES - Precomputed for common segment counts
    // Avoids expensive trig calls in hot loops
    // ============================================================================
    namespace SinCosLUT {
        constexpr int MAX_SEGMENTS = 128;
        // Static lookup tables (thread-local to avoid init races)
        inline thread_local float s_sin[MAX_SEGMENTS + 1];
        inline thread_local float s_cos[MAX_SEGMENTS + 1];
        inline thread_local int s_segments = 0;

        // Initialize table for N segments (TAU/N angle step)
        inline void Init(int segments) {
            if (segments == s_segments || segments > MAX_SEGMENTS) return;
            s_segments = segments;
            const float step = TAU / segments;
            for (int i = 0; i <= segments; i++) {
                s_sin[i] = sinf(i * step);
                s_cos[i] = cosf(i * step);
            }
        }
    }

    // Quarter-arc lookup (for rounded rects: 0° to 90°)
    namespace QuarterArcLUT {
        constexpr int MAX_SEGS = 16;
        inline thread_local float s_sin[MAX_SEGS + 1];
        inline thread_local float s_cos[MAX_SEGS + 1];
        inline thread_local int s_segments = 0;

        inline void Init(int segments) {
            if (segments == s_segments || segments > MAX_SEGS) return;
            s_segments = segments;
            const float step = PI_2 / segments;
            for (int i = 0; i <= segments; i++) {
                s_sin[i] = sinf(i * step);
                s_cos[i] = cosf(i * step);
            }
        }
    }

    enum class TextAlign {
        Left,
        Center,
        Right
    };

    struct Color {
        uint8_t r, g, b, a;
        constexpr Color() : r(0), g(0), b(0), a(255) {}
        constexpr Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) : r(r), g(g), b(b), a(a) {}
        constexpr Color(uint32_t rgba) : r((rgba >> 16) & 0xFF), g((rgba >> 8) & 0xFF), b(rgba & 0xFF), a((rgba >> 24) & 0xFF) {}
        // B8G8R8A8_UNORM: memory layout is B,G,R,A
        // Pack inline for zero function call overhead
        constexpr uint32_t Pack() const { return (b) | (g << 8) | (r << 16) | (a << 24); }
    };

    class Context {
    public:
        // Initialize with D3D11 device and swap chain (manages RTV internally)
        bool Init(ID3D11Device* device, ID3D11DeviceContext* context, IDXGISwapChain* swapChain);
        void Shutdown();

        // Call at the start of each frame (clears screen, sets up RTV)
        void BeginFrame(Color clearColor = Color(0, 0, 0, 0));

        // Enable/disable text antialiasing (default: off for performance)
        void SetTextAntialiasing(bool enabled) { if (m_textAA != enabled) { m_textAA = enabled; m_textAADirty = true; } }

        // Enable/disable shape antialiasing (default: on for quality)
        void SetShapeAntialiasing(bool enabled) { m_shapeAA = enabled; }

        // Enable/disable text pixel snapping (default: on for sharp static text, disable for smooth animations)
        void SetTextPixelSnapping(bool enabled) { m_textPixelSnap = enabled; }

        // Shape drawing
        void DrawRect(float x, float y, float w, float h, Color color);
        void DrawRectOutline(float x, float y, float w, float h, float thickness, Color color);
        void DrawLine(float x0, float y0, float x1, float y1, float thickness, Color color);
        void DrawCircle(float x, float y, float radius, Color color, int segments = 32);
        void DrawCircleOutline(float x, float y, float radius, float thickness, Color color, int segments = 32);

        // Text drawing - supports different fonts per character (fontSize can be fractional, e.g., 14.5f)
        void DrawTextA(const char* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor = Color(0, 0, 0, 0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left);
        void DrawTextW(const wchar_t* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor = Color(0, 0, 0, 0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left);
        void DrawText(const char* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor = Color(0, 0, 0, 0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left);  // Alias for DrawTextA

        // Measure text width (useful for alignment calculations)
        float MeasureText(const char* text, const char* fontName, float fontSize, float outlineThickness = 0.0f);
        float MeasureTextHeight(const char* fontName, float fontSize, float outlineThickness = 0.0f);

        // Measure text width up to a specific codepoint column (for cursor positioning in editors)
        // Handles variable-width characters (emojis) correctly - O(column) complexity
        float MeasureTextToColumn(const char* text, const char* fontName, float fontSize, int column, float outlineThickness = 0.0f);

        // Get codepoint count in UTF-8 string (fast O(n) scan, no glyph lookup)
        static int GetCodepointCount(const char* text);

        // Get advance width of a single codepoint (for editor cursor calculations)
        float GetCodepointAdvance(const char* fontName, float fontSize, uint32_t codepoint, float outlineThickness = 0.0f);

        // Draw text with fixed character spacing (for monospace editors with mixed-width chars like emojis)
        void DrawTextMonospace(const char* text, float x, float y, const char* fontName, float fontSize, float charWidth, Color color, Color outlineColor = Color(0, 0, 0, 0), float outlineThickness = 0.0f);

        // Draw text and return width in single pass (avoids separate MeasureText call)
        // Use this when you need both drawing and width measurement for better performance
        float DrawTextReturnWidth(const char* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor = Color(0, 0, 0, 0), float outlineThickness = 0.0f);

        // Extended API additions (1-9)
        void DrawRoundedRect(float x, float y, float w, float h, float radius, Color color);
        void DrawRoundedRectOutline(float x, float y, float w, float h, float radius, float thickness, Color color);
        void DrawTriangle(float x0, float y0, float x1, float y1, float x2, float y2, Color color);
        void DrawTriangleOutline(float x0, float y0, float x1, float y1, float x2, float y2, float thickness, Color color);
        void DrawPolygon(float centerX, float centerY, float radius, int sides, Color color);
        void DrawPolygonOutline(float centerX, float centerY, float radius, int sides, float thickness, Color color);
        void DrawPie(float x, float y, float radius, float startAngle, float endAngle, Color color, int segments = 32);
        void DrawArc(float x, float y, float radius, float startAngle, float endAngle, float thickness, Color color, int segments = 32);
        void DrawBezierCurve(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, float thickness, Color color, int segments = 32);
        void DrawRectGradient(float x, float y, float w, float h, Color topColor, Color bottomColor);
        void DrawRectGradientH(float x, float y, float w, float h, Color leftColor, Color rightColor);
        void DrawRectShadow(float x, float y, float w, float h, float radius, float offsetX, float offsetY, Color color);
        void DrawLineDashed(float x0, float y0, float x1, float y1, float thickness, float dashLength, float gapLength, Color color);
        void DrawTextMultiColor(const char* text, float x, float y, const char* fontName, float fontSize, const Color* colors, int colorCount, Color outlineColor = Color(0, 0, 0, 0), float outlineThickness = 0.0f, TextAlign align = TextAlign::Left);

        // ============================================================================
        // TEXTURE API - Register and draw textures from memory
        // ============================================================================

        // Register texture from raw RGBA data (returns handle ID, 0 on failure)
        // Data is copied into atlas - caller can free original after call
        uint32_t RegisterTexture(const uint8_t* rgbaData, int width, int height);

        // Register texture from encoded image in memory (PNG/JPEG/BMP/WEBP/GIF/TIFF)
        // Uses WIC for decoding. Returns handle ID, 0 on failure.
        uint32_t RegisterTextureFromMemory(const void* data, size_t dataSize);

        // Unregister texture (marks as invalid - atlas space not reclaimed until ClearTextureAtlas)
        void UnregisterTexture(uint32_t textureId);

        // Clear all textures and reset atlas (call during scene transitions)
        void ClearTextureAtlas();

        // Draw texture at position (stretches to fit w x h)
        void DrawTexture(uint32_t textureId, float x, float y, float w, float h, Color tint = Color(255, 255, 255, 255));

        // Draw texture with source rect (for sprite sheets)
        void DrawTextureRect(uint32_t textureId, float x, float y, float w, float h,
            float srcX, float srcY, float srcW, float srcH, Color tint = Color(255, 255, 255, 255));

        // Draw mask using texture's alpha channel, apply solid color
        void DrawMaskAlpha(uint32_t textureId, float x, float y, float w, float h, Color color);

        // Draw mask using texture luminance as alpha (for non-alpha images)
        void DrawMaskLuminance(uint32_t textureId, float x, float y, float w, float h, Color color);

        // Draw mask with outline (shader-based edge detection)
        // thickness: outline width in pixels (0.5 - 4.0, clamped)
        void DrawMaskAlphaOutline(uint32_t textureId, float x, float y, float w, float h,
            Color maskColor, Color outlineColor, float thickness = 1.0f);

        // ============================================================================
        // ANIMATED TEXTURE API - GIF support with auto-animation
        // ============================================================================

        // Register animated texture from encoded GIF in memory
        // Returns animated texture ID, 0 on failure
        uint32_t RegisterAnimatedTextureFromMemory(const void* data, size_t dataSize);

        // Draw animated texture (auto-advances frames based on deltaTime)
        // deltaTime = seconds since last frame (e.g., 1.0/60.0 for 60fps)
        void DrawAnimatedTexture(uint32_t animId, float x, float y, float w, float h,
            float deltaTime, Color tint = Color(255, 255, 255, 255));

        // Set animation playback time directly (in seconds)
        void SetAnimationTime(uint32_t animId, float timeSeconds);

        // Reset animation to first frame
        void ResetAnimation(uint32_t animId);

        // Pause/resume animation playback
        void SetAnimationPlaying(uint32_t animId, bool playing);

        // Get animation info
        uint32_t GetAnimationFrameCount(uint32_t animId);
        uint32_t GetAnimationCurrentFrame(uint32_t animId);
        float GetAnimationDuration(uint32_t animId);  // Total duration in seconds

        // Unregister animated texture (frees all frames)
        void UnregisterAnimatedTexture(uint32_t animId);

        // Submit all commands and draw - SINGLE DRAW CALL
        void Flush();

        // Scissor rect for clipping (call Flush() before changing scissor rect)
        // DEPRECATED: Use PushClipRect/PopClipRect instead for stacked clipping
        void SetScissorRect(float x, float y, float w, float h);
        void ClearScissorRect();

        // Stacked clip rects (GPU-accelerated, no Flush needed, supports nesting)
        // Max 15 clip rects per frame (index 0 = no clipping)
        void PushClipRect(float x, float y, float w, float h);
        void PopClipRect();
        void ClearClipStack();  // Reset to no clipping (also done automatically in BeginFrame)
        int GetClipStackDepth() const { return m_clipStackDepth; }

        // Get current vertex buffer usage percentage (0.0 to 100.0)
        float GetVertexUsagePercent() const;

        // Get raw vertex count from last completed frame
        uint32_t GetLastFrameVertexCount() const { return m_completedFrameVertexCount; }

        // Get current screen dimensions
        float GetScreenWidth() const { return m_screenWidth; }
        float GetScreenHeight() const { return m_screenHeight; }

        // Get text atlas usage percentage (0.0 to 100.0)
        float GetTextAtlasUsagePercent() const;

        // Get texture atlas usage percentage (0.0 to 100.0)
        float GetTextureAtlasUsagePercent() const;

        // Get registered texture count
        uint32_t GetTextureCount() const { return (uint32_t)m_textures.size(); }

        // Get animated texture count
        uint32_t GetAnimatedTextureCount() const { return (uint32_t)m_animatedTextures.size(); }

        // Get texture dimensions by ID (returns false if not found)
        bool GetTextureSize(uint32_t textureId, float& outWidth, float& outHeight) const;

        // Get animated texture dimensions by ID (returns false if not found)
        bool GetAnimatedTextureSize(uint32_t animId, float& outWidth, float& outHeight) const;

    private:
        // UNIFIED VERTEX FORMAT - used for both shapes and text
        struct UnifiedVertex {
            float x, y;           // Screen-space position
            float u, v;           // UV coordinates (0,0 for shapes, atlas coords for text)
            uint32_t color;       // BGRA packed text/shape color
            uint32_t outlineColor; // BGRA packed outline color (only used for text)
            uint32_t params;      // [8 bits: primitive type][4 bits: clip index][20 bits: reserved]
        };

        // Max clip rects in stack (index 0 = no clipping, 1-15 = active clips)
        static constexpr int MAX_CLIP_RECTS = 16;

        // Triple-buffered frame context for persistent mapping
        struct FrameContext {
            ID3D11Buffer* vertexBuffer;      // 2MB DYNAMIC buffer
            UnifiedVertex* persistentMap;    // CPU-visible pointer (NEVER unmapped)
            ID3D11Query* fence;              // GPU completion query
            uint32_t writeOffset;            // Current write position (in vertices)
            bool gpuBusy;                    // Is GPU still using this buffer?
        };

        // Glyph key with outline thickness for pre-baked outlines
        struct GlyphKey {
            std::string fontName;
            int fontSize;           // Quantized to 0.25px increments (value * 4), e.g., 14.5 -> 58
            uint32_t charCode;
            int outlineThickness;   // Quantized to 0.25px increments (value * 4)

            bool operator==(const GlyphKey& o) const {
                return fontName == o.fontName && fontSize == o.fontSize &&
                    charCode == o.charCode && outlineThickness == o.outlineThickness;
            }
        };

        struct GlyphKeyHash {
            size_t operator()(const GlyphKey& k) const {
                size_t h1 = std::hash<std::string>()(k.fontName);
                size_t h2 = std::hash<int>()(k.fontSize);
                size_t h3 = std::hash<uint32_t>()(k.charCode);
                size_t h4 = std::hash<int>()(k.outlineThickness);
                return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3);
            }
        };

        struct GlyphInfo {
            float u0, v0, u1, v1;  // UV coords in mega-atlas
            float width, height;
            float bearingX, bearingY;
            float advanceX;
            float lineHeight;  // Font line height (ascent + descent)
        };

        // Fast glyph cache for common case (same font/size/outline)
        // Uses pointer comparison first (very fast), falls back to string comparison
        struct FastGlyphCache {
            const char* cachedFontPtr = nullptr;  // Fast pointer comparison first
            std::string cachedFontName;           // Fallback for string comparison
            int cachedFontSize = 0;
            int cachedOutline = 0;
            GlyphInfo* glyphTable[128] = {};      // ASCII fast path

            void Invalidate() {
                cachedFontPtr = nullptr;
                cachedFontSize = 0;
                memset(glyphTable, 0, sizeof(glyphTable));
            }

            // Fast font name match: pointer first, then string
            __forceinline bool FontMatches(const char* fontName) const {
                return cachedFontPtr == fontName || cachedFontName == fontName;
            }
        };

        // Simple shelf rect packer for atlas
        struct RectPacker {
            int width, height;
            int currentX, currentY, currentRowHeight;

            RectPacker(int w, int h) : width(w), height(h), currentX(2), currentY(2), currentRowHeight(0) {}

            bool Pack(int w, int h, int& outX, int& outY) {
                // Try current row
                if (currentX + w + 2 > width) {
                    // Move to next row
                    currentX = 2;
                    currentY += currentRowHeight + 4;
                    currentRowHeight = 0;
                }

                if (currentY + h + 2 > height) {
                    return false;  // Out of space
                }

                outX = currentX;
                outY = currentY;
                currentX += w + 4;
                currentRowHeight = (std::max)(currentRowHeight, h);
                return true;
            }
        };

        // Mega-atlas for all fonts
        struct MegaAtlas {
            ID3D11Texture2D* texture = nullptr;
            ID3D11ShaderResourceView* srv = nullptr;
            std::unique_ptr<uint8_t[]> cpuData;  // CPU-side copy for dynamic updates (fixed allocation)
            RectPacker packer;
            std::unordered_map<GlyphKey, GlyphInfo, GlyphKeyHash> glyphs;
            int atlasSize;
            bool needsUpload = false;

            MegaAtlas() : packer(2048, 2048), atlasSize(2048) {  // 2048x2048 = 8MB (R8G8)
                // Pre-allocate and zero-initialize atlas data (single allocation, no realloc)
                size_t dataSize = (size_t)atlasSize * atlasSize * 2;
                cpuData = std::make_unique<uint8_t[]>(dataSize);
                memset(cpuData.get(), 0, dataSize);  // Explicit zero-init (required for GPU texture)
            }
        };

        // RAII helper for COM objects (zero-leak guarantee)
        template<typename T>
        struct ComPtr {
            T* ptr = nullptr;
            ~ComPtr() { if (ptr) ptr->Release(); }
            T** operator&() { return &ptr; }
            T* operator->() { return ptr; }
            operator bool() const { return ptr != nullptr; }
        };

        // Texture atlas for user textures (RGBA)
        struct TextureAtlas {
            ID3D11Texture2D* texture = nullptr;
            ID3D11ShaderResourceView* srv = nullptr;
            std::unique_ptr<uint8_t[]> cpuData;  // RGBA format (fixed allocation)
            RectPacker packer;
            int atlasSize;
            bool needsUpload = false;

            TextureAtlas() : packer(2048, 2048), atlasSize(2048) {
                // Single allocation, no realloc - RGBA = 4 bytes/pixel
                size_t dataSize = (size_t)atlasSize * atlasSize * 4;
                cpuData = std::make_unique<uint8_t[]>(dataSize);
                memset(cpuData.get(), 0, dataSize);
            }
        };

        // Texture handle for registered textures
        struct TextureHandle {
            float u0, v0, u1, v1;  // UV coords in atlas
            float width, height;   // Original texture size
            bool valid = false;
        };

        // Animated texture (GIF) handle
        static constexpr uint32_t MAX_ANIMATION_FRAMES = 512;  // Max frames per animated texture

        struct AnimatedTextureHandle {
            uint32_t frameIds[MAX_ANIMATION_FRAMES];   // Texture IDs for each frame (fixed array)
            uint32_t delays[MAX_ANIMATION_FRAMES];     // Delay in milliseconds per frame (fixed array)
            uint32_t frameCount;              // Actual number of frames
            uint32_t loopCount;               // 0 = infinite loop
            float width, height;              // Frame dimensions
            double currentTime;               // Current playback time in seconds
            uint32_t currentFrame;            // Current frame index
            uint32_t loopCounter;             // Current loop iteration
            bool playing;                     // Is animation playing
            bool valid = false;
        };

        ID3D11Device* m_device = nullptr;
        ID3D11DeviceContext* m_context = nullptr;
        IDXGISwapChain* m_swapChain = nullptr;
        ID3D11RenderTargetView* m_rtv = nullptr;

        // Triple-buffered unified vertex buffers
        FrameContext m_frames[3];
        uint32_t m_currentFrame = 0;
        uint32_t m_completedFrameVertexCount = 0;   // Total vertex count from last completed Flush()
        static constexpr uint32_t MAX_VERTICES = 6 * 1024 * 1024 / sizeof(UnifiedVertex);  // 2MB buffer (~70k verts)

        // Single mega-atlas for all text + fast ASCII cache
        FastGlyphCache m_fastGlyphCache;
        MegaAtlas m_atlas;

        // Texture atlas for user textures
        TextureAtlas m_textureAtlas;
        std::unordered_map<uint32_t, TextureHandle> m_textures;
        uint32_t m_nextTextureId = 1;

        // Animated textures (GIF support)
        std::unordered_map<uint32_t, AnimatedTextureHandle> m_animatedTextures;
        uint32_t m_nextAnimatedTextureId = 1;

        // WIC factory for image decoding (cached for performance)
        IWICImagingFactory* m_wicFactory = nullptr;

        // DirectWrite factory for high-quality text rendering
        IDWriteFactory* m_dwriteFactory = nullptr;

        // Unified shaders (single VS/PS pair for everything)
        ID3D11VertexShader* m_unifiedVS = nullptr;
        ID3D11PixelShader* m_unifiedPS = nullptr;
        ID3D11InputLayout* m_unifiedLayout = nullptr;

        ID3D11Buffer* m_screenSizeCB = nullptr;

        // Immutable pipeline state (set once at Init)
        ID3D11BlendState* m_blendState = nullptr;
        ID3D11RasterizerState* m_rasterizerState = nullptr;
        ID3D11RasterizerState* m_rasterizerStateScissor = nullptr;
        ID3D11DepthStencilState* m_depthStencilState = nullptr;
        ID3D11SamplerState* m_samplerState = nullptr;
        ID3D11SamplerState* m_samplerStateAA = nullptr;

        // Screen size
        float m_screenWidth = 1920.0f;
        float m_screenHeight = 1080.0f;
        bool m_cbDirty = true;
        bool m_textAA = false;
        bool m_textAADirty = true;  // Track if sampler needs update
        bool m_shapeAA = true;  // Enable SDF anti-aliasing for shapes by default
        bool m_textPixelSnap = true;  // Pixel-snap text for sharpness (disable for smooth animations)
        bool m_stateInitialized = false;

        // Scissor state (legacy)
        bool m_scissorEnabled = false;
        D3D11_RECT m_scissorRect = {};

        // Clip rect stack (GPU-accelerated)
        // NOTE: For deferred rendering, we use a "stack" for nesting but allocate unique indices.
        // This allows multiple independent clip regions (e.g., multiple windows) in the same frame.
        struct ClipRect {
            float x, y, w, h;  // In screen pixels
        };
        ClipRect m_clipRects[MAX_CLIP_RECTS];   // All clip rects for this frame (index 0 = no clipping)
        int m_clipIndexStack[MAX_CLIP_RECTS];   // Stack of active clip indices for nesting
        int m_clipStackDepth = 0;               // Current stack depth (for Push/Pop nesting)
        int m_clipNextIndex = 1;                // Next available clip rect index (reset each frame)
        ID3D11Buffer* m_clipRectsCB = nullptr;  // Constant buffer for clip rects
        bool m_clipRectsDirty = true;           // Need to upload clip rects

        // Pre-allocated buffer for DrawTextW UTF-8 conversion (avoids 4KB stack alloc per call)
        char m_utf8ConvBuffer[4096];

        // Pre-allocated scratch buffers for glyph rasterization (avoids heap allocs per glyph)
        // Max glyph size: 256px * 4x supersample = 1024px, so 1024*1024 = 1MB per buffer
        static constexpr size_t GLYPH_SCRATCH_SIZE = 1024 * 1024;
        uint8_t* m_glyphScratch[4] = {};  // [0]=text, [1]=outline, [2]=temp, [3]=output

        // Pre-allocated buffer for image decoding (reused, grows as needed)
        uint8_t* m_imageDecodeBuffer = nullptr;
        size_t m_imageDecodeBufferSize = 0;

        // Helper to ensure image decode buffer is large enough
        uint8_t* EnsureImageBuffer(size_t size) {
            if (size > m_imageDecodeBufferSize) {
                free(m_imageDecodeBuffer);
                m_imageDecodeBuffer = (uint8_t*)malloc(size);
                m_imageDecodeBufferSize = m_imageDecodeBuffer ? size : 0;
            }
            return m_imageDecodeBuffer;
        }

        // Internal methods
        bool CreateShaders();
        bool CreatePipelineState();
        bool CreateBuffers();
        bool CreateMegaAtlas();
        bool CreateTextureAtlas();  // Create texture atlas for user textures
        bool CreateRenderTarget();  // Create/recreate RTV from swap chain
        bool CreateScratchBuffers();  // Create glyph scratch buffers
        GlyphInfo* GetOrCreateGlyph(const char* fontName, float fontSize, uint32_t charCode, float outlineThickness);
        void RasterizeGlyph(const GlyphKey& key, int& outWidth, int& outHeight, uint8_t* outData, size_t outDataSize, ABC& outAbc, TEXTMETRICA& outTm, int& outBoundsLeft, int& outBoundsTop, float& outAdvanceWidth);
    };

    // ============================================================================
    // IMPLEMENTATION
    // ============================================================================

    // UNIFIED SHADER - handles both shapes and text in single pipeline
    // With GPU-accelerated clip rect support (up to 16 stacked clip regions)
    static const char* g_unifiedVS = R"(
cbuffer ScreenSize : register(b0) {
    float2 rcpScreenSize;  // Pre-computed reciprocal for faster multiply instead of divide
    float2 padding;
};

struct VS_INPUT {
    float2 pos : POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
    float4 outlineColor : COLOR1;
    uint params : TEXCOORD1;  // [8 bits: primitive type][4 bits: clip index][20 bits: reserved]
};

struct VS_OUTPUT {
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float2 screenPos : TEXCOORD2;  // Screen-space position for clip testing
    float4 color : COLOR0;
    float4 outlineColor : COLOR1;
    nointerpolation uint packedParams : TEXCOORD1;  // [primitiveType | clipIndex << 8]
};

VS_OUTPUT main(VS_INPUT input) {
    VS_OUTPUT output;

    // Optimized NDC conversion using pre-computed reciprocal (multiply is faster than divide)
    float2 ndc = input.pos * rcpScreenSize * 2.0 - 1.0;
    ndc.y = -ndc.y;
    output.pos = float4(ndc, 0.0, 1.0);

    output.screenPos = input.pos;  // Pass screen position for clip testing
    output.uv = input.uv;
    output.color = input.color;
    output.outlineColor = input.outlineColor;

    // Pass through all param bits: primitiveType (0-7), clipIndex (8-11), thickness (12-14), AA flag (15)
    output.packedParams = input.params;

    return output;
}
)";

    static const char* g_unifiedPS = R"(
Texture2D megaAtlas : register(t0);      // Text atlas (R8G8)
Texture2D textureAtlas : register(t1);   // User textures (RGBA)
SamplerState atlasSampler : register(s0);

// Clip rects constant buffer: 16 float4s (x, y, w, h per rect)
// Index 0 = no clipping (ignored), indices 1-15 = active clip rects
cbuffer ClipRects : register(b1) {
    float4 clipRects[16];  // .xy = position, .zw = size
};

struct PS_INPUT {
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float2 screenPos : TEXCOORD2;
    float4 color : COLOR0;
    float4 outlineColor : COLOR1;
    nointerpolation uint packedParams : TEXCOORD1;
};

float4 main(PS_INPUT input) : SV_TARGET {
    // Extract primitive type and clip index
    // Primitive types: 0=shape, 1=text, 2=texture, 3=alpha mask, 4=luminance mask
    uint primitiveType = input.packedParams & 0xFF;
    uint clipIndex = (input.packedParams >> 8) & 0xF;

    // GPU clip test (branch-free for index 0, single comparison otherwise)
    // clipIndex 0 = no clipping, 1-15 = active clip rect
    if (clipIndex > 0) {
        float4 cr = clipRects[clipIndex];
        // Discard if outside clip rect (vectorized comparison)
        float2 minBound = cr.xy;
        float2 maxBound = cr.xy + cr.zw;
        if (any(input.screenPos < minBound) || any(input.screenPos > maxBound)) {
            discard;
        }
    }

    // Optimized branch: GPU can predict this well since primitives are usually batched by type
    if (primitiveType == 0) {
        // Shape: Coverage-based anti-aliasing
        // UV.x encodes distance: 0.0 = solid region, 1.0 = outer AA edge
        // UV.y encodes AA enable flag (0 = no AA, >0 = AA enabled)
        float dist = input.uv.x;
        float aaEnabled = input.uv.y;

        // No AA - return solid color (premultiplied)
        if (aaEnabled < 0.5) {
            return float4(input.color.rgb * input.color.a, input.color.a);
        }

        // Gradient-based AA using L2 norm (cleaner than fwidth's L1)
        // Based on: https://drewcassidy.me/2020/06/26/sdf-antialiasing/
        float2 grad = float2(ddx(dist), ddy(dist));
        float gradLen = length(grad);

        // Solid interior - skip AA to avoid fill artifacts
        // gradLen near 0 means we're in a flat region (interior)
        if (dist < 0.3 && gradLen < 0.01) {
            return float4(input.color.rgb * input.color.a, input.color.a);
        }

        // Pixel distance to edge (dist=1.0 is edge)
        float pixelDist = (1.0 - dist) / max(gradLen, 0.001);
        // Steepen alpha curve to minimize semi-transparent overlap region (smoothstep is often a single GPU instruction)
        float alpha = smoothstep(0.0, 1.0, saturate(pixelDist));
        // Premultiplied output: RGB * finalAlpha
        float finalAlpha = input.color.a * alpha;
        return float4(input.color.rgb * finalAlpha, finalAlpha);
    }

    // Textured quad: sample RGBA texture atlas, multiply by tint (premultiplied)
    if (primitiveType == 2) {
        float4 tex = textureAtlas.Sample(atlasSampler, input.uv);
        float4 result = tex * input.color;
        return float4(result.rgb * result.a, result.a);
    }

    // Alpha mask: use texture alpha channel only, apply solid color (premultiplied)
    if (primitiveType == 3) {
        float4 tex = textureAtlas.Sample(atlasSampler, input.uv);
        float finalAlpha = input.color.a * tex.a;
        return float4(input.color.rgb * finalAlpha, finalAlpha);
    }

    // Luminance mask: convert texture RGB to grayscale for alpha (premultiplied)
    if (primitiveType == 4) {
        float4 tex = textureAtlas.Sample(atlasSampler, input.uv);
        float luma = dot(tex.rgb, float3(0.299, 0.587, 0.114));
        float finalAlpha = input.color.a * luma;
        return float4(input.color.rgb * finalAlpha, finalAlpha);
    }

    // Alpha mask with outline: edge detection via neighbor sampling
    if (primitiveType == 5) {
        // Extract thickness from bits 12-14 (0-7 maps to 0.5-4.0 pixels)
        uint thicknessBits = (input.packedParams >> 12) & 0x7;
        float thickness = 0.5 + thicknessBits * 0.5;

        // Get UV change per screen pixel using derivatives (vector fwidth is more efficient)
        float2 offset = fwidth(input.uv) * thickness;

        // Sample center
        float centerAlpha = textureAtlas.Sample(atlasSampler, input.uv).a;

        // Sample 8 neighbors at thickness distance for edge detection
        // Pre-compute negative offset to avoid per-sample negation
        float2 negOffset = -offset;
        float maxNeighbor = 0.0;
        // Cardinal directions
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + float2(negOffset.x, 0)).a);
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + float2(offset.x, 0)).a);
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + float2(0, negOffset.y)).a);
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + float2(0, offset.y)).a);
        // Diagonal directions (same distance for uniform outline)
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + negOffset).a);
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + float2(offset.x, negOffset.y)).a);
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + float2(negOffset.x, offset.y)).a);
        maxNeighbor = max(maxNeighbor, textureAtlas.Sample(atlasSampler, input.uv + offset).a);

        // Edge detection: outline where center is transparent but neighbor is opaque
        float outlineStrength = saturate(maxNeighbor - centerAlpha);

        // Blend: outline behind, mask color on top (premultiplied)
        float3 outColor = lerp(input.outlineColor.rgb, input.color.rgb, centerAlpha);
        float outAlpha = max(centerAlpha * input.color.a, outlineStrength * input.outlineColor.a);

        return float4(outColor * outAlpha, outAlpha);
    }

    // Text path (primitiveType == 1): sample atlas and blend outline behind text
    float2 alphas = megaAtlas.Sample(atlasSampler, input.uv).rg;

    // Early discard for transparent text pixels
    clip((alphas.r + alphas.g) - 0.003);

    // Adaptive sharpening based on screen-space glyph size
    // fwidth(uv) tells us how much UV changes per pixel:
    //   - Small fonts: high fwidth (few pixels) -> need MORE sharpening
    //   - Large fonts: low fwidth (many pixels) -> need LESS sharpening (avoid jaggies)
    float screenScale = length(fwidth(input.uv));  // Vector fwidth is more efficient
    float scaleFactor = saturate(screenScale * 10.0);  // Cache - used twice

    // Map screen scale to sigmoid steepness (k):
    //   screenScale ~0.01 (large text) -> k=10 (moderately sharp)
    //   screenScale ~0.1+ (small text) -> k=22 (very sharp, crisp edges)
    float k = lerp(10.0, 22.0, scaleFactor);

    float a = alphas.g;
    float sharpened = 1.0 / (1.0 + exp(-k * (a - 0.5)));

    // Adaptive blend: large text blends some original AA at edges, small text mostly sharpened
    float blendAmount = lerp(0.3, 0.1, scaleFactor);
    float edgeBlend = smoothstep(0.0, 0.15, a) * smoothstep(1.0, 0.85, a);
    float textAlpha = lerp(sharpened, a, edgeBlend * blendAmount);

    // Adaptive outline strength: proportional to font size
    //   Large text (low screenScale): stronger outline (1.0)
    //   Small text (high screenScale): softer outline (0.75) - visible but not overwhelming
    float outlineStrength = lerp(1.0, 0.75, saturate(screenScale * 8.0));
    float outlineAlpha = alphas.r * outlineStrength;

    // Proper premultiplied alpha compositing: text over outline
    // text layer: textColor * textAlpha
    // outline layer: outlineColor * outlineAlpha * (1 - textAlpha)
    float3 textPremul = input.color.rgb * input.color.a * textAlpha;
    float3 outlinePremul = input.outlineColor.rgb * input.outlineColor.a * outlineAlpha * (1.0 - textAlpha);
    float3 finalRGB = textPremul + outlinePremul;
    float finalAlpha = textAlpha * input.color.a + outlineAlpha * input.outlineColor.a * (1.0 - textAlpha);

    return float4(finalRGB, finalAlpha);
}
)";



    inline bool Context::Init(ID3D11Device* device, ID3D11DeviceContext* context, IDXGISwapChain* swapChain) {
        m_device = device;
        m_context = context;
        m_swapChain = swapChain;

        NTSTATUS status = D3DKMTSetProcessSchedulingPriorityClass((HANDLE)-1, D3DKMT_SCHEDULINGPRIORITYCLASS_REALTIME);
        if (status == 0) {
            printf("priority set to high\n");
        }
        else {
            MessageBoxA(NULL, "SCHEDULER PRIORITY FAILED", "FAIL", MB_ICONWARNING);
        }

        if (!CreateRenderTarget()) return false;
        if (!CreateShaders()) return false;
        if (!CreatePipelineState()) return false;
        if (!CreateBuffers()) return false;
        if (!CreateMegaAtlas()) return false;
        if (!CreateTextureAtlas()) return false;
        if (!CreateScratchBuffers()) return false;

        m_cbDirty = true;  // Ensure constant buffer is uploaded on first frame
        return true;
    }

    inline bool Context::CreateScratchBuffers() {
        // Allocate glyph scratch buffers (4 x 1MB = 4MB total)
        for (int i = 0; i < 4; i++) {
            m_glyphScratch[i] = (uint8_t*)malloc(GLYPH_SCRATCH_SIZE);
            if (!m_glyphScratch[i]) return false;
        }
        return true;
    }

    inline bool Context::CreateRenderTarget() {
        // Release existing RTV if any
        if (m_rtv) {
            m_rtv->Release();
            m_rtv = nullptr;
        }

        // Get back buffer from swap chain
        ID3D11Texture2D* backBuffer = nullptr;
        HRESULT hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
        if (FAILED(hr)) return false;

        // Get backbuffer dimensions
        D3D11_TEXTURE2D_DESC desc;
        backBuffer->GetDesc(&desc);
        m_screenWidth = (float)desc.Width;
        m_screenHeight = (float)desc.Height;

        // Create RTV
        hr = m_device->CreateRenderTargetView(backBuffer, nullptr, &m_rtv);
        backBuffer->Release();

        if (FAILED(hr)) return false;

        m_cbDirty = true;  // Screen size changed
        m_stateInitialized = false;  // Force state re-initialization

        return true;
    }

    inline void Context::BeginFrame(Color clearColor) {
        // Recreate RTV if needed (handles resize automatically)
        DXGI_SWAP_CHAIN_DESC desc;
        m_swapChain->GetDesc(&desc);
        if (m_screenWidth != (float)desc.BufferDesc.Width || m_screenHeight != (float)desc.BufferDesc.Height) {
            CreateRenderTarget();
        }

        // Reset clip rect allocation for new frame
        // Index 0 = no clipping, indices 1-15 available for this frame
        m_clipStackDepth = 0;
        m_clipNextIndex = 1;

        // Clear screen
        float clear[4] = { clearColor.r / 255.0f, clearColor.g / 255.0f, clearColor.b / 255.0f, clearColor.a / 255.0f };
        m_context->ClearRenderTargetView(m_rtv, clear);

        // Set RTV
        m_context->OMSetRenderTargets(1, &m_rtv, nullptr);
    }

    inline void Context::Shutdown() {
        // Unmap and release triple buffers
        for (int i = 0; i < 3; i++) {
            if (m_frames[i].persistentMap && m_frames[i].vertexBuffer) {
                m_context->Unmap(m_frames[i].vertexBuffer, 0);
                m_frames[i].persistentMap = nullptr;
            }
            if (m_frames[i].vertexBuffer) m_frames[i].vertexBuffer->Release();
            if (m_frames[i].fence) m_frames[i].fence->Release();
        }

        if (m_rtv) m_rtv->Release();
        if (m_atlas.texture) m_atlas.texture->Release();
        if (m_atlas.srv) m_atlas.srv->Release();

        // Release texture atlas resources
        if (m_textureAtlas.texture) m_textureAtlas.texture->Release();
        if (m_textureAtlas.srv) m_textureAtlas.srv->Release();

        // Release WIC factory
        if (m_wicFactory) { m_wicFactory->Release(); m_wicFactory = nullptr; }

        // Release DirectWrite factory
        if (m_dwriteFactory) { m_dwriteFactory->Release(); m_dwriteFactory = nullptr; }

        // Free scratch buffers
        for (int i = 0; i < 4; i++) { free(m_glyphScratch[i]); m_glyphScratch[i] = nullptr; }
        free(m_imageDecodeBuffer); m_imageDecodeBuffer = nullptr; m_imageDecodeBufferSize = 0;

        if (m_unifiedVS) m_unifiedVS->Release();
        if (m_unifiedPS) m_unifiedPS->Release();
        if (m_unifiedLayout) m_unifiedLayout->Release();
        if (m_screenSizeCB) m_screenSizeCB->Release();
        if (m_clipRectsCB) m_clipRectsCB->Release();
        if (m_blendState) m_blendState->Release();
        if (m_rasterizerState) m_rasterizerState->Release();
        if (m_rasterizerStateScissor) m_rasterizerStateScissor->Release();
        if (m_depthStencilState) m_depthStencilState->Release();
        if (m_samplerState) m_samplerState->Release();
        if (m_samplerStateAA) m_samplerStateAA->Release();
    }

    inline bool Context::CreateShaders() {
#define D3DCOMPILE_DEBUG                                (1 << 0)
#define D3DCOMPILE_SKIP_VALIDATION                      (1 << 1)
#define D3DCOMPILE_SKIP_OPTIMIZATION                    (1 << 2)
#define D3DCOMPILE_PACK_MATRIX_ROW_MAJOR                (1 << 3)
#define D3DCOMPILE_PACK_MATRIX_COLUMN_MAJOR             (1 << 4)
#define D3DCOMPILE_PARTIAL_PRECISION                    (1 << 5)
#define D3DCOMPILE_FORCE_VS_SOFTWARE_NO_OPT             (1 << 6)
#define D3DCOMPILE_FORCE_PS_SOFTWARE_NO_OPT             (1 << 7)
#define D3DCOMPILE_NO_PRESHADER                         (1 << 8)
#define D3DCOMPILE_AVOID_FLOW_CONTROL                   (1 << 9)
#define D3DCOMPILE_PREFER_FLOW_CONTROL                  (1 << 10)
#define D3DCOMPILE_ENABLE_STRICTNESS                    (1 << 11)
#define D3DCOMPILE_ENABLE_BACKWARDS_COMPATIBILITY       (1 << 12)
#define D3DCOMPILE_IEEE_STRICTNESS                      (1 << 13)
#define D3DCOMPILE_OPTIMIZATION_LEVEL0                  (1 << 14)
#define D3DCOMPILE_OPTIMIZATION_LEVEL1                  0
#define D3DCOMPILE_OPTIMIZATION_LEVEL2                  ((1 << 14) | (1 << 15))
#define D3DCOMPILE_OPTIMIZATION_LEVEL3                  (1 << 15)
#define D3DCOMPILE_RESERVED16                           (1 << 16)
#define D3DCOMPILE_RESERVED17                           (1 << 17)
#define D3DCOMPILE_WARNINGS_ARE_ERRORS                  (1 << 18)
#define D3DCOMPILE_RESOURCES_MAY_ALIAS                  (1 << 19)
#define D3DCOMPILE_ENABLE_UNBOUNDED_DESCRIPTOR_TABLES   (1 << 20)
#define D3DCOMPILE_ALL_RESOURCES_BOUND                  (1 << 21)
        // Load D3DCompiler DLL dynamically
        HMODULE hD3DCompiler = LoadLibraryA("d3dcompiler_47.dll");
        if (!hD3DCompiler) {
            printf("FAILED to load d3dcompiler_47.dll (error: %lu)\n", GetLastError());
            Sleep(2000);
            return false;
        }

        pD3DCompile D3DCompile = (pD3DCompile)GetProcAddress(hD3DCompiler, "D3DCompile");
        if (!D3DCompile) {
            printf("FAILED to get D3DCompile function pointer (error: %lu)\n", GetLastError());
            Sleep(2000);
            FreeLibrary(hD3DCompiler);
            return false;
        }

        UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3;
        ID3DBlob* vsBlob = nullptr;
        ID3DBlob* psBlob = nullptr;
        ID3DBlob* errorBlob = nullptr;

        // Compile unified vertex shader
        HRESULT hr = D3DCompile(g_unifiedVS, strlen(g_unifiedVS), nullptr, nullptr, nullptr, "main", "vs_5_0", flags, 0, &vsBlob, &errorBlob);
        if (FAILED(hr)) {
            printf("FAILED to compile vertex shader (HRESULT: 0x%08lX)\n", hr);
            if (errorBlob) {
                printf("Error message: %s\n", (char*)errorBlob->GetBufferPointer());
                errorBlob->Release();
            }
            Sleep(2000);
            FreeLibrary(hD3DCompiler);
            return false;
        }

        // Compile unified pixel shader
        hr = D3DCompile(g_unifiedPS, strlen(g_unifiedPS), nullptr, nullptr, nullptr, "main", "ps_5_0", flags, 0, &psBlob, &errorBlob);
        if (FAILED(hr)) {
            printf("FAILED to compile pixel shader (HRESULT: 0x%08lX)\n", hr);
            if (errorBlob) {
                printf("Error message: %s\n", (char*)errorBlob->GetBufferPointer());
                errorBlob->Release();
            }
            Sleep(2000);
            vsBlob->Release();
            FreeLibrary(hD3DCompiler);
            return false;
        }


        // Create vertex shader

        hr = m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_unifiedVS);
        if (FAILED(hr)) {
            printf("FAILED CreateVertexShader (HRESULT: 0x%08lX)\n", hr);
            Sleep(2000);
            vsBlob->Release();
            psBlob->Release();
            return false;
        }


        hr = m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_unifiedPS);
        if (FAILED(hr)) {
            printf("FAILED CreatePixelShader (HRESULT: 0x%08lX)\n", hr);
            Sleep(2000);
            vsBlob->Release();
            psBlob->Release();
            return false;
        }

        // Create unified input layout
        D3D11_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_B8G8R8A8_UNORM, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 1, DXGI_FORMAT_B8G8R8A8_UNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},  // Outline color
            {"TEXCOORD", 1, DXGI_FORMAT_R32_UINT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        m_device->CreateInputLayout(layout, 5, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_unifiedLayout);

        vsBlob->Release();
        psBlob->Release();

        return true;
    }

    inline bool Context::CreatePipelineState() {
        // Blend state: Premultiplied alpha with MAX alpha blending
        // This correctly handles overlapping semi-transparent edges (AA at joints)
        // RGB: premultiplied src + dest * (1 - src.a)
        // Alpha: max(src.a, dest.a) - prevents accumulation artifacts
        D3D11_BLEND_DESC blendDesc = {};
        blendDesc.RenderTarget[0].BlendEnable = TRUE;
        blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;              // Premultiplied
        blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_MAX;       // MAX prevents joint artifacts
        blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        m_device->CreateBlendState(&blendDesc, &m_blendState);

        // Rasterizer state (no scissor)
        D3D11_RASTERIZER_DESC rastDesc = {};
        rastDesc.FillMode = D3D11_FILL_SOLID;
        rastDesc.CullMode = D3D11_CULL_NONE;
        rastDesc.ScissorEnable = FALSE;
        rastDesc.MultisampleEnable = FALSE;
        rastDesc.AntialiasedLineEnable = FALSE;
        m_device->CreateRasterizerState(&rastDesc, &m_rasterizerState);

        // Rasterizer state with scissor enabled
        rastDesc.ScissorEnable = TRUE;
        m_device->CreateRasterizerState(&rastDesc, &m_rasterizerStateScissor);

        // Depth stencil state (disabled)
        D3D11_DEPTH_STENCIL_DESC dsDesc = {};
        dsDesc.DepthEnable = FALSE;
        dsDesc.StencilEnable = FALSE;
        m_device->CreateDepthStencilState(&dsDesc, &m_depthStencilState);

        // Sampler state - point filtering (no AA)
        D3D11_SAMPLER_DESC sampDesc = {};
        sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
        m_device->CreateSamplerState(&sampDesc, &m_samplerState);

        // Antialiased sampler state - linear filtering
        sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        m_device->CreateSamplerState(&sampDesc, &m_samplerStateAA);

        // Screen size constant buffer (b0)
        D3D11_BUFFER_DESC cbDesc = {};
        cbDesc.ByteWidth = 16;
        cbDesc.Usage = D3D11_USAGE_DYNAMIC;
        cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        m_device->CreateBuffer(&cbDesc, nullptr, &m_screenSizeCB);

        // Clip rects constant buffer (b1) - 16 float4s = 256 bytes
        cbDesc.ByteWidth = MAX_CLIP_RECTS * 16;  // 16 * sizeof(float4)
        m_device->CreateBuffer(&cbDesc, nullptr, &m_clipRectsCB);

        // Initialize clip rects with "no clipping" default
        memset(m_clipRects, 0, sizeof(m_clipRects));
        memset(m_clipIndexStack, 0, sizeof(m_clipIndexStack));
        m_clipStackDepth = 0;
        m_clipNextIndex = 1;
        m_clipRectsDirty = true;

        return true;
    }

    inline bool Context::CreateBuffers() {
        // Create triple-buffered vertex buffers with persistent mapping
        for (int i = 0; i < 3; i++) {
            D3D11_BUFFER_DESC desc = {};
            desc.ByteWidth = MAX_VERTICES * sizeof(UnifiedVertex);  // 2MB per buffer
            desc.Usage = D3D11_USAGE_DYNAMIC;
            desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
            desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

            if (FAILED(m_device->CreateBuffer(&desc, nullptr, &m_frames[i].vertexBuffer))) return false;

            // Persistent map with NO_OVERWRITE initially
            D3D11_MAPPED_SUBRESOURCE mapped;
            if (FAILED(m_context->Map(m_frames[i].vertexBuffer, 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &mapped))) return false;
            m_frames[i].persistentMap = (UnifiedVertex*)mapped.pData;
            m_frames[i].writeOffset = 0;
            m_frames[i].gpuBusy = false;

            // Create completion fence (D3D11_QUERY_EVENT)
            D3D11_QUERY_DESC queryDesc = {};
            queryDesc.Query = D3D11_QUERY_EVENT;
            if (FAILED(m_device->CreateQuery(&queryDesc, &m_frames[i].fence))) return false;
        }

        return true;
    }

    inline bool Context::CreateMegaAtlas() {
        // Create 2048x2048 R8G8_UNORM mega-atlas texture (8MB)
        D3D11_TEXTURE2D_DESC texDesc = {};
        texDesc.Width = m_atlas.atlasSize;
        texDesc.Height = m_atlas.atlasSize;
        texDesc.MipLevels = 1;
        texDesc.ArraySize = 1;
        texDesc.Format = DXGI_FORMAT_R8G8_UNORM;  // R=outline alpha, G=text alpha
        texDesc.SampleDesc.Count = 1;
        texDesc.Usage = D3D11_USAGE_DYNAMIC;  // Dynamic for updates
        texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        texDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = m_atlas.cpuData.get();
        initData.SysMemPitch = m_atlas.atlasSize * 2;  // R8G8 = 2 bytes per pixel

        if (FAILED(m_device->CreateTexture2D(&texDesc, &initData, &m_atlas.texture))) return false;
        if (FAILED(m_device->CreateShaderResourceView(m_atlas.texture, nullptr, &m_atlas.srv))) return false;

        return true;
    }

    inline bool Context::CreateTextureAtlas() {
        // Create 2048x2048 R8G8B8A8_UNORM texture atlas for user textures (16MB)
        D3D11_TEXTURE2D_DESC texDesc = {};
        texDesc.Width = m_textureAtlas.atlasSize;
        texDesc.Height = m_textureAtlas.atlasSize;
        texDesc.MipLevels = 1;
        texDesc.ArraySize = 1;
        texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;  // RGBA for user textures
        texDesc.SampleDesc.Count = 1;
        texDesc.Usage = D3D11_USAGE_DYNAMIC;
        texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        texDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = m_textureAtlas.cpuData.get();
        initData.SysMemPitch = m_textureAtlas.atlasSize * 4;  // RGBA = 4 bytes per pixel

        if (FAILED(m_device->CreateTexture2D(&texDesc, &initData, &m_textureAtlas.texture))) return false;
        if (FAILED(m_device->CreateShaderResourceView(m_textureAtlas.texture, nullptr, &m_textureAtlas.srv))) return false;

        return true;
    }

    inline void Context::RasterizeGlyph(const GlyphKey& key, int& outWidth, int& outHeight, uint8_t* outData, size_t outDataSize, ABC& outAbc, TEXTMETRICA& outTm, int& outBoundsLeft, int& outBoundsTop, float& outAdvanceWidth) {
        // Use DirectWrite for high-quality glyph rasterization with:
        // - Y-axis anti-aliasing (smoother curves)
        // - ClearType subpixel rendering (3x horizontal resolution)
        // - Proper stem darkening for small text
        // - Natural rendering mode for best quality

        // Initialize outputs (for error paths)
        outBoundsLeft = outBoundsTop = 0;
        outAdvanceWidth = 0.0f;

        // Lazy-init DirectWrite factory
        if (!m_dwriteFactory) {
            if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&m_dwriteFactory)))) {
                outWidth = outHeight = 0;
                return;
            }
        }

        // Convert quantized values back to actual pixels
        float actualOutline = key.outlineThickness * 0.25f;
        float actualFontSize = key.fontSize * 0.25f;

        // Convert font name to wide string
        wchar_t fontNameW[128];
        MultiByteToWideChar(CP_UTF8, 0, key.fontName.c_str(), -1, fontNameW, 128);

        // Create text format for the font
        IDWriteTextFormat* textFormat = nullptr;
        if (FAILED(m_dwriteFactory->CreateTextFormat(
            fontNameW,
            nullptr,  // Font collection (nullptr = system fonts)
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            (float)key.fontSize,
            L"",  // Locale
            &textFormat))) {
            outWidth = outHeight = 0;
            return;
        }

        // Get font face for glyph metrics
        IDWriteFontCollection* fontCollection = nullptr;
        m_dwriteFactory->GetSystemFontCollection(&fontCollection);

        UINT32 fontIndex;
        BOOL exists;
        fontCollection->FindFamilyName(fontNameW, &fontIndex, &exists);
        if (!exists) fontIndex = 0;  // Fallback to first font

        IDWriteFontFamily* fontFamily = nullptr;
        fontCollection->GetFontFamily(fontIndex, &fontFamily);

        IDWriteFont* font = nullptr;
        fontFamily->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font);

        IDWriteFontFace* fontFace = nullptr;
        font->CreateFontFace(&fontFace);

        // Get glyph index for the character
        UINT32 codePoint = key.charCode;
        UINT16 glyphIndex = 0;
        fontFace->GetGlyphIndicesW(&codePoint, 1, &glyphIndex);

        // Get font metrics for ABC widths and text metrics
        DWRITE_FONT_METRICS fontMetrics;
        fontFace->GetMetrics(&fontMetrics);

        // Use GDI-compatible metrics for proper spacing (accounts for hinting at target size)
        DWRITE_GLYPH_METRICS glyphMetrics;
        BOOL useGdiNatural = TRUE;  // Use GDI natural mode for best compatibility
        fontFace->GetGdiCompatibleGlyphMetrics(
            actualFontSize,       // emSize
            1.0f,                 // pixelsPerDip
            nullptr,              // transform
            useGdiNatural,        // useGdiNatural
            &glyphIndex, 1, &glyphMetrics, FALSE);

        // Convert design units to pixels
        float designToPixels = actualFontSize / (float)fontMetrics.designUnitsPerEm;

        // Calculate advance width in pixels (preserve float precision)
        float advanceWidthPixels = glyphMetrics.advanceWidth * designToPixels;

        // Calculate blackbox width (actual glyph pixels)
        // In DirectWrite: advanceWidth = leftSideBearing + blackBoxWidth + rightSideBearing
        int blackBoxWidth = (int)((glyphMetrics.advanceWidth - glyphMetrics.leftSideBearing - glyphMetrics.rightSideBearing) * designToPixels + 0.5f);
        if (blackBoxWidth < 0) blackBoxWidth = 0;

        // Fill ABC structure (for compatibility with existing code)
        // GDI ABC: total advance = abcA + abcB + abcC
        outAbc.abcA = (int)(glyphMetrics.leftSideBearing * designToPixels);  // Can be negative (italics)
        outAbc.abcB = (UINT)blackBoxWidth;  // Width of actual glyph pixels
        outAbc.abcC = (int)(glyphMetrics.rightSideBearing * designToPixels);  // Can be negative (italics)

        // Fill TEXTMETRIC structure
        outTm.tmHeight = (LONG)((fontMetrics.ascent + fontMetrics.descent) * designToPixels + 0.5f);
        outTm.tmAscent = (LONG)(fontMetrics.ascent * designToPixels + 0.5f);
        outTm.tmDescent = (LONG)(fontMetrics.descent * designToPixels + 0.5f);
        outTm.tmExternalLeading = (LONG)(fontMetrics.lineGap * designToPixels + 0.5f);
        outTm.tmAveCharWidth = (LONG)(advanceWidthPixels + 0.5f);

        // Output advance width with full float precision for proper spacing
        outAdvanceWidth = advanceWidthPixels;

        // Create glyph run for analysis
        DWRITE_GLYPH_RUN glyphRun = {};
        glyphRun.fontFace = fontFace;
        glyphRun.fontEmSize = actualFontSize;
        glyphRun.glyphCount = 1;
        glyphRun.glyphIndices = &glyphIndex;

        // Create custom rendering params for enhanced quality
        // Custom rendering params for high-quality text:
        // - Gamma: 1.8 (slightly darker for better contrast)
        // - Enhanced contrast: 0.5 (more visible anti-aliasing)
        // - ClearType level: 1.0 (full subpixel rendering)
        // - Rendering mode: Natural Symmetric (y-axis AA)
        IDWriteRenderingParams* renderingParams = nullptr;
        m_dwriteFactory->CreateCustomRenderingParams(
            1.8f,   // gamma (darker = bolder text)
            0.5f,   // enhancedContrast
            1.0f,   // clearTypeLevel (1.0 = full ClearType)
            DWRITE_PIXEL_GEOMETRY_RGB,
            DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,  // Y-axis AA
            &renderingParams);

        // Create glyph run analysis for ClearType (3x1 subpixel)
        IDWriteGlyphRunAnalysis* glyphAnalysis = nullptr;
        HRESULT hr = m_dwriteFactory->CreateGlyphRunAnalysis(
            &glyphRun,
            1.0f,  // pixelsPerDip
            nullptr,  // transform
            DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,
            DWRITE_MEASURING_MODE_NATURAL,
            0.0f, 0.0f,  // baselineOrigin
            &glyphAnalysis);

        if (FAILED(hr)) {
            if (renderingParams) renderingParams->Release();
            fontFace->Release();
            font->Release();
            fontFamily->Release();
            fontCollection->Release();
            textFormat->Release();
            outWidth = outHeight = 0;
            return;
        }

        // Get texture bounds for ClearType (RGB subpixel)
        RECT textureBounds;
        glyphAnalysis->GetAlphaTextureBounds(DWRITE_TEXTURE_CLEARTYPE_3x1, &textureBounds);

        int glyphWidth = textureBounds.right - textureBounds.left;
        int glyphHeight = textureBounds.bottom - textureBounds.top;

        // Store texture bounds offset (relative to glyph origin at baseline)
        outBoundsLeft = textureBounds.left;
        outBoundsTop = textureBounds.top;

        if (glyphWidth <= 0 || glyphHeight <= 0) {
            // Empty glyph (e.g., space)
            glyphAnalysis->Release();
            if (renderingParams) renderingParams->Release();
            fontFace->Release();
            font->Release();
            fontFamily->Release();
            fontCollection->Release();
            textFormat->Release();
            outWidth = 1;
            outHeight = 1;
            if (outDataSize >= 2) {
                outData[0] = 0;  // R = outline
                outData[1] = 0;  // G = text
            }
            return;
        }

        // Add outline padding
        int outlinePadding = (int)(actualOutline + 0.5f);
        int renderWidth = glyphWidth + outlinePadding * 2;
        int renderHeight = glyphHeight + outlinePadding * 2;

        // Check scratch buffer size (3 bytes per pixel for ClearType RGB)
        size_t clearTypeSize = (size_t)glyphWidth * glyphHeight * 3;
        size_t renderPixels = (size_t)renderWidth * renderHeight;
        if (renderPixels > GLYPH_SCRATCH_SIZE || clearTypeSize > GLYPH_SCRATCH_SIZE) {
            glyphAnalysis->Release();
            if (renderingParams) renderingParams->Release();
            fontFace->Release();
            font->Release();
            fontFamily->Release();
            fontCollection->Release();
            textFormat->Release();
            outWidth = outHeight = 0;
            return;
        }

        // Get ClearType alpha texture (RGB, 3 bytes per pixel)
        // Use scratch[2] for ClearType/grayscale data (will be reused for dilation later)
        uint8_t* alphaTextureData = m_glyphScratch[2];
        bool isClearType = true;
        hr = glyphAnalysis->CreateAlphaTexture(DWRITE_TEXTURE_CLEARTYPE_3x1,
            &textureBounds, alphaTextureData, (UINT32)clearTypeSize);

        if (FAILED(hr)) {
            // Fallback to grayscale if ClearType fails
            isClearType = false;
            glyphAnalysis->GetAlphaTextureBounds(DWRITE_TEXTURE_ALIASED_1x1, &textureBounds);
            glyphWidth = textureBounds.right - textureBounds.left;
            glyphHeight = textureBounds.bottom - textureBounds.top;
            renderWidth = glyphWidth + outlinePadding * 2;
            renderHeight = glyphHeight + outlinePadding * 2;
            renderPixels = (size_t)renderWidth * renderHeight;
            if (glyphWidth > 0 && glyphHeight > 0) {
                glyphAnalysis->CreateAlphaTexture(DWRITE_TEXTURE_ALIASED_1x1,
                    &textureBounds, alphaTextureData, (UINT32)(glyphWidth * glyphHeight));
            }
        }

        glyphAnalysis->Release();

        // Scratch buffers for processing
        uint8_t* textData = m_glyphScratch[0];
        uint8_t* outlineData = m_glyphScratch[1];
        // Note: m_glyphScratch[2] is used above, but will be reused for tempData after conversion

        // Convert to grayscale with stem darkening
        // Stem darkening: embolden small text to compensate for gamma-correct blending
        float stemDarken = 0.0f;
        if (actualFontSize < 24.0f) {
            // Progressive darkening: more for smaller text
            // Range: 0.3 at 8px down to 0 at 24px
            stemDarken = 0.3f * (1.0f - (actualFontSize - 8.0f) / 16.0f);
            if (stemDarken < 0.0f) stemDarken = 0.0f;
        }

        memset(textData, 0, renderPixels);
        for (int y = 0; y < glyphHeight; y++) {
            for (int x = 0; x < glyphWidth; x++) {
                int dstIdx = (y + outlinePadding) * renderWidth + (x + outlinePadding);
                float alpha;

                if (isClearType) {
                    // ClearType: RGB coverage values (3 bytes per pixel)
                    int srcIdx = (y * glyphWidth + x) * 3;
                    float r = alphaTextureData[srcIdx + 0] / 255.0f;
                    float g = alphaTextureData[srcIdx + 1] / 255.0f;
                    float b = alphaTextureData[srcIdx + 2] / 255.0f;
                    // Average RGB for grayscale coverage
                    alpha = (r + g + b) / 3.0f;
                } else {
                    // Grayscale: single alpha value (1 byte per pixel)
                    int srcIdx = y * glyphWidth + x;
                    alpha = alphaTextureData[srcIdx] / 255.0f;
                }

                // Apply stem darkening (boost alpha for small text)
                if (stemDarken > 0.0f && alpha > 0.0f) {
                    alpha = alpha + stemDarken * (1.0f - alpha);
                    if (alpha > 1.0f) alpha = 1.0f;
                }

                textData[dstIdx] = (uint8_t)(alpha * 255.0f + 0.5f);
            }
        }

        // Now safe to reuse scratch[2] for dilation temp buffer
        uint8_t* tempData = m_glyphScratch[2];

        // Generate outline via separable dilation
        memset(outlineData, 0, renderPixels);
        if (actualOutline > 0.0f) {
            int dilateRadius = outlinePadding;
            memset(tempData, 0, renderPixels);

            // Pass 1: Horizontal max
            for (int y = 0; y < renderHeight; y++) {
                for (int x = 0; x < renderWidth; x++) {
                    uint8_t maxVal = 0;
                    int xStart = (std::max)(0, x - dilateRadius);
                    int xEnd = (std::min)(renderWidth - 1, x + dilateRadius);
                    for (int sx = xStart; sx <= xEnd; sx++) {
                        maxVal = (std::max)(maxVal, textData[y * renderWidth + sx]);
                    }
                    tempData[y * renderWidth + x] = maxVal;
                }
            }

            // Pass 2: Vertical max
            for (int y = 0; y < renderHeight; y++) {
                int yStart = (std::max)(0, y - dilateRadius);
                int yEnd = (std::min)(renderHeight - 1, y + dilateRadius);
                for (int x = 0; x < renderWidth; x++) {
                    uint8_t maxVal = 0;
                    for (int sy = yStart; sy <= yEnd; sy++) {
                        maxVal = (std::max)(maxVal, tempData[sy * renderWidth + x]);
                    }
                    outlineData[y * renderWidth + x] = maxVal;
                }
            }
        }

        // Output size (no supersampling needed - DirectWrite already provides high quality)
        outWidth = renderWidth;
        outHeight = renderHeight;
        size_t requiredOutSize = (size_t)outWidth * outHeight * 2;
        if (requiredOutSize > outDataSize) {
            if (renderingParams) renderingParams->Release();
            fontFace->Release();
            font->Release();
            fontFamily->Release();
            fontCollection->Release();
            textFormat->Release();
            outWidth = outHeight = 0;
            return;
        }

        // Precompute gamma LUTs (static, computed once)
        static float srgbToLinear[256] = { 0 };
        static float linearToSrgb[256] = { 0 };
        static bool lutsInitialized = false;
        if (!lutsInitialized) {
            const float gamma = 2.2f;
            const float invGamma = 1.0f / gamma;
            for (int i = 0; i < 256; i++) {
                float v = i / 255.0f;
                srgbToLinear[i] = powf(v, gamma);
                linearToSrgb[i] = powf(v, invGamma);
            }
            lutsInitialized = true;
        }

        // Copy to output with gamma correction
        for (int y = 0; y < outHeight; y++) {
            for (int x = 0; x < outWidth; x++) {
                int srcIdx = y * renderWidth + x;
                int dstIdx = (y * outWidth + x) * 2;

                // Convert through gamma LUT for proper blending weight
                uint8_t textVal = textData[srcIdx];
                uint8_t outlineVal = outlineData[srcIdx];

                // Apply gamma correction for sRGB display
                float textLinear = srgbToLinear[textVal];
                float outlineLinear = srgbToLinear[outlineVal];

                outData[dstIdx + 0] = (uint8_t)(linearToSrgb[(int)(outlineLinear * 255.0f + 0.5f)] * 255.0f + 0.5f);
                outData[dstIdx + 1] = (uint8_t)(linearToSrgb[(int)(textLinear * 255.0f + 0.5f)] * 255.0f + 0.5f);
            }
        }

        // Cleanup
        if (renderingParams) renderingParams->Release();
        fontFace->Release();
        font->Release();
        fontFamily->Release();
        fontCollection->Release();
        textFormat->Release();
    }

    // Check if codepoint is an emoji or symbol that needs special font
    inline bool IsEmojiCodepoint(uint32_t cp) {
        // Common emoji ranges
        if (cp >= 0x1F600 && cp <= 0x1F64F) return true;  // Emoticons
        if (cp >= 0x1F300 && cp <= 0x1F5FF) return true;  // Misc Symbols and Pictographs
        if (cp >= 0x1F680 && cp <= 0x1F6FF) return true;  // Transport and Map
        if (cp >= 0x1F700 && cp <= 0x1F77F) return true;  // Alchemical Symbols
        if (cp >= 0x1F780 && cp <= 0x1F7FF) return true;  // Geometric Shapes Extended
        if (cp >= 0x1F800 && cp <= 0x1F8FF) return true;  // Supplemental Arrows-C
        if (cp >= 0x1F900 && cp <= 0x1F9FF) return true;  // Supplemental Symbols and Pictographs
        if (cp >= 0x1FA00 && cp <= 0x1FA6F) return true;  // Chess Symbols
        if (cp >= 0x1FA70 && cp <= 0x1FAFF) return true;  // Symbols and Pictographs Extended-A
        if (cp >= 0x2600 && cp <= 0x26FF) return true;    // Misc symbols
        if (cp >= 0x2700 && cp <= 0x27BF) return true;    // Dingbats
        if (cp >= 0x231A && cp <= 0x231B) return true;    // Watch, Hourglass
        if (cp >= 0x23E9 && cp <= 0x23F3) return true;    // Media control symbols
        if (cp >= 0x23F8 && cp <= 0x23FA) return true;    // More media controls
        if (cp >= 0x25AA && cp <= 0x25AB) return true;    // Squares
        if (cp >= 0x25B6 && cp <= 0x25C0) return true;    // Triangles
        if (cp >= 0x25FB && cp <= 0x25FE) return true;    // More squares
        if (cp >= 0x2614 && cp <= 0x2615) return true;    // Umbrella, Hot beverage
        if (cp >= 0x2648 && cp <= 0x2653) return true;    // Zodiac
        if (cp >= 0x267F && cp <= 0x267F) return true;    // Wheelchair
        if (cp >= 0x2693 && cp <= 0x2693) return true;    // Anchor
        if (cp >= 0x26A1 && cp <= 0x26A1) return true;    // High voltage
        if (cp >= 0x26AA && cp <= 0x26AB) return true;    // Circles
        if (cp >= 0x26BD && cp <= 0x26BE) return true;    // Soccer, Baseball
        if (cp >= 0x26C4 && cp <= 0x26C5) return true;    // Snowman, Sun
        if (cp >= 0x26CE && cp <= 0x26CE) return true;    // Ophiuchus
        if (cp >= 0x26D4 && cp <= 0x26D4) return true;    // No entry
        if (cp >= 0x26EA && cp <= 0x26EA) return true;    // Church
        if (cp >= 0x26F2 && cp <= 0x26F3) return true;    // Fountain, Golf
        if (cp >= 0x26F5 && cp <= 0x26F5) return true;    // Sailboat
        if (cp >= 0x26FA && cp <= 0x26FA) return true;    // Tent
        if (cp >= 0x26FD && cp <= 0x26FD) return true;    // Fuel pump
        if (cp >= 0x2702 && cp <= 0x2702) return true;    // Scissors
        if (cp >= 0x2705 && cp <= 0x2705) return true;    // Check mark
        if (cp >= 0x2708 && cp <= 0x270D) return true;    // Airplane to Writing hand
        if (cp >= 0x270F && cp <= 0x270F) return true;    // Pencil
        if (cp >= 0x2712 && cp <= 0x2712) return true;    // Black nib
        if (cp >= 0x2714 && cp <= 0x2714) return true;    // Check mark
        if (cp >= 0x2716 && cp <= 0x2716) return true;    // X mark
        if (cp >= 0x271D && cp <= 0x271D) return true;    // Latin cross
        if (cp >= 0x2721 && cp <= 0x2721) return true;    // Star of David
        if (cp >= 0x2728 && cp <= 0x2728) return true;    // Sparkles
        if (cp >= 0x2733 && cp <= 0x2734) return true;    // Eight spoked asterisk
        if (cp >= 0x2744 && cp <= 0x2744) return true;    // Snowflake
        if (cp >= 0x2747 && cp <= 0x2747) return true;    // Sparkle
        if (cp >= 0x274C && cp <= 0x274C) return true;    // Cross mark
        if (cp >= 0x274E && cp <= 0x274E) return true;    // Cross mark
        if (cp >= 0x2753 && cp <= 0x2755) return true;    // Question marks
        if (cp >= 0x2757 && cp <= 0x2757) return true;    // Exclamation mark
        if (cp >= 0x2763 && cp <= 0x2764) return true;    // Heart exclamation, Heart
        if (cp >= 0x2795 && cp <= 0x2797) return true;    // Plus, Minus, Divide
        if (cp >= 0x27A1 && cp <= 0x27A1) return true;    // Right arrow
        if (cp >= 0x27B0 && cp <= 0x27B0) return true;    // Curly loop
        if (cp >= 0x27BF && cp <= 0x27BF) return true;    // Double curly loop
        if (cp >= 0x2934 && cp <= 0x2935) return true;    // Arrows
        if (cp >= 0x2B05 && cp <= 0x2B07) return true;    // Arrows
        if (cp >= 0x2B1B && cp <= 0x2B1C) return true;    // Squares
        if (cp >= 0x2B50 && cp <= 0x2B50) return true;    // Star
        if (cp >= 0x2B55 && cp <= 0x2B55) return true;    // Circle
        if (cp >= 0x3030 && cp <= 0x3030) return true;    // Wavy dash
        if (cp >= 0x303D && cp <= 0x303D) return true;    // Part alternation mark
        if (cp >= 0x3297 && cp <= 0x3297) return true;    // Circled Ideograph Congratulation
        if (cp >= 0x3299 && cp <= 0x3299) return true;    // Circled Ideograph Secret
        return false;
    }

    inline Context::GlyphInfo* Context::GetOrCreateGlyph(const char* fontName, float fontSize, uint32_t charCode, float outlineThickness) {
        // Check if this is an emoji that needs special font
        bool isEmoji = IsEmojiCodepoint(charCode);
        const char* effectiveFont = isEmoji ? "Segoe UI Emoji" : fontName;

        // Quantize fontSize and outline thickness to 0.25px increments (multiply by 4)
        int quantizedFontSize = (int)(fontSize * 4.0f + 0.5f);
        int quantizedOutline = (int)(outlineThickness * 4.0f + 0.5f);

        // FAST PATH: Check ASCII cache if font params match (avoids string allocation/hashing)
        // Note: ASCII chars never use emoji font, so we can use fontName directly
        if (charCode < 128) {
            FastGlyphCache& fc = m_fastGlyphCache;
            if (fc.cachedFontSize == quantizedFontSize && fc.cachedOutline == quantizedOutline &&
                fc.FontMatches(fontName)) {
                GlyphInfo* cached = fc.glyphTable[charCode];
                if (cached) return cached;  // Ultra-fast cache hit
            }
            else {
                // Font params changed - invalidate fast cache
                fc.cachedFontPtr = fontName;  // Store pointer for fast comparison
                fc.cachedFontName = fontName; // Store string for fallback comparison
                fc.cachedFontSize = quantizedFontSize;
                fc.cachedOutline = quantizedOutline;
                memset(fc.glyphTable, 0, sizeof(fc.glyphTable));
            }
        }

        // Use effective font (emoji font for emoji codepoints) in the cache key
        GlyphKey key = { effectiveFont, quantizedFontSize, charCode, quantizedOutline };

        auto it = m_atlas.glyphs.find(key);
        if (it != m_atlas.glyphs.end()) {
            // Populate fast cache for ASCII
            if (charCode < 128) {
                m_fastGlyphCache.glyphTable[charCode] = &it->second;
            }
            return &it->second;  // Cache hit
        }

        // Cache miss: rasterize and add to atlas (uses m_glyphScratch[3] for output)
        int glyphWidth, glyphHeight;
        int boundsLeft, boundsTop;  // Texture bounds offset from glyph origin
        float advanceWidth;  // Precise advance width for proper spacing
        ABC abc;
        TEXTMETRICA tm;
        uint8_t* glyphData = m_glyphScratch[3];  // Pre-allocated output buffer
        RasterizeGlyph(key, glyphWidth, glyphHeight, glyphData, GLYPH_SCRATCH_SIZE, abc, tm, boundsLeft, boundsTop, advanceWidth);

        if (glyphWidth == 0 || glyphHeight == 0) {
            return nullptr;  // Glyph rasterization failed
        }

        // Pack into atlas
        int atlasX, atlasY;
        if (!m_atlas.packer.Pack(glyphWidth, glyphHeight, atlasX, atlasY)) {
            return nullptr;  // Atlas full (shouldn't happen with 8192x8192)
        }

        // Copy to CPU atlas data (R8G8 format - 2 bytes per pixel)
        for (int y = 0; y < glyphHeight; y++) {
            for (int x = 0; x < glyphWidth; x++) {
                int atlasIdx = ((atlasY + y) * m_atlas.atlasSize + (atlasX + x)) * 2;
                int glyphIdx = (y * glyphWidth + x) * 2;
                m_atlas.cpuData[atlasIdx + 0] = glyphData[glyphIdx + 0];  // R = outline
                m_atlas.cpuData[atlasIdx + 1] = glyphData[glyphIdx + 1];  // G = text
            }
        }
        m_atlas.needsUpload = true;

        // Store glyph info (we already have abc and tm from above)
        GlyphInfo glyph;
        glyph.u0 = (float)atlasX / m_atlas.atlasSize;
        glyph.v0 = (float)atlasY / m_atlas.atlasSize;
        glyph.u1 = (float)(atlasX + glyphWidth) / m_atlas.atlasSize;
        glyph.v1 = (float)(atlasY + glyphHeight) / m_atlas.atlasSize;
        glyph.width = (float)glyphWidth;
        glyph.height = (float)glyphHeight;

        // Glyph positioning metrics:
        // Note: key.outlineThickness is stored as value*4, convert back to actual pixels
        float actualOutlinePixels = key.outlineThickness * 0.25f;

        // bearingX: horizontal offset from cursor to left edge of bitmap
        // boundsLeft is the offset from origin to glyph pixels, minus outline padding for full bitmap
        glyph.bearingX = (float)boundsLeft - actualOutlinePixels;

        // bearingY: vertical offset from text top (y parameter) to bitmap top
        // y (text top) + ascent = baseline
        // bitmap top = baseline + boundsTop - outlinePadding
        // So: bitmap top = y + ascent + boundsTop - outlinePadding
        // We want: bitmap_y = y - bearingY, so: bearingY = -ascent - boundsTop + outlinePadding
        glyph.bearingY = -(float)tm.tmAscent - (float)boundsTop + actualOutlinePixels;

        // advanceX: use the precise float advance width from DirectWrite
        // This avoids rounding errors that cause letter spacing issues
        glyph.advanceX = advanceWidth;

        // lineHeight: font line height for MeasureTextHeight (ascent + descent)
        glyph.lineHeight = (float)tm.tmHeight;

        m_atlas.glyphs[key] = glyph;
        GlyphInfo* result = &m_atlas.glyphs[key];

        // Populate fast cache for ASCII
        if (charCode < 128) {
            m_fastGlyphCache.glyphTable[charCode] = result;
        }

        return result;
    }

    // ============================================================================
    // DRAWING FUNCTIONS - Write UnifiedVertex directly to persistent mapped buffer
    // ============================================================================

    // Helper: Pack primitive type (0=shape, 1=text) with current clip rect index
    // Format: [8 bits: primitive type][4 bits: clip index][20 bits: reserved]
    // Uses the current active clip index from the stack (0 if no clip active)
#define PACK_PARAMS(primType) ((primType) | ((uint32_t)(m_clipStackDepth > 0 ? m_clipIndexStack[m_clipStackDepth - 1] : 0) << 8))

    __forceinline void Context::DrawRect(float x, float y, float w, float h, Color color) {
        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;  // Overflow check

        UnifiedVertex* __restrict v = frame.persistentMap + frame.writeOffset;
        const uint32_t c = color.Pack();
        const uint32_t params = PACK_PARAMS(0);  // Shape primitive with clip index

        // Pre-compute corners (compiler may not optimize repeated x+w, y+h)
        const float x1 = x + w;
        const float y1 = y + h;

        // Write 6 vertices (2 triangles) for rectangle - no AA for filled rects
        v[0] = { x,  y,  0, 0, c, 0, params };
        v[1] = { x1, y,  0, 0, c, 0, params };
        v[2] = { x1, y1, 0, 0, c, 0, params };
        v[3] = { x,  y,  0, 0, c, 0, params };
        v[4] = { x1, y1, 0, 0, c, 0, params };
        v[5] = { x,  y1, 0, 0, c, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawRectOutline(float x, float y, float w, float h, float thickness, Color color) {
        DrawRect(x, y, w, thickness, color);                      // Top
        DrawRect(x, y + h - thickness, w, thickness, color);      // Bottom
        DrawRect(x, y, thickness, h, color);                      // Left
        DrawRect(x + w - thickness, y, thickness, h, color);      // Right
    }

    __forceinline void Context::DrawLine(float x0, float y0, float x1, float y1, float thickness, Color color) {
        const float dx = x1 - x0;
        const float dy = y1 - y0;
        const float lenSq = dx * dx + dy * dy;
        if (lenSq < 0.000001f) return;

        // Fast reciprocal length using rsqrt intrinsic when available
        const float rcpLen = 1.0f / sqrtf(lenSq);
        float nx = -dy * rcpLen;
        float ny = dx * rcpLen;

        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);  // Shape primitive with clip index
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA && thickness > 1.5f) {
            // Coverage-based AA for thick lines: solid core + AA fringes on both sides
            if (frame.writeOffset + 18 > MAX_VERTICES) return;

            const float aaBorder = 1.0f;
            float halfThickness = thickness * 0.5f;
            float outerHalf = halfThickness + aaBorder;
            const float solidDist = 0.0f;  // Fully opaque

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            // Top AA strip (2 tris) - fades from solid to transparent
            v[0] = { x0 + nx * halfThickness, y0 + ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[1] = { x0 + nx * outerHalf, y0 + ny * outerHalf, 1.0f, aaFlag, c, 0, params };
            v[2] = { x1 + nx * outerHalf, y1 + ny * outerHalf, 1.0f, aaFlag, c, 0, params };
            v[3] = { x0 + nx * halfThickness, y0 + ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[4] = { x1 + nx * outerHalf, y1 + ny * outerHalf, 1.0f, aaFlag, c, 0, params };
            v[5] = { x1 + nx * halfThickness, y1 + ny * halfThickness, solidDist, aaFlag, c, 0, params };

            // Solid middle quad (2 tris) - fully opaque
            v[6] = { x0 - nx * halfThickness, y0 - ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[7] = { x0 + nx * halfThickness, y0 + ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[8] = { x1 + nx * halfThickness, y1 + ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[9] = { x0 - nx * halfThickness, y0 - ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[10] = { x1 + nx * halfThickness, y1 + ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[11] = { x1 - nx * halfThickness, y1 - ny * halfThickness, solidDist, aaFlag, c, 0, params };

            // Bottom AA strip (2 tris) - fades from solid to transparent
            v[12] = { x1 - nx * halfThickness, y1 - ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[13] = { x1 - nx * outerHalf, y1 - ny * outerHalf, 1.0f, aaFlag, c, 0, params };
            v[14] = { x0 - nx * outerHalf, y0 - ny * outerHalf, 1.0f, aaFlag, c, 0, params };
            v[15] = { x1 - nx * halfThickness, y1 - ny * halfThickness, solidDist, aaFlag, c, 0, params };
            v[16] = { x0 - nx * outerHalf, y0 - ny * outerHalf, 1.0f, aaFlag, c, 0, params };
            v[17] = { x0 - nx * halfThickness, y0 - ny * halfThickness, solidDist, aaFlag, c, 0, params };

            frame.writeOffset += 18;
        }
        else if (m_shapeAA) {
            // Thin line AA: use same 3-strip approach as thick lines for smooth edges
            // This gives proper gradient from solid center to transparent edges
            if (frame.writeOffset + 18 > MAX_VERTICES) return;

            // For thin lines, use minimum 1px core + 0.75px AA fringe on each side
            const float aaBorder = 0.75f;
            float halfCore = thickness * 0.5f;
            float halfOuter = halfCore + aaBorder;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            // Top AA strip - fades from solid (center) to transparent (edge)
            v[0] = { x0 + nx * halfCore, y0 + ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[1] = { x0 + nx * halfOuter, y0 + ny * halfOuter, 1.0f, aaFlag, c, 0, params };
            v[2] = { x1 + nx * halfOuter, y1 + ny * halfOuter, 1.0f, aaFlag, c, 0, params };
            v[3] = { x0 + nx * halfCore, y0 + ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[4] = { x1 + nx * halfOuter, y1 + ny * halfOuter, 1.0f, aaFlag, c, 0, params };
            v[5] = { x1 + nx * halfCore, y1 + ny * halfCore, 0.0f, aaFlag, c, 0, params };

            // Solid center quad
            v[6] = { x0 - nx * halfCore, y0 - ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[7] = { x0 + nx * halfCore, y0 + ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[8] = { x1 + nx * halfCore, y1 + ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[9] = { x0 - nx * halfCore, y0 - ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[10] = { x1 + nx * halfCore, y1 + ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[11] = { x1 - nx * halfCore, y1 - ny * halfCore, 0.0f, aaFlag, c, 0, params };

            // Bottom AA strip - fades from solid (center) to transparent (edge)
            v[12] = { x1 - nx * halfCore, y1 - ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[13] = { x1 - nx * halfOuter, y1 - ny * halfOuter, 1.0f, aaFlag, c, 0, params };
            v[14] = { x0 - nx * halfOuter, y0 - ny * halfOuter, 1.0f, aaFlag, c, 0, params };
            v[15] = { x1 - nx * halfCore, y1 - ny * halfCore, 0.0f, aaFlag, c, 0, params };
            v[16] = { x0 - nx * halfOuter, y0 - ny * halfOuter, 1.0f, aaFlag, c, 0, params };
            v[17] = { x0 - nx * halfCore, y0 - ny * halfCore, 0.0f, aaFlag, c, 0, params };

            frame.writeOffset += 18;
        }
        else {
            // No AA: Simple quad
            if (frame.writeOffset + 6 > MAX_VERTICES) return;

            float halfThickness = thickness * 0.5f;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            v[0] = { x0 + nx * halfThickness, y0 + ny * halfThickness, 1.0f, 0.0f, c, 0, params };
            v[1] = { x1 + nx * halfThickness, y1 + ny * halfThickness, 1.0f, 0.0f, c, 0, params };
            v[2] = { x1 - nx * halfThickness, y1 - ny * halfThickness, 1.0f, 0.0f, c, 0, params };
            v[3] = { x0 + nx * halfThickness, y0 + ny * halfThickness, 1.0f, 0.0f, c, 0, params };
            v[4] = { x1 - nx * halfThickness, y1 - ny * halfThickness, 1.0f, 0.0f, c, 0, params };
            v[5] = { x0 - nx * halfThickness, y0 - ny * halfThickness, 1.0f, 0.0f, c, 0, params };

            frame.writeOffset += 6;
        }
    }

    inline void Context::DrawCircle(float x, float y, float radius, Color color, int segments) {
        // Auto-calculate segments for smooth circles based on radius
        if (segments == 32) {
            float circumference = TAU * radius;
            segments = (std::max)(24, (std::min)(96, (int)(circumference / 2.0f)));
        }

        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);

        // Initialize lookup table (cached if same segment count)
        SinCosLUT::Init(segments);

        if (m_shapeAA) {
            // AA circle: solid core + thin 1px AA fringe at edge
            const float aaBorder = 1.0f;
            const float innerRadius = radius - aaBorder;

            if (innerRadius <= 0) {
                // Very small circle - just draw with edge AA
                if (frame.writeOffset + segments * 3 > MAX_VERTICES) return;
                UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
                float cos0 = 1.0f, sin0 = 0.0f;
                for (int i = 0; i < segments; i++) {
                    float cos1 = SinCosLUT::s_cos[i + 1], sin1 = SinCosLUT::s_sin[i + 1];
                    v[0] = { x, y, 0.0f, 1.0f, c, 0, params };
                    v[1] = { x + cos0 * radius, y + sin0 * radius, 1.0f, 1.0f, c, 0, params };
                    v[2] = { x + cos1 * radius, y + sin1 * radius, 1.0f, 1.0f, c, 0, params };
                    v += 3;
                    cos0 = cos1; sin0 = sin1;
                }
                frame.writeOffset += segments * 3;
                return;
            }

            // Solid inner circle + AA fringe ring
            if (frame.writeOffset + segments * 9 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            float cos0 = 1.0f, sin0 = 0.0f;

            for (int i = 0; i < segments; i++) {
                float cos1 = SinCosLUT::s_cos[i + 1], sin1 = SinCosLUT::s_sin[i + 1];

                // Solid inner triangle (no AA)
                v[0] = { x, y, 0.0f, 0.0f, c, 0, params };
                v[1] = { x + cos0 * innerRadius, y + sin0 * innerRadius, 0.0f, 0.0f, c, 0, params };
                v[2] = { x + cos1 * innerRadius, y + sin1 * innerRadius, 0.0f, 0.0f, c, 0, params };

                // AA fringe ring: inner edge solid (0.85), outer edge fades (1.0)
                v[3] = { x + cos0 * innerRadius, y + sin0 * innerRadius, 0.85f, 1.0f, c, 0, params };
                v[4] = { x + cos0 * radius, y + sin0 * radius, 1.0f, 1.0f, c, 0, params };
                v[5] = { x + cos1 * innerRadius, y + sin1 * innerRadius, 0.85f, 1.0f, c, 0, params };

                v[6] = { x + cos1 * innerRadius, y + sin1 * innerRadius, 0.85f, 1.0f, c, 0, params };
                v[7] = { x + cos0 * radius, y + sin0 * radius, 1.0f, 1.0f, c, 0, params };
                v[8] = { x + cos1 * radius, y + sin1 * radius, 1.0f, 1.0f, c, 0, params };

                v += 9;
                cos0 = cos1; sin0 = sin1;
            }
            frame.writeOffset += segments * 9;
        }
        else {
            // No AA - simple triangle fan
            if (frame.writeOffset + segments * 3 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            float cos0 = 1.0f, sin0 = 0.0f;
            for (int i = 0; i < segments; i++) {
                float cos1 = SinCosLUT::s_cos[i + 1], sin1 = SinCosLUT::s_sin[i + 1];
                v[0] = { x, y, 0.0f, 0.0f, c, 0, params };
                v[1] = { x + cos0 * radius, y + sin0 * radius, 0.0f, 0.0f, c, 0, params };
                v[2] = { x + cos1 * radius, y + sin1 * radius, 0.0f, 0.0f, c, 0, params };
                v += 3;
                cos0 = cos1; sin0 = sin1;
            }
            frame.writeOffset += segments * 3;
        }
    }

    inline void Context::DrawCircleOutline(float x, float y, float radius, float thickness, Color color, int segments) {
        // Auto-calculate segments for smooth circles based on radius
        if (segments == 32) {
            float circumference = TAU * radius;
            segments = (std::max)(24, (std::min)(96, (int)(circumference / 2.0f)));
        }

        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        // Initialize lookup table (cached if same segment count)
        SinCosLUT::Init(segments);

        if (m_shapeAA && thickness > 1.5f) {
            // Coverage-based AA for thick outlines: solid core + AA fringes
            if (frame.writeOffset + segments * 18 > MAX_VERTICES) return;

            const float aaBorder = 1.0f;
            const float innerRadius = radius - thickness * 0.5f;
            const float outerRadius = radius + thickness * 0.5f;
            const float innerAARadius = innerRadius - aaBorder;
            const float outerAARadius = outerRadius + aaBorder;
            const float solidDist = 0.0f;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            float cos0 = 1.0f, sin0 = 0.0f;

            for (int i = 0; i < segments; i++) {
                float cos1 = SinCosLUT::s_cos[i + 1], sin1 = SinCosLUT::s_sin[i + 1];

                float x0ia = x + cos0 * innerAARadius, y0ia = y + sin0 * innerAARadius;
                float x1ia = x + cos1 * innerAARadius, y1ia = y + sin1 * innerAARadius;
                float x0i = x + cos0 * innerRadius, y0i = y + sin0 * innerRadius;
                float x1i = x + cos1 * innerRadius, y1i = y + sin1 * innerRadius;
                float x0o = x + cos0 * outerRadius, y0o = y + sin0 * outerRadius;
                float x1o = x + cos1 * outerRadius, y1o = y + sin1 * outerRadius;
                float x0oa = x + cos0 * outerAARadius, y0oa = y + sin0 * outerAARadius;
                float x1oa = x + cos1 * outerAARadius, y1oa = y + sin1 * outerAARadius;

                v[0] = { x0ia, y0ia, 1.0f, aaFlag, c, 0, params };
                v[1] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[2] = { x1i, y1i, solidDist, aaFlag, c, 0, params };
                v[3] = { x0ia, y0ia, 1.0f, aaFlag, c, 0, params };
                v[4] = { x1i, y1i, solidDist, aaFlag, c, 0, params };
                v[5] = { x1ia, y1ia, 1.0f, aaFlag, c, 0, params };

                v[6] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[7] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[8] = { x1o, y1o, solidDist, aaFlag, c, 0, params };
                v[9] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[10] = { x1o, y1o, solidDist, aaFlag, c, 0, params };
                v[11] = { x1i, y1i, solidDist, aaFlag, c, 0, params };

                v[12] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[13] = { x0oa, y0oa, 1.0f, aaFlag, c, 0, params };
                v[14] = { x1oa, y1oa, 1.0f, aaFlag, c, 0, params };
                v[15] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[16] = { x1oa, y1oa, 1.0f, aaFlag, c, 0, params };
                v[17] = { x1o, y1o, solidDist, aaFlag, c, 0, params };

                v += 18;
                cos0 = cos1; sin0 = sin1;
            }
            frame.writeOffset += segments * 18;
        }
        else if (m_shapeAA) {
            // Thin outline AA
            if (frame.writeOffset + segments * 18 > MAX_VERTICES) return;

            const float aaBorder = 0.75f;
            float halfCore = thickness * 0.5f;
            float halfOuter = halfCore + aaBorder;
            const float innerAARadius = radius - halfOuter;
            const float innerRadius = radius - halfCore;
            const float outerRadius = radius + halfCore;
            const float outerAARadius = radius + halfOuter;
            const float solidDist = 0.0f;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            float cos0 = 1.0f, sin0 = 0.0f;

            for (int i = 0; i < segments; i++) {
                float cos1 = SinCosLUT::s_cos[i + 1], sin1 = SinCosLUT::s_sin[i + 1];

                float x0ia = x + cos0 * innerAARadius, y0ia = y + sin0 * innerAARadius;
                float x1ia = x + cos1 * innerAARadius, y1ia = y + sin1 * innerAARadius;
                float x0i = x + cos0 * innerRadius, y0i = y + sin0 * innerRadius;
                float x1i = x + cos1 * innerRadius, y1i = y + sin1 * innerRadius;
                float x0o = x + cos0 * outerRadius, y0o = y + sin0 * outerRadius;
                float x1o = x + cos1 * outerRadius, y1o = y + sin1 * outerRadius;
                float x0oa = x + cos0 * outerAARadius, y0oa = y + sin0 * outerAARadius;
                float x1oa = x + cos1 * outerAARadius, y1oa = y + sin1 * outerAARadius;

                v[0] = { x0ia, y0ia, 1.0f, aaFlag, c, 0, params };
                v[1] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[2] = { x1i, y1i, solidDist, aaFlag, c, 0, params };
                v[3] = { x0ia, y0ia, 1.0f, aaFlag, c, 0, params };
                v[4] = { x1i, y1i, solidDist, aaFlag, c, 0, params };
                v[5] = { x1ia, y1ia, 1.0f, aaFlag, c, 0, params };

                v[6] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[7] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[8] = { x1o, y1o, solidDist, aaFlag, c, 0, params };
                v[9] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[10] = { x1o, y1o, solidDist, aaFlag, c, 0, params };
                v[11] = { x1i, y1i, solidDist, aaFlag, c, 0, params };

                v[12] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[13] = { x0oa, y0oa, 1.0f, aaFlag, c, 0, params };
                v[14] = { x1oa, y1oa, 1.0f, aaFlag, c, 0, params };
                v[15] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[16] = { x1oa, y1oa, 1.0f, aaFlag, c, 0, params };
                v[17] = { x1o, y1o, solidDist, aaFlag, c, 0, params };

                v += 18;
                cos0 = cos1; sin0 = sin1;
            }
            frame.writeOffset += segments * 18;
        }
        else {
            // No AA: Simple ring
            if (frame.writeOffset + segments * 6 > MAX_VERTICES) return;

            const float innerRadius = radius - thickness * 0.5f;
            const float outerRadius = radius + thickness * 0.5f;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            float cos0 = 1.0f, sin0 = 0.0f;

            for (int i = 0; i < segments; i++) {
                float cos1 = SinCosLUT::s_cos[i + 1], sin1 = SinCosLUT::s_sin[i + 1];

                float x0i = x + cos0 * innerRadius, y0i = y + sin0 * innerRadius;
                float x1i = x + cos1 * innerRadius, y1i = y + sin1 * innerRadius;
                float x0o = x + cos0 * outerRadius, y0o = y + sin0 * outerRadius;
                float x1o = x + cos1 * outerRadius, y1o = y + sin1 * outerRadius;

                v[0] = { x0i, y0i, 1.0f, 0.0f, c, 0, params };
                v[1] = { x0o, y0o, 1.0f, 0.0f, c, 0, params };
                v[2] = { x1o, y1o, 1.0f, 0.0f, c, 0, params };
                v[3] = { x0i, y0i, 1.0f, 0.0f, c, 0, params };
                v[4] = { x1o, y1o, 1.0f, 0.0f, c, 0, params };
                v[5] = { x1i, y1i, 1.0f, 0.0f, c, 0, params };
                v += 6;
                cos0 = cos1; sin0 = sin1;
            }
            frame.writeOffset += segments * 6;
        }
    }

    // Helper: Decode one UTF-8 character and return code point + advance pointer
    inline uint32_t DecodeUTF8(const char*& text) {
        const uint8_t* p = (const uint8_t*)text;
        uint32_t codepoint = 0;

        if ((*p & 0x80) == 0) {
            // 1-byte ASCII
            codepoint = *p;
            text += 1;
        }
        else if ((*p & 0xE0) == 0xC0) {
            // 2-byte sequence
            codepoint = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
            text += 2;
        }
        else if ((*p & 0xF0) == 0xE0) {
            // 3-byte sequence
            codepoint = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            text += 3;
        }
        else if ((*p & 0xF8) == 0xF0) {
            // 4-byte sequence
            codepoint = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            text += 4;
        }
        else {
            // Invalid UTF-8, skip byte
            codepoint = '?';
            text += 1;
        }
        return codepoint;
    }


    inline float Context::MeasureText(const char* text, const char* fontName, float fontSize, float outlineThickness) {
        if (!text || !*text) return 0.0f;

        float width = 0.0f;
        while (*text) {
            uint32_t codepoint = DecodeUTF8(text);  // Properly decode UTF-8
            GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
            if (glyph) {
                width += glyph->advanceX;
            }
        }
        return width;
    }

    inline float Context::MeasureTextHeight(const char* fontName, float fontSize, float outlineThickness) {
        // Get height from a reference glyph (capital 'M' is standard for font metrics)
        GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, 'M', outlineThickness);
        if (glyph) {
            // Use font line height (ascent + descent) + outline padding, not bitmap height
            return glyph->lineHeight + outlineThickness * 2.0f;
        }
        // Fallback: approximate height based on font size + outline
        return (float)fontSize + outlineThickness * 2.0f;
    }

    inline float Context::MeasureTextToColumn(const char* text, const char* fontName, float fontSize, int column, float outlineThickness) {
        if (!text || !*text || column <= 0) return 0.0f;

        float width = 0.0f;
        int col = 0;
        while (*text && col < column) {
            uint32_t codepoint = DecodeUTF8(text);
            GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
            if (glyph) {
                width += glyph->advanceX;
            }
            col++;
        }
        return width;
    }

    inline int Context::GetCodepointCount(const char* text) {
        if (!text) return 0;
        int count = 0;
        while (*text) {
            unsigned char c = (unsigned char)*text;
            if (c < 0x80) text += 1;
            else if ((c & 0xE0) == 0xC0) text += 2;
            else if ((c & 0xF0) == 0xE0) text += 3;
            else if ((c & 0xF8) == 0xF0) text += 4;
            else text += 1;  // Invalid UTF-8, skip byte
            count++;
        }
        return count;
    }

    inline float Context::GetCodepointAdvance(const char* fontName, float fontSize, uint32_t codepoint, float outlineThickness) {
        GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
        return glyph ? glyph->advanceX : 0.0f;
    }

    inline void Context::DrawTextA(const char* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor, float outlineThickness, TextAlign align) {
        if (!text || !*text) return;

        // Calculate alignment offset
        float startX = x;
        if (align == TextAlign::Center) {
            float textWidth = MeasureText(text, fontName, fontSize, outlineThickness);
            startX = x - textWidth * 0.5f;
        }
        else if (align == TextAlign::Right) {
            float textWidth = MeasureText(text, fontName, fontSize, outlineThickness);
            startX = x - textWidth;
        }

        FrameContext& frame = m_frames[m_currentFrame];
        float cursorX = startX;
        uint32_t c = color.Pack();
        uint32_t oc = outlineColor.Pack();
        uint32_t params = PACK_PARAMS(1);  // Text primitive with clip index

        // Optionally pixel-snap for sharper static text (disable for smooth animations)
        float baseY = m_textPixelSnap ? floorf(y + 0.5f) : y;

        while (*text) {
            uint32_t codepoint = DecodeUTF8(text);
            GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
            if (!glyph) continue;

            if (frame.writeOffset + 6 > MAX_VERTICES) break;

            // Optionally pixel-snap X for sharpness (disable for smooth animations)
            float glyphX = m_textPixelSnap ? floorf(cursorX + glyph->bearingX + 0.5f) : (cursorX + glyph->bearingX);
            float glyphY = baseY - glyph->bearingY;
            float x0 = glyphX;
            float y0 = glyphY;
            float x1 = glyphX + glyph->width;
            float y1 = glyphY + glyph->height;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            // Write 6 vertices (2 triangles) for this glyph quad
            v[0] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[1] = { x1, y0, glyph->u1, glyph->v0, c, oc, params };
            v[2] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[3] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[4] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[5] = { x0, y1, glyph->u0, glyph->v1, c, oc, params };

            frame.writeOffset += 6;
            cursorX += glyph->advanceX;
        }
    }

    inline void Context::DrawTextW(const wchar_t* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor, float outlineThickness, TextAlign align) {
        if (!text || !*text) return;

        // Convert wchar_t to UTF-8 using pre-allocated member buffer (avoids stack allocation)
        WideCharToMultiByte(CP_UTF8, 0, text, -1, m_utf8ConvBuffer, sizeof(m_utf8ConvBuffer), nullptr, nullptr);

        // Call the UTF-8 version
        DrawTextA(m_utf8ConvBuffer, x, y, fontName, fontSize, color, outlineColor, outlineThickness, align);
    }

    inline void Context::DrawText(const char* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor, float outlineThickness, TextAlign align) {
        DrawTextA(text, x, y, fontName, fontSize, color, outlineColor, outlineThickness, align);
    }

    // Draw text and return width in single pass - combines DrawText + MeasureText for efficiency
    inline float Context::DrawTextReturnWidth(const char* text, float x, float y, const char* fontName, float fontSize, Color color, Color outlineColor, float outlineThickness) {
        if (!text || !*text) return 0.0f;

        FrameContext& frame = m_frames[m_currentFrame];
        float cursorX = x;
        uint32_t c = color.Pack();
        uint32_t oc = outlineColor.Pack();
        uint32_t params = PACK_PARAMS(1);

        float baseY = m_textPixelSnap ? floorf(y + 0.5f) : y;

        while (*text) {
            uint32_t codepoint = DecodeUTF8(text);
            GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
            if (!glyph) continue;

            if (frame.writeOffset + 6 > MAX_VERTICES) break;

            float glyphX = m_textPixelSnap ? floorf(cursorX + glyph->bearingX + 0.5f) : (cursorX + glyph->bearingX);
            float glyphY = baseY - glyph->bearingY;
            float x0 = glyphX;
            float y0 = glyphY;
            float x1 = glyphX + glyph->width;
            float y1 = glyphY + glyph->height;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            v[0] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[1] = { x1, y0, glyph->u1, glyph->v0, c, oc, params };
            v[2] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[3] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[4] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[5] = { x0, y1, glyph->u0, glyph->v1, c, oc, params };

            frame.writeOffset += 6;
            cursorX += glyph->advanceX;
        }
        return cursorX - x;  // Return total width
    }

    // Draw text with fixed character spacing - each codepoint advances by charWidth regardless of glyph size
    inline void Context::DrawTextMonospace(const char* text, float x, float y, const char* fontName, float fontSize, float charWidth, Color color, Color outlineColor, float outlineThickness) {
        if (!text || !*text) return;

        FrameContext& frame = m_frames[m_currentFrame];
        float cursorX = x;
        uint32_t c = color.Pack();
        uint32_t oc = outlineColor.Pack();
        uint32_t params = PACK_PARAMS(1);  // Text primitive with clip index

        // Optionally pixel-snap for sharper static text
        float baseY = m_textPixelSnap ? floorf(y + 0.5f) : y;

        while (*text) {
            uint32_t codepoint = DecodeUTF8(text);
            GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
            if (!glyph) {
                cursorX += charWidth;  // Still advance even if glyph missing
                continue;
            }

            if (frame.writeOffset + 6 > MAX_VERTICES) break;

            // Center the glyph within the fixed-width cell if it's wider
            float glyphOffset = 0.0f;
            if (glyph->width > charWidth) {
                // Glyph wider than cell - center it (will overlap neighbors slightly)
                glyphOffset = (charWidth - glyph->width) * 0.5f;
            }

            // Optionally pixel-snap X for sharpness
            float rawX = cursorX + glyph->bearingX + glyphOffset;
            float glyphX = m_textPixelSnap ? floorf(rawX + 0.5f) : rawX;
            float glyphY = baseY - glyph->bearingY;
            float x0 = glyphX;
            float y0 = glyphY;
            float x1 = glyphX + glyph->width;
            float y1 = glyphY + glyph->height;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            v[0] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[1] = { x1, y0, glyph->u1, glyph->v0, c, oc, params };
            v[2] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[3] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[4] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[5] = { x0, y1, glyph->u0, glyph->v1, c, oc, params };

            frame.writeOffset += 6;
            cursorX += charWidth;  // Always advance by fixed width
        }
    }

    // ============================================================================
    // EXTENDED API IMPLEMENTATIONS (1-9)
    // ============================================================================

    inline void Context::DrawRoundedRect(float x, float y, float w, float h, float radius, Color color) {
        FrameContext& frame = m_frames[m_currentFrame];
        const uint32_t c = color.Pack();
        const uint32_t params = PACK_PARAMS(0);

        // AA enabled for corner arcs (radial distance 0→1), rectangular sections have UV.x=0 so won't trigger AA
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        // Clamp radius to half of smaller dimension
        const float maxRadius = ((w < h) ? w : h) * 0.5f;
        if (radius > maxRadius) radius = maxRadius;

        // Strategy: Draw as a single mesh with no overlapping geometry
        // Center quad + 4 edge quads + 4 corner fans

        // 1. Center rectangle (non-overlapping)
        if (frame.writeOffset + 6 > MAX_VERTICES) return;
        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        v[0] = { x + radius, y + radius, 0, aaFlag, c, 0, params };
        v[1] = { x + w - radius, y + radius, 0, aaFlag, c, 0, params };
        v[2] = { x + w - radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[3] = { x + radius, y + radius, 0, aaFlag, c, 0, params };
        v[4] = { x + w - radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[5] = { x + radius, y + h - radius, 0, aaFlag, c, 0, params };
        frame.writeOffset += 6;

        // 2. Top edge rectangle
        if (frame.writeOffset + 6 > MAX_VERTICES) return;
        v = frame.persistentMap + frame.writeOffset;
        v[0] = { x + radius, y, 0, aaFlag, c, 0, params };
        v[1] = { x + w - radius, y, 0, aaFlag, c, 0, params };
        v[2] = { x + w - radius, y + radius, 0, aaFlag, c, 0, params };
        v[3] = { x + radius, y, 0, aaFlag, c, 0, params };
        v[4] = { x + w - radius, y + radius, 0, aaFlag, c, 0, params };
        v[5] = { x + radius, y + radius, 0, aaFlag, c, 0, params };
        frame.writeOffset += 6;

        // 3. Bottom edge rectangle
        if (frame.writeOffset + 6 > MAX_VERTICES) return;
        v = frame.persistentMap + frame.writeOffset;
        v[0] = { x + radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[1] = { x + w - radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[2] = { x + w - radius, y + h, 0, aaFlag, c, 0, params };
        v[3] = { x + radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[4] = { x + w - radius, y + h, 0, aaFlag, c, 0, params };
        v[5] = { x + radius, y + h, 0, aaFlag, c, 0, params };
        frame.writeOffset += 6;

        // 4. Left edge rectangle
        if (frame.writeOffset + 6 > MAX_VERTICES) return;
        v = frame.persistentMap + frame.writeOffset;
        v[0] = { x, y + radius, 0, aaFlag, c, 0, params };
        v[1] = { x + radius, y + radius, 0, aaFlag, c, 0, params };
        v[2] = { x + radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[3] = { x, y + radius, 0, aaFlag, c, 0, params };
        v[4] = { x + radius, y + h - radius, 0, aaFlag, c, 0, params };
        v[5] = { x, y + h - radius, 0, aaFlag, c, 0, params };
        frame.writeOffset += 6;

        // 5. Right edge rectangle
        if (frame.writeOffset + 6 > MAX_VERTICES) return;
        v = frame.persistentMap + frame.writeOffset;
        v[0] = { x + w - radius, y + radius, 0, aaFlag, c, 0, params };
        v[1] = { x + w, y + radius, 0, aaFlag, c, 0, params };
        v[2] = { x + w, y + h - radius, 0, aaFlag, c, 0, params };
        v[3] = { x + w - radius, y + radius, 0, aaFlag, c, 0, params };
        v[4] = { x + w, y + h - radius, 0, aaFlag, c, 0, params };
        v[5] = { x + w - radius, y + h - radius, 0, aaFlag, c, 0, params };
        frame.writeOffset += 6;

        // 6. Draw 4 corner arcs with SDF AA (using QuarterArcLUT for sin/cos)
        const int cornerSegments = 8;
        QuarterArcLUT::Init(cornerSegments);

        // Top-left corner (180°-270°): rotation c=-cosT, s=-sinT
        float cx = x + radius, cy = y + radius;
        float cos0 = -QuarterArcLUT::s_cos[0];
        float sin0 = -QuarterArcLUT::s_sin[0];
        for (int i = 0; i < cornerSegments; i++) {
            if (frame.writeOffset + 3 > MAX_VERTICES) return;
            float cos1 = -QuarterArcLUT::s_cos[i + 1];
            float sin1 = -QuarterArcLUT::s_sin[i + 1];
            v = frame.persistentMap + frame.writeOffset;
            v[0] = { cx, cy, 0.0f, aaFlag, c, 0, params };
            v[1] = { cx + cos0 * radius, cy + sin0 * radius, 1.0f, aaFlag, c, 0, params };
            v[2] = { cx + cos1 * radius, cy + sin1 * radius, 1.0f, aaFlag, c, 0, params };
            frame.writeOffset += 3;
            cos0 = cos1;
            sin0 = sin1;
        }

        // Top-right corner (270°-360°): rotation c=sinT, s=-cosT
        cx = x + w - radius; cy = y + radius;
        cos0 = QuarterArcLUT::s_sin[0];
        sin0 = -QuarterArcLUT::s_cos[0];
        for (int i = 0; i < cornerSegments; i++) {
            if (frame.writeOffset + 3 > MAX_VERTICES) return;
            float cos1 = QuarterArcLUT::s_sin[i + 1];
            float sin1 = -QuarterArcLUT::s_cos[i + 1];
            v = frame.persistentMap + frame.writeOffset;
            v[0] = { cx, cy, 0.0f, aaFlag, c, 0, params };
            v[1] = { cx + cos0 * radius, cy + sin0 * radius, 1.0f, aaFlag, c, 0, params };
            v[2] = { cx + cos1 * radius, cy + sin1 * radius, 1.0f, aaFlag, c, 0, params };
            frame.writeOffset += 3;
            cos0 = cos1;
            sin0 = sin1;
        }

        // Bottom-right corner (0°-90°): direct c=cosT, s=sinT
        cx = x + w - radius; cy = y + h - radius;
        cos0 = QuarterArcLUT::s_cos[0];
        sin0 = QuarterArcLUT::s_sin[0];
        for (int i = 0; i < cornerSegments; i++) {
            if (frame.writeOffset + 3 > MAX_VERTICES) return;
            float cos1 = QuarterArcLUT::s_cos[i + 1];
            float sin1 = QuarterArcLUT::s_sin[i + 1];
            v = frame.persistentMap + frame.writeOffset;
            v[0] = { cx, cy, 0.0f, aaFlag, c, 0, params };
            v[1] = { cx + cos0 * radius, cy + sin0 * radius, 1.0f, aaFlag, c, 0, params };
            v[2] = { cx + cos1 * radius, cy + sin1 * radius, 1.0f, aaFlag, c, 0, params };
            frame.writeOffset += 3;
            cos0 = cos1;
            sin0 = sin1;
        }

        // Bottom-left corner (90°-180°): rotation c=-sinT, s=cosT
        cx = x + radius; cy = y + h - radius;
        cos0 = -QuarterArcLUT::s_sin[0];
        sin0 = QuarterArcLUT::s_cos[0];
        for (int i = 0; i < cornerSegments; i++) {
            if (frame.writeOffset + 3 > MAX_VERTICES) return;
            float cos1 = -QuarterArcLUT::s_sin[i + 1];
            float sin1 = QuarterArcLUT::s_cos[i + 1];
            v = frame.persistentMap + frame.writeOffset;
            v[0] = { cx, cy, 0.0f, aaFlag, c, 0, params };
            v[1] = { cx + cos0 * radius, cy + sin0 * radius, 1.0f, aaFlag, c, 0, params };
            v[2] = { cx + cos1 * radius, cy + sin1 * radius, 1.0f, aaFlag, c, 0, params };
            frame.writeOffset += 3;
            cos0 = cos1;
            sin0 = sin1;
        }
    }

    inline void Context::DrawRoundedRectOutline(float x, float y, float w, float h, float radius, float thickness, Color color) {
        // Clamp radius
        const float maxRadius = ((w < h) ? w : h) * 0.5f;
        if (radius > maxRadius) radius = maxRadius;
        if (radius < 0.5f) {
            DrawRectOutline(x, y, w, h, thickness, color);
            return;
        }

        // ImGui-style path approach: generate centerline points, then stroke as thick polyline
        // with uniform geometry for the entire outline
        const int arcSegments = 8;  // Segments per corner arc
        const int maxPoints = 4 * (arcSegments + 1) + 4;  // 4 corners + 4 edge midpoints
        float pathX[64], pathY[64];

        float halfThick = thickness * 0.5f;
        float arcCenterRadius = radius - halfThick;  // Centerline follows this radius from corner

        int n = 0;

        // Initialize quarter-arc lookup table (0° to 90°)
        QuarterArcLUT::Init(arcSegments);

        // Generate path points using rotated quarter-arc values (avoids trig calls)
        // Top-left corner arc (180° to 270°): cos = -cosT, sin = -sinT
        float cx = x + radius, cy = y + radius;
        for (int i = 0; i <= arcSegments; i++) {
            pathX[n] = cx + (-QuarterArcLUT::s_cos[i]) * arcCenterRadius;
            pathY[n] = cy + (-QuarterArcLUT::s_sin[i]) * arcCenterRadius;
            n++;
        }

        // Top-right corner arc (270° to 360°): cos = sinT, sin = -cosT
        cx = x + w - radius; cy = y + radius;
        for (int i = 0; i <= arcSegments; i++) {
            pathX[n] = cx + QuarterArcLUT::s_sin[i] * arcCenterRadius;
            pathY[n] = cy + (-QuarterArcLUT::s_cos[i]) * arcCenterRadius;
            n++;
        }

        // Bottom-right corner arc (0° to 90°): cos = cosT, sin = sinT
        cx = x + w - radius; cy = y + h - radius;
        for (int i = 0; i <= arcSegments; i++) {
            pathX[n] = cx + QuarterArcLUT::s_cos[i] * arcCenterRadius;
            pathY[n] = cy + QuarterArcLUT::s_sin[i] * arcCenterRadius;
            n++;
        }

        // Bottom-left corner arc (90° to 180°): cos = -sinT, sin = cosT
        cx = x + radius; cy = y + h - radius;
        for (int i = 0; i <= arcSegments; i++) {
            pathX[n] = cx + (-QuarterArcLUT::s_sin[i]) * arcCenterRadius;
            pathY[n] = cy + QuarterArcLUT::s_cos[i] * arcCenterRadius;
            n++;
        }

        // Precompute normals for each segment
        float normX[64], normY[64];
        for (int i = 0; i < n; i++) {
            int i1 = (i + 1) % n;
            float dx = pathX[i1] - pathX[i];
            float dy = pathY[i1] - pathY[i];
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 0.001f) { normX[i] = 0; normY[i] = 1; continue; }
            float rcpLen = 1.0f / len;
            normX[i] = -dy * rcpLen;  // Perpendicular pointing outward
            normY[i] = dx * rcpLen;
        }

        // Compute miter offset at each vertex (average of adjacent edge normals)
        // This ensures continuous stroke without gaps at joints
        float miterX[64], miterY[64], miterLen[64];
        for (int i = 0; i < n; i++) {
            int prev = (i + n - 1) % n;
            // Average of previous edge's normal and current edge's normal
            float avgNx = (normX[prev] + normX[i]) * 0.5f;
            float avgNy = (normY[prev] + normY[i]) * 0.5f;
            float avgLen = sqrtf(avgNx * avgNx + avgNy * avgNy);
            if (avgLen < 0.001f) {
                miterX[i] = normX[i];
                miterY[i] = normY[i];
                miterLen[i] = 1.0f;
            } else {
                // Normalize and compute miter length (1/cos(half angle))
                float rcpAvgLen = 1.0f / avgLen;
                miterX[i] = avgNx * rcpAvgLen;
                miterY[i] = avgNy * rcpAvgLen;
                // Dot product with edge normal gives cos(half angle)
                float dot = miterX[i] * normX[i] + miterY[i] * normY[i];
                miterLen[i] = (dot > 0.1f) ? (1.0f / dot) : 10.0f;  // Clamp miter
                if (miterLen[i] > 3.0f) miterLen[i] = 3.0f;  // Prevent extreme miters
            }
        }

        // Draw as thick closed polyline with uniform AA using miter joins
        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA && thickness > 1.5f) {
            // AA thick polyline: solid core + AA fringes using miter vertices
            const float aaBorder = 1.0f;
            int vertsNeeded = n * 18;
            if (frame.writeOffset + vertsNeeded > MAX_VERTICES) return;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < n; i++) {
                int i1 = (i + 1) % n;

                // Miter offsets for start and end of this segment
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];

                float innerHalf = halfThick;
                float outerHalf = halfThick + aaBorder;

                float x0 = pathX[i], y0 = pathY[i];
                float x1 = pathX[i1], y1 = pathY[i1];

                // Inner AA strip (outside of stroke -> inside transition)
                v[0] = { x0 - m0x * outerHalf, y0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[1] = { x0 - m0x * innerHalf, y0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[2] = { x1 - m1x * innerHalf, y1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[3] = { x0 - m0x * outerHalf, y0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[4] = { x1 - m1x * innerHalf, y1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[5] = { x1 - m1x * outerHalf, y1 - m1y * outerHalf, 1.0f, aaFlag, c, 0, params };

                // Solid core
                v[6] = { x0 - m0x * innerHalf, y0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[7] = { x0 + m0x * innerHalf, y0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[8] = { x1 + m1x * innerHalf, y1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[9] = { x0 - m0x * innerHalf, y0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[10] = { x1 + m1x * innerHalf, y1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[11] = { x1 - m1x * innerHalf, y1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };

                // Outer AA strip (inside of stroke -> outside transition)
                v[12] = { x0 + m0x * innerHalf, y0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[13] = { x0 + m0x * outerHalf, y0 + m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[14] = { x1 + m1x * outerHalf, y1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[15] = { x0 + m0x * innerHalf, y0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[16] = { x1 + m1x * outerHalf, y1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[17] = { x1 + m1x * innerHalf, y1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };

                v += 18;
            }
            frame.writeOffset += n * 18;
        }
        else {
            // No AA: simple quads with miter joins
            int vertsNeeded = n * 6;
            if (frame.writeOffset + vertsNeeded > MAX_VERTICES) return;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < n; i++) {
                int i1 = (i + 1) % n;

                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];

                float x0 = pathX[i], y0 = pathY[i];
                float x1 = pathX[i1], y1 = pathY[i1];

                // Simple quad with miter joins
                v[0] = { x0 - m0x * halfThick, y0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[1] = { x0 + m0x * halfThick, y0 + m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[2] = { x1 + m1x * halfThick, y1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[3] = { x0 - m0x * halfThick, y0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[4] = { x1 + m1x * halfThick, y1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[5] = { x1 - m1x * halfThick, y1 - m1y * halfThick, 0.0f, 0.0f, c, 0, params };

                v += 6;
            }
            frame.writeOffset += n * 6;
        }
    }

    inline void Context::DrawTriangle(float x0, float y0, float x1, float y1, float x2, float y2, Color color) {
        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA) {
            // AA triangle: solid core + 3 edge AA strips
            // Total: 3 (core) + 6*3 (edge strips) = 21 vertices
            if (frame.writeOffset + 21 > MAX_VERTICES) return;

            const float aaBorder = 1.0f;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            // Helper to compute outward normal for an edge
            auto computeEdgeNormal = [](float ax, float ay, float bx, float by, float cx, float cy,
                                        float& nx, float& ny) {
                // Edge direction a->b
                float dx = bx - ax, dy = by - ay;
                float len = sqrtf(dx * dx + dy * dy);
                if (len < 0.0001f) { nx = 0; ny = 0; return; }
                float rcpLen = 1.0f / len;
                // Perpendicular (rotate 90 degrees)
                nx = -dy * rcpLen;
                ny = dx * rcpLen;
                // Check if normal points away from opposite vertex c
                float toC_x = cx - ax, toC_y = cy - ay;
                float dot = nx * toC_x + ny * toC_y;
                if (dot > 0) { nx = -nx; ny = -ny; }  // Flip if pointing toward c
            };

            // Solid core triangle
            v[0] = { x0, y0, 0.0f, aaFlag, c, 0, params };
            v[1] = { x1, y1, 0.0f, aaFlag, c, 0, params };
            v[2] = { x2, y2, 0.0f, aaFlag, c, 0, params };
            v += 3;

            // Edge 0->1 AA strip (opposite vertex is 2)
            float n01x, n01y;
            computeEdgeNormal(x0, y0, x1, y1, x2, y2, n01x, n01y);
            float x0e = x0 + n01x * aaBorder, y0e = y0 + n01y * aaBorder;
            float x1e = x1 + n01x * aaBorder, y1e = y1 + n01y * aaBorder;
            v[0] = { x0, y0, 0.0f, aaFlag, c, 0, params };
            v[1] = { x1, y1, 0.0f, aaFlag, c, 0, params };
            v[2] = { x1e, y1e, 1.0f, aaFlag, c, 0, params };
            v[3] = { x0, y0, 0.0f, aaFlag, c, 0, params };
            v[4] = { x1e, y1e, 1.0f, aaFlag, c, 0, params };
            v[5] = { x0e, y0e, 1.0f, aaFlag, c, 0, params };
            v += 6;

            // Edge 1->2 AA strip (opposite vertex is 0)
            float n12x, n12y;
            computeEdgeNormal(x1, y1, x2, y2, x0, y0, n12x, n12y);
            float x1f = x1 + n12x * aaBorder, y1f = y1 + n12y * aaBorder;
            float x2e = x2 + n12x * aaBorder, y2e = y2 + n12y * aaBorder;
            v[0] = { x1, y1, 0.0f, aaFlag, c, 0, params };
            v[1] = { x2, y2, 0.0f, aaFlag, c, 0, params };
            v[2] = { x2e, y2e, 1.0f, aaFlag, c, 0, params };
            v[3] = { x1, y1, 0.0f, aaFlag, c, 0, params };
            v[4] = { x2e, y2e, 1.0f, aaFlag, c, 0, params };
            v[5] = { x1f, y1f, 1.0f, aaFlag, c, 0, params };
            v += 6;

            // Edge 2->0 AA strip (opposite vertex is 1)
            float n20x, n20y;
            computeEdgeNormal(x2, y2, x0, y0, x1, y1, n20x, n20y);
            float x2f = x2 + n20x * aaBorder, y2f = y2 + n20y * aaBorder;
            float x0f = x0 + n20x * aaBorder, y0f = y0 + n20y * aaBorder;
            v[0] = { x2, y2, 0.0f, aaFlag, c, 0, params };
            v[1] = { x0, y0, 0.0f, aaFlag, c, 0, params };
            v[2] = { x0f, y0f, 1.0f, aaFlag, c, 0, params };
            v[3] = { x2, y2, 0.0f, aaFlag, c, 0, params };
            v[4] = { x0f, y0f, 1.0f, aaFlag, c, 0, params };
            v[5] = { x2f, y2f, 1.0f, aaFlag, c, 0, params };

            frame.writeOffset += 21;
        }
        else {
            // No AA: simple solid triangle
            if (frame.writeOffset + 3 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
            v[0] = { x0, y0, 0.0f, 0.0f, c, 0, params };
            v[1] = { x1, y1, 0.0f, 0.0f, c, 0, params };
            v[2] = { x2, y2, 0.0f, 0.0f, c, 0, params };
            frame.writeOffset += 3;
        }
    }

    inline void Context::DrawTriangleOutline(float x0, float y0, float x1, float y1, float x2, float y2, float thickness, Color color) {
        // Polyline approach with miter joins for uniform appearance
        const int n = 3;
        float pathX[3] = { x0, x1, x2 };
        float pathY[3] = { y0, y1, y2 };
        float halfThick = thickness * 0.5f;

        // Compute normals for each edge
        float normX[3], normY[3];
        for (int i = 0; i < n; i++) {
            int i1 = (i + 1) % n;
            float dx = pathX[i1] - pathX[i], dy = pathY[i1] - pathY[i];
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 0.001f) { normX[i] = 0; normY[i] = 1; continue; }
            float rcpLen = 1.0f / len;
            normX[i] = -dy * rcpLen;
            normY[i] = dx * rcpLen;
        }

        // Compute miter vectors at each vertex
        float miterX[3], miterY[3], miterLen[3];
        for (int i = 0; i < n; i++) {
            int prev = (i + n - 1) % n;
            float avgNx = (normX[prev] + normX[i]) * 0.5f;
            float avgNy = (normY[prev] + normY[i]) * 0.5f;
            float avgLen = sqrtf(avgNx * avgNx + avgNy * avgNy);
            if (avgLen < 0.001f) { miterX[i] = normX[i]; miterY[i] = normY[i]; miterLen[i] = 1.0f; }
            else {
                float rcpAvgLen = 1.0f / avgLen;
                miterX[i] = avgNx * rcpAvgLen;
                miterY[i] = avgNy * rcpAvgLen;
                float dot = miterX[i] * normX[i] + miterY[i] * normY[i];
                miterLen[i] = (dot > 0.1f) ? (1.0f / dot) : 10.0f;
                if (miterLen[i] > 4.0f) miterLen[i] = 4.0f;
            }
        }

        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA && thickness > 1.5f) {
            const float aaBorder = 1.0f;
            if (frame.writeOffset + n * 18 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < n; i++) {
                int i1 = (i + 1) % n;
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];
                float px0 = pathX[i], py0 = pathY[i], px1 = pathX[i1], py1 = pathY[i1];
                float innerHalf = halfThick, outerHalf = halfThick + aaBorder;

                v[0] = { px0 - m0x * outerHalf, py0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[1] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[2] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[3] = { px0 - m0x * outerHalf, py0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[4] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[5] = { px1 - m1x * outerHalf, py1 - m1y * outerHalf, 1.0f, aaFlag, c, 0, params };

                v[6] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[7] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[8] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[9] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[10] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[11] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };

                v[12] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[13] = { px0 + m0x * outerHalf, py0 + m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[14] = { px1 + m1x * outerHalf, py1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[15] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[16] = { px1 + m1x * outerHalf, py1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[17] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v += 18;
            }
            frame.writeOffset += n * 18;
        }
        else {
            if (frame.writeOffset + n * 6 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < n; i++) {
                int i1 = (i + 1) % n;
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];
                float px0 = pathX[i], py0 = pathY[i], px1 = pathX[i1], py1 = pathY[i1];

                v[0] = { px0 - m0x * halfThick, py0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[1] = { px0 + m0x * halfThick, py0 + m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[2] = { px1 + m1x * halfThick, py1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[3] = { px0 - m0x * halfThick, py0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[4] = { px1 + m1x * halfThick, py1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[5] = { px1 - m1x * halfThick, py1 - m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v += 6;
            }
            frame.writeOffset += n * 6;
        }
    }

    inline void Context::DrawPolygon(float centerX, float centerY, float radius, int sides, Color color) {
        if (sides < 3) return;

        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + sides * 3 > MAX_VERTICES) return;

        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        // Use lookup table for sin/cos
        SinCosLUT::Init(sides);
        float cos0 = SinCosLUT::s_cos[0];
        float sin0 = SinCosLUT::s_sin[0];

        for (int i = 0; i < sides; i++) {
            float cos1 = SinCosLUT::s_cos[i + 1];
            float sin1 = SinCosLUT::s_sin[i + 1];

            // SDF AA: UV.x = radial distance (0 = center, 1 = edge)
            v[0] = { centerX, centerY, 0.0f, aaFlag, c, 0, params };
            v[1] = { centerX + cos0 * radius, centerY + sin0 * radius, 1.0f, aaFlag, c, 0, params };
            v[2] = { centerX + cos1 * radius, centerY + sin1 * radius, 1.0f, aaFlag, c, 0, params };
            v += 3;

            cos0 = cos1;
            sin0 = sin1;
        }
        frame.writeOffset += sides * 3;
    }

    inline void Context::DrawPolygonOutline(float centerX, float centerY, float radius, int sides, float thickness, Color color) {
        if (sides < 3 || sides > 64) return;

        // Generate polygon vertices using SinCosLUT
        float pathX[64], pathY[64];
        SinCosLUT::Init(sides);
        for (int i = 0; i < sides; i++) {
            pathX[i] = centerX + SinCosLUT::s_cos[i] * radius;
            pathY[i] = centerY + SinCosLUT::s_sin[i] * radius;
        }

        float halfThick = thickness * 0.5f;

        // Compute normals for each edge
        float normX[64], normY[64];
        for (int i = 0; i < sides; i++) {
            int i1 = (i + 1) % sides;
            float dx = pathX[i1] - pathX[i], dy = pathY[i1] - pathY[i];
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 0.001f) { normX[i] = 0; normY[i] = 1; continue; }
            float rcpLen = 1.0f / len;
            normX[i] = -dy * rcpLen;
            normY[i] = dx * rcpLen;
        }

        // Compute miter vectors
        float miterX[64], miterY[64], miterLen[64];
        for (int i = 0; i < sides; i++) {
            int prev = (i + sides - 1) % sides;
            float avgNx = (normX[prev] + normX[i]) * 0.5f;
            float avgNy = (normY[prev] + normY[i]) * 0.5f;
            float avgLen = sqrtf(avgNx * avgNx + avgNy * avgNy);
            if (avgLen < 0.001f) { miterX[i] = normX[i]; miterY[i] = normY[i]; miterLen[i] = 1.0f; }
            else {
                float rcpAvgLen = 1.0f / avgLen;
                miterX[i] = avgNx * rcpAvgLen;
                miterY[i] = avgNy * rcpAvgLen;
                float dot = miterX[i] * normX[i] + miterY[i] * normY[i];
                miterLen[i] = (dot > 0.1f) ? (1.0f / dot) : 10.0f;
                if (miterLen[i] > 4.0f) miterLen[i] = 4.0f;
            }
        }

        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA && thickness > 1.5f) {
            const float aaBorder = 1.0f;
            if (frame.writeOffset + sides * 18 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < sides; i++) {
                int i1 = (i + 1) % sides;
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];
                float px0 = pathX[i], py0 = pathY[i], px1 = pathX[i1], py1 = pathY[i1];
                float innerHalf = halfThick, outerHalf = halfThick + aaBorder;

                v[0] = { px0 - m0x * outerHalf, py0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[1] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[2] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[3] = { px0 - m0x * outerHalf, py0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[4] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[5] = { px1 - m1x * outerHalf, py1 - m1y * outerHalf, 1.0f, aaFlag, c, 0, params };

                v[6] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[7] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[8] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[9] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[10] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[11] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };

                v[12] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[13] = { px0 + m0x * outerHalf, py0 + m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[14] = { px1 + m1x * outerHalf, py1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[15] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[16] = { px1 + m1x * outerHalf, py1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[17] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v += 18;
            }
            frame.writeOffset += sides * 18;
        }
        else {
            if (frame.writeOffset + sides * 6 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < sides; i++) {
                int i1 = (i + 1) % sides;
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];
                float px0 = pathX[i], py0 = pathY[i], px1 = pathX[i1], py1 = pathY[i1];

                v[0] = { px0 - m0x * halfThick, py0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[1] = { px0 + m0x * halfThick, py0 + m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[2] = { px1 + m1x * halfThick, py1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[3] = { px0 - m0x * halfThick, py0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[4] = { px1 + m1x * halfThick, py1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[5] = { px1 - m1x * halfThick, py1 - m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v += 6;
            }
            frame.writeOffset += sides * 6;
        }
    }

    inline void Context::DrawPie(float x, float y, float radius, float startAngle, float endAngle, Color color, int segments) {
        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        const float angleRange = endAngle - startAngle;
        const float angleStep = angleRange / segments;
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA) {
            // AA pie: solid wedge + AA strips along the two straight edges
            // Total: segments * 3 (wedge) + 6 * 2 (edge strips) = segments * 3 + 12 vertices
            if (frame.writeOffset + segments * 3 + 12 > MAX_VERTICES) return;

            const float aaBorder = 1.0f;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            // Draw solid wedge triangles (value reuse: save start, reuse end after loop)
            float cos0 = cosf(startAngle), sin0 = sinf(startAngle);
            float startCos = cos0, startSin = sin0;  // Save for AA edge strip
            for (int i = 0; i < segments; i++) {
                float a1 = startAngle + (i + 1) * angleStep;
                float cos1 = cosf(a1), sin1 = sinf(a1);

                // SDF AA: UV.x = radial distance (0 = center, 1 = edge)
                v[0] = { x, y, 0.0f, aaFlag, c, 0, params };
                v[1] = { x + cos0 * radius, y + sin0 * radius, 1.0f, aaFlag, c, 0, params };
                v[2] = { x + cos1 * radius, y + sin1 * radius, 1.0f, aaFlag, c, 0, params };
                v += 3;

                cos0 = cos1;
                sin0 = sin1;
            }
            // After loop: cos0/sin0 now contain end angle values

            // AA strip along startAngle edge (from center to arc)
            float startX = x + startCos * radius;
            float startY = y + startSin * radius;
            // Normal pointing outside the wedge (rotate startAngle direction by -90 degrees)
            float n1x = startSin, n1y = -startCos;
            v[0] = { x, y, 0.0f, aaFlag, c, 0, params };
            v[1] = { startX, startY, 0.0f, aaFlag, c, 0, params };
            v[2] = { startX + n1x * aaBorder, startY + n1y * aaBorder, 1.0f, aaFlag, c, 0, params };
            v[3] = { x, y, 0.0f, aaFlag, c, 0, params };
            v[4] = { startX + n1x * aaBorder, startY + n1y * aaBorder, 1.0f, aaFlag, c, 0, params };
            v[5] = { x + n1x * aaBorder, y + n1y * aaBorder, 1.0f, aaFlag, c, 0, params };
            v += 6;

            // AA strip along endAngle edge (reuse cos0/sin0 from loop end)
            float endCos = cos0, endSin = sin0;
            float endX = x + endCos * radius;
            float endY = y + endSin * radius;
            // Normal pointing outside the wedge (rotate endAngle direction by +90 degrees)
            float n2x = -endSin, n2y = endCos;
            v[0] = { x, y, 0.0f, aaFlag, c, 0, params };
            v[1] = { endX, endY, 0.0f, aaFlag, c, 0, params };
            v[2] = { endX + n2x * aaBorder, endY + n2y * aaBorder, 1.0f, aaFlag, c, 0, params };
            v[3] = { x, y, 0.0f, aaFlag, c, 0, params };
            v[4] = { endX + n2x * aaBorder, endY + n2y * aaBorder, 1.0f, aaFlag, c, 0, params };
            v[5] = { x + n2x * aaBorder, y + n2y * aaBorder, 1.0f, aaFlag, c, 0, params };

            frame.writeOffset += segments * 3 + 12;
        }
        else {
            // No AA: simple solid wedge (value reuse optimization)
            if (frame.writeOffset + segments * 3 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            float cos0 = cosf(startAngle), sin0 = sinf(startAngle);
            for (int i = 0; i < segments; i++) {
                float a1 = startAngle + (i + 1) * angleStep;
                float cos1 = cosf(a1), sin1 = sinf(a1);
                v[0] = { x, y, 0.0f, 0.0f, c, 0, params };
                v[1] = { x + cos0 * radius, y + sin0 * radius, 0.0f, 0.0f, c, 0, params };
                v[2] = { x + cos1 * radius, y + sin1 * radius, 0.0f, 0.0f, c, 0, params };
                v += 3;
                cos0 = cos1;
                sin0 = sin1;
            }
            frame.writeOffset += segments * 3;
        }
    }

    inline void Context::DrawArc(float x, float y, float radius, float startAngle, float endAngle, float thickness, Color color, int segments) {
        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        const float angleRange = endAngle - startAngle;
        const float angleStep = angleRange / segments;
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA && thickness > 1.5f) {
            // Coverage-based AA: Three layers like circle outlines
            if (frame.writeOffset + segments * 18 > MAX_VERTICES) return;

            const float aaBorder = 1.5f;
            const float innerRadius = radius - thickness * 0.5f;
            const float outerRadius = radius + thickness * 0.5f;
            const float innerAARadius = innerRadius - aaBorder;
            const float outerAARadius = outerRadius + aaBorder;
            const float solidDist = 0.85f;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            // Value reuse optimization: compute cos0/sin0 once, reuse from previous iteration
            float cos0 = cosf(startAngle), sin0 = sinf(startAngle);
            for (int i = 0; i < segments; i++) {
                float a1 = startAngle + (i + 1) * angleStep;
                float cos1 = cosf(a1), sin1 = sinf(a1);

                // Calculate all radii
                float x0ia = x + cos0 * innerAARadius;
                float y0ia = y + sin0 * innerAARadius;
                float x1ia = x + cos1 * innerAARadius;
                float y1ia = y + sin1 * innerAARadius;
                float x0i = x + cos0 * innerRadius;
                float y0i = y + sin0 * innerRadius;
                float x1i = x + cos1 * innerRadius;
                float y1i = y + sin1 * innerRadius;
                float x0o = x + cos0 * outerRadius;
                float y0o = y + sin0 * outerRadius;
                float x1o = x + cos1 * outerRadius;
                float y1o = y + sin1 * outerRadius;
                float x0oa = x + cos0 * outerAARadius;
                float y0oa = y + sin0 * outerAARadius;
                float x1oa = x + cos1 * outerAARadius;
                float y1oa = y + sin1 * outerAARadius;

                // Inner AA strip (2 tris)
                v[0] = { x0ia, y0ia, 1.0f, aaFlag, c, 0, params };
                v[1] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[2] = { x1i, y1i, solidDist, aaFlag, c, 0, params };
                v[3] = { x0ia, y0ia, 1.0f, aaFlag, c, 0, params };
                v[4] = { x1i, y1i, solidDist, aaFlag, c, 0, params };
                v[5] = { x1ia, y1ia, 1.0f, aaFlag, c, 0, params };

                // Solid middle ring (2 tris)
                v[6] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[7] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[8] = { x1o, y1o, solidDist, aaFlag, c, 0, params };
                v[9] = { x0i, y0i, solidDist, aaFlag, c, 0, params };
                v[10] = { x1o, y1o, solidDist, aaFlag, c, 0, params };
                v[11] = { x1i, y1i, solidDist, aaFlag, c, 0, params };

                // Outer AA strip (2 tris)
                v[12] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[13] = { x0oa, y0oa, 1.0f, aaFlag, c, 0, params };
                v[14] = { x1oa, y1oa, 1.0f, aaFlag, c, 0, params };
                v[15] = { x0o, y0o, solidDist, aaFlag, c, 0, params };
                v[16] = { x1oa, y1oa, 1.0f, aaFlag, c, 0, params };
                v[17] = { x1o, y1o, solidDist, aaFlag, c, 0, params };

                v += 18;
                cos0 = cos1;
                sin0 = sin1;
            }
            frame.writeOffset += segments * 18;
        }
        else {
            // No AA or thin arc: Simple ring without expansion (value reuse optimization)
            if (frame.writeOffset + segments * 6 > MAX_VERTICES) return;

            const float innerRadius = radius - thickness * 0.5f;
            const float outerRadius = radius + thickness * 0.5f;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            float cos0 = cosf(startAngle), sin0 = sinf(startAngle);
            for (int i = 0; i < segments; i++) {
                float a1 = startAngle + (i + 1) * angleStep;
                float cos1 = cosf(a1), sin1 = sinf(a1);

                float x0i = x + cos0 * innerRadius;
                float y0i = y + sin0 * innerRadius;
                float x1i = x + cos1 * innerRadius;
                float y1i = y + sin1 * innerRadius;
                float x0o = x + cos0 * outerRadius;
                float y0o = y + sin0 * outerRadius;
                float x1o = x + cos1 * outerRadius;
                float y1o = y + sin1 * outerRadius;

                v[0] = { x0i, y0i, 1.0f, 0.0f, c, 0, params };
                v[1] = { x0o, y0o, 1.0f, 0.0f, c, 0, params };
                v[2] = { x1o, y1o, 1.0f, 0.0f, c, 0, params };
                v[3] = { x0i, y0i, 1.0f, 0.0f, c, 0, params };
                v[4] = { x1o, y1o, 1.0f, 0.0f, c, 0, params };
                v[5] = { x1i, y1i, 1.0f, 0.0f, c, 0, params };
                v += 6;

                cos0 = cos1;
                sin0 = sin1;
            }
            frame.writeOffset += segments * 6;
        }
    }

    inline void Context::DrawBezierCurve(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, float thickness, Color color, int segments) {
        if (segments > 63) segments = 63;  // Max 64 points

        // Generate bezier curve points
        float pathX[64], pathY[64];
        const float rcpSegments = 1.0f / segments;
        for (int i = 0; i <= segments; i++) {
            float t = i * rcpSegments;
            float inv_t = 1.0f - t;
            pathX[i] = inv_t * inv_t * inv_t * x0 + 3 * inv_t * inv_t * t * x1 + 3 * inv_t * t * t * x2 + t * t * t * x3;
            pathY[i] = inv_t * inv_t * inv_t * y0 + 3 * inv_t * inv_t * t * y1 + 3 * inv_t * t * t * y2 + t * t * t * y3;
        }

        int n = segments + 1;  // Number of points
        float halfThick = thickness * 0.5f;

        // Compute normals for each segment
        float normX[64], normY[64];
        for (int i = 0; i < segments; i++) {
            float dx = pathX[i + 1] - pathX[i], dy = pathY[i + 1] - pathY[i];
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 0.001f) { normX[i] = 0; normY[i] = 1; continue; }
            float rcpLen = 1.0f / len;
            normX[i] = -dy * rcpLen;
            normY[i] = dx * rcpLen;
        }

        // Compute miter vectors (open polyline: endpoints use edge normal directly)
        float miterX[64], miterY[64], miterLen[64];
        for (int i = 0; i < n; i++) {
            if (i == 0) {
                // First point: use first segment's normal
                miterX[i] = normX[0]; miterY[i] = normY[0]; miterLen[i] = 1.0f;
            } else if (i == n - 1) {
                // Last point: use last segment's normal
                miterX[i] = normX[segments - 1]; miterY[i] = normY[segments - 1]; miterLen[i] = 1.0f;
            } else {
                // Interior: average adjacent normals
                float avgNx = (normX[i - 1] + normX[i]) * 0.5f;
                float avgNy = (normY[i - 1] + normY[i]) * 0.5f;
                float avgLen = sqrtf(avgNx * avgNx + avgNy * avgNy);
                if (avgLen < 0.001f) { miterX[i] = normX[i]; miterY[i] = normY[i]; miterLen[i] = 1.0f; }
                else {
                    float rcpAvgLen = 1.0f / avgLen;
                    miterX[i] = avgNx * rcpAvgLen;
                    miterY[i] = avgNy * rcpAvgLen;
                    float dot = miterX[i] * normX[i] + miterY[i] * normY[i];
                    miterLen[i] = (dot > 0.1f) ? (1.0f / dot) : 10.0f;
                    if (miterLen[i] > 4.0f) miterLen[i] = 4.0f;
                }
            }
        }

        FrameContext& frame = m_frames[m_currentFrame];
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(0);
        float aaFlag = m_shapeAA ? 1.0f : 0.0f;

        if (m_shapeAA && thickness > 1.5f) {
            const float aaBorder = 1.0f;
            if (frame.writeOffset + segments * 18 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < segments; i++) {
                int i1 = i + 1;
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];
                float px0 = pathX[i], py0 = pathY[i], px1 = pathX[i1], py1 = pathY[i1];
                float innerHalf = halfThick, outerHalf = halfThick + aaBorder;

                v[0] = { px0 - m0x * outerHalf, py0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[1] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[2] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[3] = { px0 - m0x * outerHalf, py0 - m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[4] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[5] = { px1 - m1x * outerHalf, py1 - m1y * outerHalf, 1.0f, aaFlag, c, 0, params };

                v[6] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[7] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[8] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[9] = { px0 - m0x * innerHalf, py0 - m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[10] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[11] = { px1 - m1x * innerHalf, py1 - m1y * innerHalf, 0.0f, aaFlag, c, 0, params };

                v[12] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[13] = { px0 + m0x * outerHalf, py0 + m0y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[14] = { px1 + m1x * outerHalf, py1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[15] = { px0 + m0x * innerHalf, py0 + m0y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v[16] = { px1 + m1x * outerHalf, py1 + m1y * outerHalf, 1.0f, aaFlag, c, 0, params };
                v[17] = { px1 + m1x * innerHalf, py1 + m1y * innerHalf, 0.0f, aaFlag, c, 0, params };
                v += 18;
            }
            frame.writeOffset += segments * 18;
        }
        else {
            if (frame.writeOffset + segments * 6 > MAX_VERTICES) return;
            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            for (int i = 0; i < segments; i++) {
                int i1 = i + 1;
                float m0x = miterX[i] * miterLen[i], m0y = miterY[i] * miterLen[i];
                float m1x = miterX[i1] * miterLen[i1], m1y = miterY[i1] * miterLen[i1];
                float px0 = pathX[i], py0 = pathY[i], px1 = pathX[i1], py1 = pathY[i1];

                v[0] = { px0 - m0x * halfThick, py0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[1] = { px0 + m0x * halfThick, py0 + m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[2] = { px1 + m1x * halfThick, py1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[3] = { px0 - m0x * halfThick, py0 - m0y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[4] = { px1 + m1x * halfThick, py1 + m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v[5] = { px1 - m1x * halfThick, py1 - m1y * halfThick, 0.0f, 0.0f, c, 0, params };
                v += 6;
            }
            frame.writeOffset += segments * 6;
        }
    }

    inline void Context::DrawRectGradient(float x, float y, float w, float h, Color topColor, Color bottomColor) {
        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t ct = topColor.Pack();
        uint32_t cb = bottomColor.Pack();
        uint32_t params = PACK_PARAMS(0);

        // Triangle 1
        v[0] = { x, y, 0, 0, ct, 0, params };
        v[1] = { x + w, y, 0, 0, ct, 0, params };
        v[2] = { x + w, y + h, 0, 0, cb, 0, params };

        // Triangle 2
        v[3] = { x, y, 0, 0, ct, 0, params };
        v[4] = { x + w, y + h, 0, 0, cb, 0, params };
        v[5] = { x, y + h, 0, 0, cb, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawRectGradientH(float x, float y, float w, float h, Color leftColor, Color rightColor) {
        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t cl = leftColor.Pack();
        uint32_t cr = rightColor.Pack();
        uint32_t params = PACK_PARAMS(0);

        // Triangle 1
        v[0] = { x, y, 0, 0, cl, 0, params };
        v[1] = { x + w, y, 0, 0, cr, 0, params };
        v[2] = { x + w, y + h, 0, 0, cr, 0, params };

        // Triangle 2
        v[3] = { x, y, 0, 0, cl, 0, params };
        v[4] = { x + w, y + h, 0, 0, cr, 0, params };
        v[5] = { x, y + h, 0, 0, cl, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawRectShadow(float x, float y, float w, float h, float radius, float offsetX, float offsetY, Color color) {
        // Draw soft shadow using Gaussian-like falloff
        uint8_t baseAlpha = color.a;
        const int layers = 12;  // More layers for smoother gradient

        // Pre-calculate reciprocals for optimization (multiply is faster than divide)
        const float rcpLayers = 1.0f / layers;
        const float radiusPerLayer = radius * rcpLayers;

        for (int i = layers; i > 0; i--) {
            // Gaussian-like falloff: stronger in center, fades to edges
            float t = i * rcpLayers;  // 0.0 to 1.0
            float gaussianFalloff = t * t;  // Quadratic falloff for smooth blur

            float offset = (layers - i) * radiusPerLayer;
            float alpha = gaussianFalloff * baseAlpha;

            Color layerColor(color.r, color.g, color.b, (uint8_t)alpha);
            DrawRect(x + offsetX - offset, y + offsetY - offset, w + offset * 2, h + offset * 2, layerColor);
        }
    }

    inline void Context::DrawLineDashed(float x0, float y0, float x1, float y1, float thickness, float dashLength, float gapLength, Color color) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        float totalLength = sqrtf(dx * dx + dy * dy);
        if (totalLength < 0.001f) return;

        // Pre-calculate reciprocal for optimization (multiply is faster than divide)
        float rcpLength = 1.0f / totalLength;
        float dirX = dx * rcpLength;
        float dirY = dy * rcpLength;
        const float dashCycle = dashLength + gapLength;
        float currentPos = 0.0f;

        while (currentPos < totalLength) {
            float dashEnd = currentPos + dashLength;
            if (dashEnd > totalLength) dashEnd = totalLength;

            float sx = x0 + dirX * currentPos;
            float sy = y0 + dirY * currentPos;
            float ex = x0 + dirX * dashEnd;
            float ey = y0 + dirY * dashEnd;

            DrawLine(sx, sy, ex, ey, thickness, color);

            currentPos += dashCycle;
        }
    }

    inline void Context::DrawTextMultiColor(const char* text, float x, float y, const char* fontName, float fontSize, const Color* colors, int colorCount, Color outlineColor, float outlineThickness, TextAlign align) {
        if (!text || !*text || colorCount == 0) return;

        // Calculate alignment offset
        float startX = x;
        if (align == TextAlign::Center) {
            float textWidth = MeasureText(text, fontName, fontSize, outlineThickness);
            startX = x - textWidth * 0.5f;
        }
        else if (align == TextAlign::Right) {
            float textWidth = MeasureText(text, fontName, fontSize, outlineThickness);
            startX = x - textWidth;
        }

        FrameContext& frame = m_frames[m_currentFrame];
        float cursorX = startX;
        uint32_t oc = outlineColor.Pack();
        uint32_t params = PACK_PARAMS(1);  // Text primitive with clip index
        int charIndex = 0;

        // Optionally pixel-snap for sharper static text
        float baseY = m_textPixelSnap ? floorf(y + 0.5f) : y;

        while (*text) {
            Color currentColor = colors[charIndex % colorCount];
            uint32_t c = currentColor.Pack();

            uint32_t codepoint = DecodeUTF8(text);
            GlyphInfo* glyph = GetOrCreateGlyph(fontName, fontSize, codepoint, outlineThickness);
            if (!glyph) { charIndex++; continue; }

            if (frame.writeOffset + 6 > MAX_VERTICES) break;

            // Optionally pixel-snap for sharpness
            float glyphX = m_textPixelSnap ? floorf(cursorX + glyph->bearingX + 0.5f) : (cursorX + glyph->bearingX);
            float glyphY = baseY - glyph->bearingY;
            float x0 = glyphX;
            float y0 = glyphY;
            float x1 = glyphX + glyph->width;
            float y1 = glyphY + glyph->height;

            UnifiedVertex* v = frame.persistentMap + frame.writeOffset;

            v[0] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[1] = { x1, y0, glyph->u1, glyph->v0, c, oc, params };
            v[2] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[3] = { x0, y0, glyph->u0, glyph->v0, c, oc, params };
            v[4] = { x1, y1, glyph->u1, glyph->v1, c, oc, params };
            v[5] = { x0, y1, glyph->u0, glyph->v1, c, oc, params };

            frame.writeOffset += 6;
            cursorX += glyph->advanceX;
            charIndex++;
        }
    }

    // ============================================================================
    // FLUSH - SINGLE DRAW CALL FOR ENTIRE FRAME
    // ============================================================================

    inline void __attribute__((noinline)) Context::Flush() {
        FrameContext& frame = m_frames[m_currentFrame];

        if (frame.writeOffset == 0) return;  // Nothing to draw

        // Upload text atlas if glyphs were added this frame
        if (m_atlas.needsUpload) {
            D3D11_MAPPED_SUBRESOURCE mapped;
            m_context->Map(m_atlas.texture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
            memcpy(mapped.pData, m_atlas.cpuData.get(), m_atlas.atlasSize * m_atlas.atlasSize * 2);  // R8G8
            m_context->Unmap(m_atlas.texture, 0);
            m_atlas.needsUpload = false;
        }

        // Upload texture atlas if textures were added this frame
        if (m_textureAtlas.needsUpload) {
            D3D11_MAPPED_SUBRESOURCE mapped;
            m_context->Map(m_textureAtlas.texture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
            memcpy(mapped.pData, m_textureAtlas.cpuData.get(), m_textureAtlas.atlasSize * m_textureAtlas.atlasSize * 4);  // RGBA
            m_context->Unmap(m_textureAtlas.texture, 0);
            m_textureAtlas.needsUpload = false;
        }

        // Update constant buffer (only if screen size changed)
        if (m_cbDirty) {
            D3D11_MAPPED_SUBRESOURCE mapped;
            m_context->Map(m_screenSizeCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
            // Upload reciprocal screen size for optimized vertex shader (multiply is faster than divide)
            ((float*)mapped.pData)[0] = 1.0f / m_screenWidth;
            ((float*)mapped.pData)[1] = 1.0f / m_screenHeight;
            m_context->Unmap(m_screenSizeCB, 0);
            m_cbDirty = false;
        }

        // Upload clip rects if any were used this frame (only upload used rects)
        if (m_clipRectsDirty && m_clipNextIndex > 1) {
            D3D11_MAPPED_SUBRESOURCE mapped;
            m_context->Map(m_clipRectsCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
            // Pack as float4 array: (x, y, w, h) per rect - only upload used indices
            float* dst = (float*)mapped.pData;
            for (int i = 0; i < m_clipNextIndex; i++) {
                dst[i * 4 + 0] = m_clipRects[i].x;
                dst[i * 4 + 1] = m_clipRects[i].y;
                dst[i * 4 + 2] = m_clipRects[i].w;
                dst[i * 4 + 3] = m_clipRects[i].h;
            }
            m_context->Unmap(m_clipRectsCB, 0);
            m_clipRectsDirty = false;
        }

        // Set immutable state (only once per context lifetime OR after resize)
        if (!m_stateInitialized) {
            m_context->OMSetBlendState(m_blendState, nullptr, 0xFFFFFFFF);
            m_context->OMSetDepthStencilState(m_depthStencilState, 0);
            m_context->IASetInputLayout(m_unifiedLayout);
            m_context->VSSetShader(m_unifiedVS, nullptr, 0);
            m_context->PSSetShader(m_unifiedPS, nullptr, 0);
            m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            // Bind both atlases: t0 = text atlas, t1 = texture atlas
            ID3D11ShaderResourceView* srvs[2] = { m_atlas.srv, m_textureAtlas.srv };
            m_context->PSSetShaderResources(0, 2, srvs);
            m_context->VSSetConstantBuffers(0, 1, &m_screenSizeCB);  // Bind screen size CB
            m_context->PSSetConstantBuffers(1, 1, &m_clipRectsCB);   // Bind clip rects CB to PS
            m_stateInitialized = true;
        }

        // Set sampler state only when changed (avoid redundant D3D11 calls)
        if (m_textAADirty) {
            ID3D11SamplerState* sampler = m_textAA ? m_samplerStateAA : m_samplerState;
            m_context->PSSetSamplers(0, 1, &sampler);
            m_textAADirty = false;
        }

        // Set rasterizer state (with or without scissor)
        m_context->RSSetState(m_scissorEnabled ? m_rasterizerStateScissor : m_rasterizerState);
        if (m_scissorEnabled) {
            m_context->RSSetScissorRects(1, &m_scissorRect);
        }

        // Update viewport
        D3D11_VIEWPORT vp = { 0, 0, m_screenWidth, m_screenHeight, 0, 1 };
        m_context->RSSetViewports(1, &vp);

        // Set vertex buffer (changes per frame due to triple buffering)
        UINT stride = sizeof(UnifiedVertex);
        UINT offset = 0;
        m_context->IASetVertexBuffers(0, 1, &frame.vertexBuffer, &stride, &offset);

        // Single draw call for entire frame
        m_context->Draw(frame.writeOffset, 0);

        // Save TOTAL vertex count for display on next frame
        m_completedFrameVertexCount = frame.writeOffset;

        // Signal GPU completion
        m_context->End(frame.fence);
        frame.gpuBusy = true;

        // Advance to next frame buffer
        m_currentFrame = (m_currentFrame + 1) % 3;

        // Wait for next buffer to be ready (GPU must finish with it before we write)
        FrameContext& nextFrame = m_frames[m_currentFrame];
        if (nextFrame.gpuBusy) {
            // Poll for GPU completion (should be instant with triple buffering)
            BOOL data = FALSE;
            // while (m_context->GetData(nextFrame.fence, &data, sizeof(BOOL), 0) != S_OK || !data) {
             //    _mm_pause();
            // }
            nextFrame.gpuBusy = false;
        }

        nextFrame.writeOffset = 0;  // Reset for new frame
    }

    inline float Context::GetVertexUsagePercent() const {
        return (float)m_completedFrameVertexCount / (float)MAX_VERTICES * 100.0f;
    }

    inline float Context::GetTextAtlasUsagePercent() const {
        // Calculate based on packer position (approximation - actual usage may be less due to packing gaps)
        const RectPacker& p = m_atlas.packer;
        float totalPixels = (float)(m_atlas.atlasSize * m_atlas.atlasSize);
        float usedPixels = (float)(p.currentY * m_atlas.atlasSize + p.currentX * p.currentRowHeight);
        return (usedPixels / totalPixels) * 100.0f;
    }

    inline float Context::GetTextureAtlasUsagePercent() const {
        const RectPacker& p = m_textureAtlas.packer;
        float totalPixels = (float)(m_textureAtlas.atlasSize * m_textureAtlas.atlasSize);
        float usedPixels = (float)(p.currentY * m_textureAtlas.atlasSize + p.currentX * p.currentRowHeight);
        return (usedPixels / totalPixels) * 100.0f;
    }

    inline bool Context::GetTextureSize(uint32_t textureId, float& outWidth, float& outHeight) const {
        auto it = m_textures.find(textureId);
        if (it == m_textures.end() || !it->second.valid) return false;
        outWidth = it->second.width;
        outHeight = it->second.height;
        return true;
    }

    inline bool Context::GetAnimatedTextureSize(uint32_t animId, float& outWidth, float& outHeight) const {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return false;
        outWidth = it->second.width;
        outHeight = it->second.height;
        return true;
    }

    inline void Context::SetScissorRect(float x, float y, float w, float h) {
        m_scissorEnabled = true;
        m_scissorRect.left = (LONG)x;
        m_scissorRect.top = (LONG)y;
        m_scissorRect.right = (LONG)(x + w);
        m_scissorRect.bottom = (LONG)(y + h);
    }

    inline void Context::ClearScissorRect() {
        m_scissorEnabled = false;
    }

    // ============================================================================
    // CLIP RECT STACK - GPU-accelerated clipping with intersection
    // ============================================================================

    inline void Context::PushClipRect(float x, float y, float w, float h) {
        // Check if we have room for another clip rect this frame
        if (m_clipNextIndex >= MAX_CLIP_RECTS) return;
        if (m_clipStackDepth >= MAX_CLIP_RECTS) return;

        // Calculate intersection with parent clip rect (if any)
        if (m_clipStackDepth > 0) {
            int parentIndex = m_clipIndexStack[m_clipStackDepth - 1];
            const ClipRect& parent = m_clipRects[parentIndex];
            // Intersect with parent
            float newLeft = (x > parent.x) ? x : parent.x;
            float newTop = (y > parent.y) ? y : parent.y;
            float parentRight = parent.x + parent.w;
            float parentBottom = parent.y + parent.h;
            float newRight = ((x + w) < parentRight) ? (x + w) : parentRight;
            float newBottom = ((y + h) < parentBottom) ? (y + h) : parentBottom;

            // Clamp to valid rect (width/height >= 0)
            float newW = newRight - newLeft;
            float newH = newBottom - newTop;
            if (newW < 0) newW = 0;
            if (newH < 0) newH = 0;

            x = newLeft;
            y = newTop;
            w = newW;
            h = newH;
        }

        // Allocate a new unique index for this clip rect
        int newIndex = m_clipNextIndex++;
        m_clipRects[newIndex] = { x, y, w, h };

        // Push the index onto the stack
        m_clipIndexStack[m_clipStackDepth++] = newIndex;
        m_clipRectsDirty = true;
    }

    inline void Context::PopClipRect() {
        if (m_clipStackDepth > 0) {
            m_clipStackDepth--;
            // Note: We don't decrement m_clipNextIndex - each Push gets a unique index
            // This is essential for deferred rendering where multiple regions share indices
        }
    }

    inline void Context::ClearClipStack() {
        m_clipStackDepth = 0;
        m_clipNextIndex = 1;  // Reset allocation (index 0 = no clipping)
    }

    // ============================================================================
    // TEXTURE API IMPLEMENTATION
    // ============================================================================

    inline uint32_t Context::RegisterTexture(const uint8_t* rgbaData, int width, int height) {
        if (!rgbaData || width <= 0 || height <= 0) return 0;

        // Pack texture into atlas
        int packX, packY;
        if (!m_textureAtlas.packer.Pack(width, height, packX, packY)) {
            return 0;  // Atlas full
        }

        // Copy texture data to atlas CPU buffer (row by row)
        for (int y = 0; y < height; y++) {
            int srcOffset = y * width * 4;
            int dstOffset = ((packY + y) * m_textureAtlas.atlasSize + packX) * 4;
            memcpy(m_textureAtlas.cpuData.get() + dstOffset, rgbaData + srcOffset, width * 4);
        }

        // Calculate UV coordinates
        float atlasSize = (float)m_textureAtlas.atlasSize;
        TextureHandle handle;
        handle.u0 = (float)packX / atlasSize;
        handle.v0 = (float)packY / atlasSize;
        handle.u1 = (float)(packX + width) / atlasSize;
        handle.v1 = (float)(packY + height) / atlasSize;
        handle.width = (float)width;
        handle.height = (float)height;
        handle.valid = true;

        // Store handle and return ID
        uint32_t textureId = m_nextTextureId++;
        m_textures[textureId] = handle;

        m_textureAtlas.needsUpload = true;
        return textureId;
    }

    inline uint32_t Context::RegisterTextureFromMemory(const void* data, size_t dataSize) {
        if (!data || dataSize == 0) return 0;

        // Lazy-init WIC factory (fast path for subsequent calls)
        if (!m_wicFactory) {
            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_wicFactory)))) {
                return 0;
            }
        }

        // Create stream from memory (no copy - wraps existing buffer)
        ComPtr<IWICStream> stream;
        if (FAILED(m_wicFactory->CreateStream(&stream))) return 0;
        if (FAILED(stream->InitializeFromMemory((BYTE*)data, (DWORD)dataSize))) return 0;

        // Create decoder (auto-detects format: PNG/JPEG/BMP/WEBP/GIF/TIFF)
        ComPtr<IWICBitmapDecoder> decoder;
        if (FAILED(m_wicFactory->CreateDecoderFromStream(stream.ptr, nullptr,
            WICDecodeMetadataCacheOnDemand, &decoder))) return 0;

        // Get first frame
        ComPtr<IWICBitmapFrameDecode> frame;
        if (FAILED(decoder->GetFrame(0, &frame))) return 0;

        // Convert to 32bpp RGBA
        ComPtr<IWICFormatConverter> converter;
        if (FAILED(m_wicFactory->CreateFormatConverter(&converter))) return 0;
        if (FAILED(converter->Initialize(frame.ptr, GUID_WICPixelFormat32bppRGBA,
            WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return 0;

        // Get dimensions and copy pixels using reusable decode buffer
        UINT width, height;
        converter->GetSize(&width, &height);

        size_t pixelSize = (size_t)width * height * 4;
        uint8_t* pixels = EnsureImageBuffer(pixelSize);
        if (!pixels) return 0;
        if (FAILED(converter->CopyPixels(nullptr, width * 4,
            (UINT)pixelSize, pixels))) return 0;

        // All COM objects auto-released by ComPtr destructors
        return RegisterTexture(pixels, (int)width, (int)height);
    }

    inline void Context::UnregisterTexture(uint32_t textureId) {
        auto it = m_textures.find(textureId);
        if (it != m_textures.end()) {
            it->second.valid = false;
        }
    }

    inline void Context::ClearTextureAtlas() {
        // Reset packer and clear texture map
        m_textureAtlas.packer = RectPacker(m_textureAtlas.atlasSize, m_textureAtlas.atlasSize);
        m_textures.clear();
        m_nextTextureId = 1;

        // Clear animated textures as well (their frames are in the atlas)
        m_animatedTextures.clear();
        m_nextAnimatedTextureId = 1;

        // Zero out CPU data (RGBA = 4 bytes per pixel)
        memset(m_textureAtlas.cpuData.get(), 0, (size_t)m_textureAtlas.atlasSize * m_textureAtlas.atlasSize * 4);
        m_textureAtlas.needsUpload = true;
    }

    inline void Context::DrawTexture(uint32_t textureId, float x, float y, float w, float h, Color tint) {
        auto it = m_textures.find(textureId);
        if (it == m_textures.end() || !it->second.valid) return;

        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        const TextureHandle& tex = it->second;
        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t c = tint.Pack();
        uint32_t params = PACK_PARAMS(2);  // Texture primitive type

        float x1 = x + w, y1 = y + h;

        v[0] = { x,  y,  tex.u0, tex.v0, c, 0, params };
        v[1] = { x1, y,  tex.u1, tex.v0, c, 0, params };
        v[2] = { x1, y1, tex.u1, tex.v1, c, 0, params };
        v[3] = { x,  y,  tex.u0, tex.v0, c, 0, params };
        v[4] = { x1, y1, tex.u1, tex.v1, c, 0, params };
        v[5] = { x,  y1, tex.u0, tex.v1, c, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawTextureRect(uint32_t textureId, float x, float y, float w, float h,
        float srcX, float srcY, float srcW, float srcH, Color tint) {
        auto it = m_textures.find(textureId);
        if (it == m_textures.end() || !it->second.valid) return;

        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        const TextureHandle& tex = it->second;
        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t c = tint.Pack();
        uint32_t params = PACK_PARAMS(2);  // Texture primitive type

        // Calculate source rect UVs within the texture's atlas region
        float texW = tex.width;
        float texH = tex.height;

        // Convert source rect to UV offsets within texture
        float su0 = tex.u0 + (srcX / texW) * (tex.u1 - tex.u0);
        float sv0 = tex.v0 + (srcY / texH) * (tex.v1 - tex.v0);
        float su1 = tex.u0 + ((srcX + srcW) / texW) * (tex.u1 - tex.u0);
        float sv1 = tex.v0 + ((srcY + srcH) / texH) * (tex.v1 - tex.v0);

        float x1 = x + w, y1 = y + h;

        v[0] = { x,  y,  su0, sv0, c, 0, params };
        v[1] = { x1, y,  su1, sv0, c, 0, params };
        v[2] = { x1, y1, su1, sv1, c, 0, params };
        v[3] = { x,  y,  su0, sv0, c, 0, params };
        v[4] = { x1, y1, su1, sv1, c, 0, params };
        v[5] = { x,  y1, su0, sv1, c, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawMaskAlpha(uint32_t textureId, float x, float y, float w, float h, Color color) {
        auto it = m_textures.find(textureId);
        if (it == m_textures.end() || !it->second.valid) return;

        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        const TextureHandle& tex = it->second;
        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(3);

        float x1 = x + w, y1 = y + h;

        v[0] = { x,  y,  tex.u0, tex.v0, c, 0, params };
        v[1] = { x1, y,  tex.u1, tex.v0, c, 0, params };
        v[2] = { x1, y1, tex.u1, tex.v1, c, 0, params };
        v[3] = { x,  y,  tex.u0, tex.v0, c, 0, params };
        v[4] = { x1, y1, tex.u1, tex.v1, c, 0, params };
        v[5] = { x,  y1, tex.u0, tex.v1, c, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawMaskLuminance(uint32_t textureId, float x, float y, float w, float h, Color color) {
        auto it = m_textures.find(textureId);
        if (it == m_textures.end() || !it->second.valid) return;

        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        const TextureHandle& tex = it->second;
        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t c = color.Pack();
        uint32_t params = PACK_PARAMS(4);

        float x1 = x + w, y1 = y + h;

        v[0] = { x,  y,  tex.u0, tex.v0, c, 0, params };
        v[1] = { x1, y,  tex.u1, tex.v0, c, 0, params };
        v[2] = { x1, y1, tex.u1, tex.v1, c, 0, params };
        v[3] = { x,  y,  tex.u0, tex.v0, c, 0, params };
        v[4] = { x1, y1, tex.u1, tex.v1, c, 0, params };
        v[5] = { x,  y1, tex.u0, tex.v1, c, 0, params };

        frame.writeOffset += 6;
    }

    inline void Context::DrawMaskAlphaOutline(uint32_t textureId, float x, float y, float w, float h,
        Color maskColor, Color outlineColor, float thickness) {
        auto it = m_textures.find(textureId);
        if (it == m_textures.end() || !it->second.valid) return;

        FrameContext& frame = m_frames[m_currentFrame];
        if (frame.writeOffset + 6 > MAX_VERTICES) return;

        const TextureHandle& tex = it->second;
        UnifiedVertex* v = frame.persistentMap + frame.writeOffset;
        uint32_t mc = maskColor.Pack();
        uint32_t oc = outlineColor.Pack();

        // Encode thickness in bits 12-14 (0-7 maps to 0.5-4.0 pixels)
        // Clamp thickness to 0.5-4.0 range, then convert to 0-7
        float clampedThickness = thickness < 0.5f ? 0.5f : (thickness > 4.0f ? 4.0f : thickness);
        uint32_t thicknessBits = (uint32_t)((clampedThickness - 0.5f) * 2.0f + 0.5f);
        if (thicknessBits > 7) thicknessBits = 7;

        // Primitive type 5 = mask with outline, bits 12-14 = thickness
        uint32_t params = PACK_PARAMS(5) | (thicknessBits << 12);

        float x1 = x + w, y1 = y + h;

        v[0] = { x,  y,  tex.u0, tex.v0, mc, oc, params };
        v[1] = { x1, y,  tex.u1, tex.v0, mc, oc, params };
        v[2] = { x1, y1, tex.u1, tex.v1, mc, oc, params };
        v[3] = { x,  y,  tex.u0, tex.v0, mc, oc, params };
        v[4] = { x1, y1, tex.u1, tex.v1, mc, oc, params };
        v[5] = { x,  y1, tex.u0, tex.v1, mc, oc, params };

        frame.writeOffset += 6;
    }

    // ============================================================================
    // ANIMATED TEXTURE API IMPLEMENTATION
    // ============================================================================

    inline uint32_t Context::RegisterAnimatedTextureFromMemory(const void* data, size_t dataSize) {
        if (!data || dataSize == 0) return 0;

        // Lazy-init WIC factory
        if (!m_wicFactory) {
            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_wicFactory)))) {
                return 0;
            }
        }

        // Create stream from memory
        ComPtr<IWICStream> stream;
        if (FAILED(m_wicFactory->CreateStream(&stream))) return 0;
        if (FAILED(stream->InitializeFromMemory((BYTE*)data, (DWORD)dataSize))) return 0;

        // Create decoder
        ComPtr<IWICBitmapDecoder> decoder;
        if (FAILED(m_wicFactory->CreateDecoderFromStream(stream.ptr, nullptr,
            WICDecodeMetadataCacheOnDemand, &decoder))) return 0;

        // Get frame count
        UINT frameCount = 0;
        if (FAILED(decoder->GetFrameCount(&frameCount)) || frameCount == 0) return 0;

        // Get global/logical screen size from GIF metadata
        UINT canvasWidth = 0, canvasHeight = 0;
        ComPtr<IWICMetadataQueryReader> globalMeta;
        if (SUCCEEDED(decoder->GetMetadataQueryReader(&globalMeta))) {
            PROPVARIANT propVar;
            PropVariantInit(&propVar);
            if (SUCCEEDED(globalMeta->GetMetadataByName(L"/logscrdesc/Width", &propVar)) && propVar.vt == VT_UI2) {
                canvasWidth = propVar.uiVal;
            }
            PropVariantClear(&propVar);
            PropVariantInit(&propVar);
            if (SUCCEEDED(globalMeta->GetMetadataByName(L"/logscrdesc/Height", &propVar)) && propVar.vt == VT_UI2) {
                canvasHeight = propVar.uiVal;
            }
            PropVariantClear(&propVar);
        }

        // Fallback: get size from first frame if metadata unavailable
        if (canvasWidth == 0 || canvasHeight == 0) {
            ComPtr<IWICBitmapFrameDecode> firstFrame;
            if (SUCCEEDED(decoder->GetFrame(0, &firstFrame))) {
                firstFrame->GetSize(&canvasWidth, &canvasHeight);
            }
        }
        if (canvasWidth == 0 || canvasHeight == 0) return 0;

        AnimatedTextureHandle anim = {};
        anim.frameCount = 0;
        anim.loopCount = 0;  // Default infinite loop
        anim.currentTime = 0.0;
        anim.currentFrame = 0;
        anim.loopCounter = 0;
        anim.playing = true;
        anim.valid = true;
        anim.width = (float)canvasWidth;
        anim.height = (float)canvasHeight;

        // Limit frames to MAX_ANIMATION_FRAMES
        UINT maxFrames = (frameCount < MAX_ANIMATION_FRAMES) ? frameCount : MAX_ANIMATION_FRAMES;

        // Allocate canvas buffer for frame compositing (RGBA)
        size_t canvasSize = (size_t)canvasWidth * canvasHeight * 4;
        std::vector<uint8_t> canvas(canvasSize, 0);          // Current composited canvas
        std::vector<uint8_t> previousCanvas(canvasSize, 0);  // For disposal method 3 (restore to previous)

        // Process each frame with proper compositing
        for (UINT i = 0; i < maxFrames; i++) {
            ComPtr<IWICBitmapFrameDecode> frame;
            if (FAILED(decoder->GetFrame(i, &frame))) continue;

            // Get frame metadata
            uint32_t delay = 100;  // Default 100ms
            uint32_t disposal = 0; // 0=unspecified, 1=none, 2=background, 3=previous
            UINT frameLeft = 0, frameTop = 0;
            UINT frameWidth = 0, frameHeight = 0;
            frame->GetSize(&frameWidth, &frameHeight);

            ComPtr<IWICMetadataQueryReader> metaReader;
            if (SUCCEEDED(frame->GetMetadataQueryReader(&metaReader))) {
                PROPVARIANT propVar;

                // Get delay
                PropVariantInit(&propVar);
                if (SUCCEEDED(metaReader->GetMetadataByName(L"/grctlext/Delay", &propVar)) && propVar.vt == VT_UI2) {
                    delay = propVar.uiVal * 10;  // Convert to milliseconds
                    if (delay == 0) delay = 100;  // GIF spec: 0 means use default
                }
                PropVariantClear(&propVar);

                // Get disposal method
                PropVariantInit(&propVar);
                if (SUCCEEDED(metaReader->GetMetadataByName(L"/grctlext/Disposal", &propVar)) && propVar.vt == VT_UI1) {
                    disposal = propVar.bVal;
                }
                PropVariantClear(&propVar);

                // Get frame position
                PropVariantInit(&propVar);
                if (SUCCEEDED(metaReader->GetMetadataByName(L"/imgdesc/Left", &propVar)) && propVar.vt == VT_UI2) {
                    frameLeft = propVar.uiVal;
                }
                PropVariantClear(&propVar);
                PropVariantInit(&propVar);
                if (SUCCEEDED(metaReader->GetMetadataByName(L"/imgdesc/Top", &propVar)) && propVar.vt == VT_UI2) {
                    frameTop = propVar.uiVal;
                }
                PropVariantClear(&propVar);
            }

            // Convert frame to RGBA
            ComPtr<IWICFormatConverter> converter;
            if (FAILED(m_wicFactory->CreateFormatConverter(&converter))) continue;
            if (FAILED(converter->Initialize(frame.ptr, GUID_WICPixelFormat32bppRGBA,
                WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) continue;

            // Decode frame pixels
            size_t framePixelSize = (size_t)frameWidth * frameHeight * 4;
            uint8_t* framePixels = EnsureImageBuffer(framePixelSize);
            if (!framePixels) continue;
            if (FAILED(converter->CopyPixels(nullptr, frameWidth * 4,
                (UINT)framePixelSize, framePixels))) continue;

            // Save canvas state before compositing (for disposal method 3)
            if (disposal == 3) {
                memcpy(previousCanvas.data(), canvas.data(), canvasSize);
            }

            // Composite frame onto canvas (only overwrite where frame alpha > 0)
            for (UINT fy = 0; fy < frameHeight; fy++) {
                UINT canvasY = frameTop + fy;
                if (canvasY >= canvasHeight) break;

                for (UINT fx = 0; fx < frameWidth; fx++) {
                    UINT canvasX = frameLeft + fx;
                    if (canvasX >= canvasWidth) break;

                    size_t srcIdx = ((size_t)fy * frameWidth + fx) * 4;
                    size_t dstIdx = ((size_t)canvasY * canvasWidth + canvasX) * 4;

                    uint8_t srcAlpha = framePixels[srcIdx + 3];
                    if (srcAlpha > 0) {
                        // Overwrite canvas pixel with frame pixel
                        canvas[dstIdx + 0] = framePixels[srcIdx + 0];
                        canvas[dstIdx + 1] = framePixels[srcIdx + 1];
                        canvas[dstIdx + 2] = framePixels[srcIdx + 2];
                        canvas[dstIdx + 3] = framePixels[srcIdx + 3];
                    }
                    // If srcAlpha == 0, keep existing canvas pixel (transparent pixels don't overwrite)
                }
            }

            // Register the composited canvas as this frame's texture
            uint32_t frameId = RegisterTexture(canvas.data(), (int)canvasWidth, (int)canvasHeight);
            if (frameId == 0) continue;

            anim.frameIds[anim.frameCount] = frameId;
            anim.delays[anim.frameCount] = delay;
            anim.frameCount++;

            // Apply disposal method for next frame
            switch (disposal) {
                case 2:  // Restore to background (clear the frame area)
                    for (UINT fy = 0; fy < frameHeight; fy++) {
                        UINT canvasY = frameTop + fy;
                        if (canvasY >= canvasHeight) break;
                        for (UINT fx = 0; fx < frameWidth; fx++) {
                            UINT canvasX = frameLeft + fx;
                            if (canvasX >= canvasWidth) break;
                            size_t dstIdx = ((size_t)canvasY * canvasWidth + canvasX) * 4;
                            canvas[dstIdx + 0] = 0;
                            canvas[dstIdx + 1] = 0;
                            canvas[dstIdx + 2] = 0;
                            canvas[dstIdx + 3] = 0;
                        }
                    }
                    break;
                case 3:  // Restore to previous
                    memcpy(canvas.data(), previousCanvas.data(), canvasSize);
                    break;
                // case 0, 1: Do nothing, keep current canvas for next frame
            }
        }

        if (anim.frameCount == 0) return 0;

        // Store and return ID
        uint32_t animId = m_nextAnimatedTextureId++;
        m_animatedTextures[animId] = std::move(anim);
        return animId;
    }

    inline void Context::DrawAnimatedTexture(uint32_t animId, float x, float y, float w, float h,
        float deltaTime, Color tint) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return;

        AnimatedTextureHandle& anim = it->second;

        // Advance time if playing
        if (anim.playing && deltaTime > 0.0f) {
            anim.currentTime += deltaTime * 1000.0;  // Convert to milliseconds

            // Calculate total duration for current loop
            double frameEndTime = 0.0;
            for (uint32_t i = 0; i <= anim.currentFrame && i < anim.frameCount; i++) {
                frameEndTime += anim.delays[i];
            }

            // Advance frames
            while (anim.currentTime >= frameEndTime && anim.currentFrame < anim.frameCount) {
                anim.currentFrame++;
                if (anim.currentFrame >= anim.frameCount) {
                    // Loop or stop
                    if (anim.loopCount == 0 || anim.loopCounter < anim.loopCount - 1) {
                        anim.currentFrame = 0;
                        anim.currentTime = 0.0;
                        anim.loopCounter++;
                        frameEndTime = anim.delays[0];
                    }
                    else {
                        anim.currentFrame = anim.frameCount - 1;
                        anim.playing = false;
                        break;
                    }
                }
                else {
                    frameEndTime += anim.delays[anim.currentFrame];
                }
            }
        }

        // Draw current frame
        if (anim.currentFrame < anim.frameCount) {
            DrawTexture(anim.frameIds[anim.currentFrame], x, y, w, h, tint);
        }
    }

    inline void Context::SetAnimationTime(uint32_t animId, float timeSeconds) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return;

        AnimatedTextureHandle& anim = it->second;
        double timeMs = timeSeconds * 1000.0;

        // Calculate total duration
        double totalDuration = 0.0;
        for (uint32_t i = 0; i < anim.frameCount; i++) totalDuration += anim.delays[i];

        // Wrap time for looping
        if (totalDuration > 0 && (anim.loopCount == 0 || timeMs < totalDuration * anim.loopCount)) {
            timeMs = fmod(timeMs, totalDuration);
        }

        // Find corresponding frame
        anim.currentTime = timeMs;
        anim.currentFrame = 0;
        double accumulated = 0.0;
        for (uint32_t i = 0; i < anim.frameCount; i++) {
            accumulated += anim.delays[i];
            if (timeMs < accumulated) {
                anim.currentFrame = i;
                break;
            }
            if (i == anim.frameCount - 1) {
                anim.currentFrame = i;
            }
        }
    }

    inline void Context::ResetAnimation(uint32_t animId) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return;

        it->second.currentTime = 0.0;
        it->second.currentFrame = 0;
        it->second.loopCounter = 0;
        it->second.playing = true;
    }

    inline void Context::SetAnimationPlaying(uint32_t animId, bool playing) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return;
        it->second.playing = playing;
    }

    inline uint32_t Context::GetAnimationFrameCount(uint32_t animId) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return 0;
        return it->second.frameCount;
    }

    inline uint32_t Context::GetAnimationCurrentFrame(uint32_t animId) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return 0;
        return it->second.currentFrame;
    }

    inline float Context::GetAnimationDuration(uint32_t animId) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end() || !it->second.valid) return 0.0f;

        uint32_t totalMs = 0;
        for (uint32_t i = 0; i < it->second.frameCount; i++) totalMs += it->second.delays[i];
        return totalMs / 1000.0f;
    }

    inline void Context::UnregisterAnimatedTexture(uint32_t animId) {
        auto it = m_animatedTextures.find(animId);
        if (it == m_animatedTextures.end()) return;

        // Unregister all frame textures
        for (uint32_t i = 0; i < it->second.frameCount; i++) {
            UnregisterTexture(it->second.frameIds[i]);
        }

        it->second.valid = false;
        it->second.frameCount = 0;
    }

#undef PACK_PARAMS  // Clean up macro

} // namespace MinimalD3D11


inline MinimalD3D11::Context *g_draw;
