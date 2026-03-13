#include "Engine/Resources/DebugConfig.h"

#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>


using nlohmann::json;

/*
DebugConfig& DebugConfig::Get()
{
    static DebugConfig instance;
    return instance;
}

static void ApplyIfExists(const json& j, const char* key, bool& out)
{
    if (j.contains(key) && j[key].is_boolean())
        out = j[key].get<bool>();
}

static void ApplyIfExists(const json& j, const char* key, std::string& out)
{
    if (j.contains(key) && j[key].is_string())
        out = j[key].get<std::string>();
}

bool DebugConfig::LoadConfig(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "[DebugConfig] Could not open " << path
                  << ", using defaults.\n";
        return false;
    }

    json j;
    try
    {
        file >> j;
    }
    catch (const std::exception& e)
    {
        std::cerr << "[DebugConfig] Failed to parse " << path
                  << ": " << e.what() << "\nUsing defaults.\n";
        return false;
    }

    // -------------------------
    // logging
    // -------------------------
    if (j.contains("logging") && j["logging"].is_object())
    {
        const auto& jl = j["logging"];
        ApplyIfExists(jl, "enabled", m_config.loggingEnabled);
        ApplyIfExists(jl, "level",   m_config.logLevel);
        ApplyIfExists(jl, "fsm",     m_config.fsmLogging);
    }

    // -------------------------
    // rendering
    // -------------------------
    if (j.contains("rendering") && j["rendering"].is_object())
    {
        const auto& jr = j["rendering"];
        ApplyIfExists(jr, "showGrid",        m_config.showGrid);
        ApplyIfExists(jr, "showChunkBounds", m_config.showChunkBounds);
        ApplyIfExists(jr, "showTileIDs",     m_config.showTileIDs);
    }

    // -------------------------
    // editor
    // -------------------------
    if (j.contains("editor") && j["editor"].is_object())
    {
        const auto& je = j["editor"];
        ApplyIfExists(je, "showDebugOverlay", m_config.showDebugOverlay);
        ApplyIfExists(je, "snapToGrid",       m_config.snapToGrid);
    }

    // -------------------------
    // paths
    // -------------------------
    if (j.contains("paths") && j["paths"].is_object())
    {
        const auto& jp = j["paths"];
        ApplyIfExists(jp, "assetRoot",       m_config.assetRoot);
        ApplyIfExists(jp, "editorLayoutDir", m_config.editorLayoutDir);
    }

    std::cout << "[DebugSystem] Loaded config from " << path << "\n";
    return true;
}
*/
