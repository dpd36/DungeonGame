#pragma once

#include <SDL.h>
#include <string>
#include "DebugConfig.h"   // Nested configuration tree

class DebugOverlay
{
public:
    static DebugOverlay& Get();

    // Update the FSM state name displayed in the overlay
    void SetCurrentStateName(const std::string& name);

    // SCRUM-106: Inject the fully loaded nested DebugConfig
    void ApplyConfig(const DebugConfig& cfg);

    // Draws the overlay based on nested config flags
    void Draw(SDL_Renderer* renderer);

    void HandleToggleKey(int key, bool ctrlHeld);

    const DebugConfig& GetConfig() const { return config; }


private:
    DebugOverlay() = default;

    // Current FSM state name
    std::string currentStateName = "Unknown";

    // Full nested configuration tree
    DebugConfig config{};
};

