#pragma once

#include <string>
#include <SDL2/SDL.h>
#include "Engine/Resources/DebugConfig.h"

/**
 * ============================================================================
 * @file DebugOverlay.h
 * @brief Centralized debug overlay + logging system.
 *
 * OVERVIEW
 * --------
 * DebugOverlay provides:
 *   • Toggleable debug panels (FSM, Input, Animation, Physics, Entity Info)
 *   • Channel‑based logging (info, warning, error)
 *   • Hotkey handling (Ctrl + F1..F8)
 *   • Runtime application of DebugConfig.json settings
 *
 * Rendering is currently terminal‑only. Future versions will support
 * on‑screen text rendering via SDL_ttf or bitmap fonts.
 *
 * NON‑RESPONSIBILITIES
 * ---------------------
 * • Gameplay logic
 * • Rendering sprites or tiles
 * • Physics or ECS updates
 *
 * ============================================================================
 */
namespace Game
{
    class DebugOverlay
    {
    public:
        // -------------------------------------------------------------------------
        // Singleton Access
        // -------------------------------------------------------------------------
        static DebugOverlay& Get();

        // -------------------------------------------------------------------------
        // Configuration
        // -------------------------------------------------------------------------
        void ApplyConfig(const DebugConfig& cfg);

        // -------------------------------------------------------------------------
        // Hotkey Handling (Ctrl + F1..F11)
        // -------------------------------------------------------------------------
        void HandleToggleKey(int key, bool ctrlHeld);

        // -------------------------------------------------------------------------
        // Overlay Rendering (placeholder)
        // -------------------------------------------------------------------------
        void Draw(SDL_Renderer* renderer);

        // -------------------------------------------------------------------------
        // Animation Panel State
        // -------------------------------------------------------------------------
        void SetCurrentStateName(const std::string& name);
        void SetAnimationFrame(int frame)        { currentFrame = frame; }
        void SetAnimationFrameTimer(float timer) { currentFrameTimer = timer; }

        // -------------------------------------------------------------------------
        // Logging API (channel‑based)
        // -------------------------------------------------------------------------
        void LogInfo(const std::string& channel, const std::string& msg);
        void LogWarning(const std::string& channel, const std::string& msg);
        void LogError(const std::string& channel, const std::string& msg);

        // -------------------------------------------------------------------------
        // Configuration Access
        // -------------------------------------------------------------------------
        const DebugConfig& GetConfig() const { return config; }


    private:
        DebugOverlay() = default;

        DebugConfig config;

        // Animation panel state
        std::string currentStateName = "";
        int         currentFrame     = 0;
        float       currentFrameTimer = 0.0f;
    };
} // namespace Game