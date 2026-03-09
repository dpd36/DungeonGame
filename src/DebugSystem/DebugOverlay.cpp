#include "DebugOverlay.h"
#include "DebugConfig.h"

DebugOverlay& DebugOverlay::Get() {
    static DebugOverlay instance;
    return instance;
}

void DebugOverlay::SetCurrentStateName(const std::string& name) {
    currentStateName = name;
}

void DebugOverlay::Draw(Renderer& renderer) {
    // Check if overlay is enabled
    if (!DebugSystem::Get().Config().showDebugOverlay)
        return;

    renderer.DrawText("State: " + currentStateName, 10, 10);
}

