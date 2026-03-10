#pragma once
#include <string>

// -----------------------------------------------------------------------------
// DebugConfig
// Plain‑old‑data struct that mirrors DebugConfig.json exactly.
// SCRUM‑106: This is what DebugConfigLoader populates.
// -----------------------------------------------------------------------------
struct DebugConfig
{
    // -------------------------
    // Logging
    // -------------------------
    struct Logging
    {
        bool enabled = true;
        std::string level = "info";
        bool fsm = true;
    } logging;

    // -------------------------
    // Overlay
    // -------------------------
    struct Overlay
    {
        bool enabled = true;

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

    // -------------------------
    // Rendering
    // -------------------------
    struct Rendering
    {
        bool showGrid = false;
        bool showChunkBounds = false;
        bool showTileIDs = false;
    } rendering;

    // -------------------------
    // Editor
    // -------------------------
    struct Editor
    {
        bool showDebugOverlay = true;
        bool snapToGrid = true;
    } editor;

    // -------------------------
    // Paths
    // -------------------------
    struct Paths
    {

        std::string assetRoot = "Assets/";
        std::string editorLayoutDir = "Config/Editor_layouts/";
    } paths;
};

