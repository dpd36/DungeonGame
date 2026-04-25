#include "DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"

#include <SDL2/SDL.h>
#include <iostream>

/**
 * ============================================================================
 * @file DebugOverlay.cpp
 * @brief Implementation of debug overlay + logging system.
 *
 * DebugOverlay manages debug panels, hotkeys, and channel‑based logging.
 * Rendering is currently terminal‑only.
 *
 * ============================================================================
 */

namespace Game
{
    // -----------------------------------------------------------------------------
    // Singleton
    // -----------------------------------------------------------------------------
    DebugOverlay& DebugOverlay::Get()
    {
        static DebugOverlay instance;
        return instance;
    }

    // -----------------------------------------------------------------------------
    // Config
    // -----------------------------------------------------------------------------
    void DebugOverlay::ApplyConfig(const DebugConfig& cfg)
    {
        config = cfg;
    }

    // -----------------------------------------------------------------------------
    // FSM State Name
    // -----------------------------------------------------------------------------
    void DebugOverlay::SetCurrentStateName(const std::string& name)
    {
        currentStateName = name;
    }

    // -----------------------------------------------------------------------------
    // Hotkeys (Ctrl + F1..F8)
    // -----------------------------------------------------------------------------
    void DebugOverlay::HandleToggleKey(int key, bool ctrlHeld)
    {
        if (!ctrlHeld)
            return;

        switch (key)
        {
            case SDLK_F1: config.overlay.enabled = !config.overlay.enabled; break;
            case SDLK_F2: config.overlay.fsmPanel.enabled = !config.overlay.fsmPanel.enabled; break;
            case SDLK_F3: config.overlay.inputPanel.enabled = !config.overlay.inputPanel.enabled; break;
            case SDLK_F4: config.overlay.animationPanel.enabled = !config.overlay.animationPanel.enabled; break;
            case SDLK_F5: config.overlay.physicsPanel.enabled = !config.overlay.physicsPanel.enabled; break;
            case SDLK_F6: config.overlay.entityPanel.enabled = !config.overlay.entityPanel.enabled; break;

            case SDLK_F7:
                config.overlay.performance.fps       = !config.overlay.performance.fps;
                config.overlay.performance.frameTime = !config.overlay.performance.frameTime;
                config.overlay.performance.drawCalls = !config.overlay.performance.drawCalls;
                break;

            case SDLK_F8:
                config.logging.targetEntity++;
                break;
            
            case SDLK_F9:
                config.rendering.showLightmap = !config.rendering.showLightmap;
                break;
            
            case SDLK_F10:
                config.rendering.showLightValues = !config.rendering.showLightValues;
                break;
            
            case SDLK_F11:
                config.rendering.showLightRadii = !config.rendering.showLightRadii;
                break;
        }
    }

    // -----------------------------------------------------------------------------
    // Draw (placeholder: terminal output)
    // -----------------------------------------------------------------------------
    void DebugOverlay::Draw(SDL_Renderer* /*renderer*/)
    {
        if (!config.editor.showDebugOverlay)
            return;

        if (!config.overlay.enabled)
            return;

        /* if (config.overlay.animationPanel.enabled)
        {
            std::cout << "\n=== Animation Panel ===\n";

            if (config.overlay.animationPanel.currentAnimation)
                std::cout << "Current Animation: " << currentStateName << "\n";

            if (config.overlay.animationPanel.frame)
                std::cout << "Frame: " << currentFrame << "\n";

            if (config.overlay.animationPanel.frameTimer)
                std::cout << "Frame Timer: " << currentFrameTimer << "\n";

            if (config.overlay.animationPanel.targetEntity)
                std::cout << "Target Entity: " << config.logging.targetEntity << "\n";
        } */
    }

    // -----------------------------------------------------------------------------
    // Logging (channel‑based)
    // -----------------------------------------------------------------------------
    void DebugOverlay::LogInfo(const std::string& channel, const std::string& msg)
    {
        std::cout << "[INFO][" << channel << "] " << msg << "\n";
    } 

    void DebugOverlay::LogWarning(const std::string& channel, const std::string& msg)
    {
        std::cout << "[WARN][" << channel << "] " << msg << "\n";
    }

    void DebugOverlay::LogError(const std::string& channel, const std::string& msg)
    {
        std::cerr << "[ERROR][" << channel << "] " << msg << "\n";
    } 
     
}