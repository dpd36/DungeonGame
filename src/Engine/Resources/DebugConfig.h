#pragma once

#include <string>

/**
 * @struct DebugConfig
 * @brief Centralized configuration for all debug systems.
 *
 * This struct contains ONLY data.
 * It performs NO file I/O and NO JSON parsing.
 *
 * SystemLoader reads DebugConfig.json from disk.
 * DebugConfigLoader parses the JSON into a DebugConfig instance.
 * DebugOverlay applies the configuration globally.
 */

namespace Game
{
    struct DebugConfig
    {
        // ---------------------------------------------------------
        // Logging
        // ---------------------------------------------------------
        struct Logging
        {
            bool enabled       = true;
            std::string level  = "info";

            bool fsm        = false;
            bool input      = false;
            bool physics    = false;
            bool animation  = false;
            bool collision  = false;

            int targetEntity = 1;
        } logging;

        // ---------------------------------------------------------
        // Overlay Panels
        // ---------------------------------------------------------
        struct Overlay
        {
            bool enabled = true;
            float opacity = 1.0f;
            float scale   = 1.0f;

            struct EntityPanel
            {
                bool enabled  = true;
                bool entityId = true;
                bool position = true;
                bool velocity = true;
                bool facing   = true;
            } entityPanel;

            struct FSMPanel
            {
                bool enabled        = true;
                bool currentState   = true;
                bool previousState  = true;
                bool timeInState    = true;
                bool attackCooldown = true;
                bool dashCooldown   = true;
            } fsmPanel;

            struct InputPanel
            {
                bool enabled       = true;
                bool moveX         = true;
                bool jumpHeld      = true;
                bool jumpPressed   = true;
                bool attack        = true;
                bool attackPressed = true;
                bool dashPressed   = true;
            } inputPanel;

            struct AnimationPanel
            {
                bool enabled          = true;
                bool currentAnimation = true;
                bool frame            = true;
                bool frameTimer       = true;
                bool targetEntity     = true;
            } animationPanel;

            struct PhysicsPanel
            {
                bool enabled  = true;
                bool grounded = true;
                bool vx       = true;
                bool vy       = true;
            } physicsPanel;

            struct Performance
            {
                bool fps       = true;
                bool frameTime = true;
                bool drawCalls = true;
            } performance;

        } overlay;

        // ---------------------------------------------------------
        // Rendering
        // ---------------------------------------------------------
        struct Rendering
        {
            bool showGrid        = false;
            bool showChunkBounds = false;
            bool showTileIDs     = false;
            bool showLightmap      = false;
            bool showLightValues   = false;
            bool showLightRadii    = false;
        } rendering;

        // ---------------------------------------------------------
        // Editor
        // ---------------------------------------------------------
        struct Editor
        {
            bool showDebugOverlay = true;
            bool snapToGrid       = true;
        } editor;

        // ---------------------------------------------------------
        // Paths
        // ---------------------------------------------------------
        struct Paths
        {
            std::string assetRoot       = "Assets/";
            std::string editorLayoutDir = "Config/Editor_layouts/";
        } paths;

        // ---------------------------------------------------------
        // API
        // ---------------------------------------------------------
        static DebugConfig& Get();
    };
} // namespace Game
