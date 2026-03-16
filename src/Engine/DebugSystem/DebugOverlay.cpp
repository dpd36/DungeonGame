#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Resources/DebugConfig.h"
#include <SDL2/SDL.h>
#include <iostream>


DebugOverlay& DebugOverlay::Get()
{
    static DebugOverlay instance;
    return instance;
}

void DebugOverlay::SetCurrentStateName(const std::string& name)
{
    currentStateName = name;
}

void DebugOverlay::ApplyConfig(const DebugConfig& cfg)
{
    config = cfg;
}

void DebugOverlay::HandleToggleKey(int key, bool ctrlHeld)
{
    // Only process toggle keys if Ctrl is held down
    if (!ctrlHeld)
        return;
    // Toggle features based on function keys (F1-F10)
    switch (key)
    {
        case SDLK_F1:  config.editor.showDebugOverlay = !config.editor.showDebugOverlay; break;
        case SDLK_F2:  config.rendering.showGrid = !config.rendering.showGrid; break;
        case SDLK_F3:  config.rendering.showChunkBounds = !config.rendering.showChunkBounds; break;
        case SDLK_F4:  config.rendering.showTileIDs = !config.rendering.showTileIDs; break;
        case SDLK_F5:  config.overlay.performance.fps = !config.overlay.performance.fps; break;

        case SDLK_F6:
            config.overlay.physics.collisions = !config.overlay.physics.collisions;
            config.overlay.physics.grounded   = !config.overlay.physics.grounded;
            config.overlay.physics.raycasts   = !config.overlay.physics.raycasts;
            break;

        case SDLK_F7:
            config.overlay.chunks.loadedChunks   = !config.overlay.chunks.loadedChunks;
            config.overlay.chunks.activeChunk    = !config.overlay.chunks.activeChunk;
            config.overlay.chunks.generationTime = !config.overlay.chunks.generationTime;
            break;

        case SDLK_F8:
            config.overlay.performance.frameTime = !config.overlay.performance.frameTime;
            config.overlay.performance.drawCalls = !config.overlay.performance.drawCalls;
            break;

        case SDLK_F9:
            config.overlay.player.position    = !config.overlay.player.position;
            config.overlay.player.velocity    = !config.overlay.player.velocity;
            config.overlay.player.facing      = !config.overlay.player.facing;
            config.overlay.player.jumpBuffer  = !config.overlay.player.jumpBuffer;
            config.overlay.player.coyoteTimer = !config.overlay.player.coyoteTimer;
            break;

        case SDLK_F10:
            config.overlay.enabled = !config.overlay.enabled;
            break;
    }
}

void DebugOverlay::Draw(SDL_Renderer* renderer)
{
    if (!config.editor.showDebugOverlay)
        return;

    if (!config.overlay.enabled)
        return;

    // Removed, eventually this will be replaced with actual text overlays
    // for now just draw a placeholder box to show where the overlay would be rendered.
    // DISABLED FOR NOW..
    // Temporary placeholder so the linker is satisfied
    //SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    //SDL_Rect r{10, 10, 200, 20};
    //SDL_RenderFillRect(renderer, &r);
}

// ============================================================================
// Logging
// ----------------------------------------------------------------------------
// PURPOSE:
//   Centralized logging for the entire engine. All subsystems log through
//   DebugOverlay so logs can later be routed to an on‑screen console,
//   file output, or filtered by category.
// ============================================================================

void DebugOverlay::LogInfo(const std::string& msg)
{
    std::cout << "[INFO] " << msg << "\n";
}

void DebugOverlay::LogWarning(const std::string& msg)
{
    std::cout << "[WARN] " << msg << "\n";
}

void DebugOverlay::LogError(const std::string& msg)
{
    std::cerr << "[ERROR] " << msg << "\n";
}
