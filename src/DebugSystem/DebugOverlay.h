#pragma once

#include <string>

class Renderer; // forward declaration

class DebugOverlay
{
public:
    static DebugOverlay& Get();

    void SetCurrentStateName(const std::string& name);
    void Draw(Renderer& renderer);

private:
    DebugOverlay() = default;

    std::string currentStateName = "Unknown";
};
