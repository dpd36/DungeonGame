#pragma once

#include <SDL.h>
#include <string>

#include "Engine/Resources/DebugConfig.h"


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

    // Logging API
    void LogInfo(const std::string& msg);
    void LogWarning(const std::string& msg);
    void LogError(const std::string& msg);

    // Accessor for the current config (use for conditional rendering)
    const DebugConfig& GetConfig() const { return config; }


private:
    DebugOverlay() = default;

    // Current FSM state name
    std::string currentStateName = "Unknown";

    // Full nested configuration tree
    DebugConfig config{};
};

