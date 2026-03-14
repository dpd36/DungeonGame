#pragma once
#include <string>

/**
 * DebugConfig
 * -----------
 * Hierarchical configuration structure for the engine's debug system.
 *
 * This mirrors the structure of DebugConfig.json and is populated by
 * DebugConfigLoader / DebugConfig::LoadConfig().
 *
 * SCRUM‑106 originally introduced the nested structure. We preserve it here.
 */
struct DebugConfig
{
    // ---------------------------------------------------------
    // Logging
    // ---------------------------------------------------------
    struct Logging
    {
        bool enabled = true;          // Master logging toggle
        std::string level = "info";   // "info", "debug", etc.
        bool fsm = true;              // FSM logging toggle
    } logging;

    // ---------------------------------------------------------
    // Overlay (DebugOverlay)
    // ---------------------------------------------------------
    struct Overlay
    {
        bool enabled = true;          // Master overlay toggle

        float opacity = 1.0f; // Overall transparency of the overlay (0.0 = invisible, 1.0 = fully opaque)
        float scale   = 1.0f; // Scale factor for the overlay (1.0 = normal size, 2.0 = double size, etc.)

        struct Player
        {
            bool position = true;
            bool velocity = true;
            bool facing = true;
            bool jumpBuffer = true;
            bool coyoteTimer = true;
        } player;

        struct FSMPanel
        {
            bool currentState = true;
            bool lastTransition = true;
            bool timeInState = true;
        } fsmPanel;

        struct Physics
        {
            bool collisions = true;
            bool grounded = true;
            bool raycasts = true;
        } physics;

        struct Chunks
        {
            bool loadedChunks = true;
            bool activeChunk = true;
            bool generationTime = true;
        } chunks;

        struct Performance
        {
            bool fps = true;
            bool frameTime = true;
            bool drawCalls = true;
        } performance;

    } overlay;

    // ---------------------------------------------------------
    // Rendering
    // ---------------------------------------------------------
    struct Rendering
    {
        bool showGrid = false;
        bool showChunkBounds = false;
        bool showTileIDs = false;
    } rendering;

    // ---------------------------------------------------------
    // Editor
    // ---------------------------------------------------------
    struct Editor
    {
        bool showDebugOverlay = true;
        bool snapToGrid = true;
    } editor;

    // ---------------------------------------------------------
    // Paths
    // ---------------------------------------------------------
    struct Paths
    {
        std::string assetRoot = "Assets/";
        std::string editorLayoutDir = "Config/Editor_layouts/";
    } paths;

    // ---------------------------------------------------------
    // Singleton Access
    // ---------------------------------------------------------
    static DebugConfig& Get();

    /**
     * LoadConfig(path)
     * Loads JSON config from disk and applies values to nested structures.
     * Missing or malformed fields fall back to defaults.
     */
    bool LoadConfig(const std::string& path);
};
