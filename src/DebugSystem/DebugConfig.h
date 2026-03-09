#pragma once

#include <string>

struct DebugConfig
{
    // -------------------------
    // Logging
    // -------------------------
    bool loggingEnabled = true;
    std::string logLevel = "info";
    bool fsmLogging = true;

    // -------------------------
    // Rendering
    // -------------------------
    bool showGrid = false;
    bool showChunkBounds = false;
    bool showTileIDs = false;

    // -------------------------
    // Editor
    // -------------------------
    bool showDebugOverlay = true;
    bool snapToGrid = true;

    // -------------------------
    // Paths
    // -------------------------
    std::string assetRoot = "Assets/";
    std::string editorLayoutDir = "Config/Editor_layouts/";   // <-- FIXED
};

class DebugSystem
{
public:
    static DebugSystem& Get();

    bool LoadConfig(const std::string& path = "Config/DebugConfig.json");

    const DebugConfig& Config() const { return m_config; }
    DebugConfig& Config() { return m_config; }

private:
    DebugSystem() = default;
    DebugSystem(const DebugSystem&) = delete;
    DebugSystem& operator=(const DebugSystem&) = delete;

    DebugConfig m_config;
};

