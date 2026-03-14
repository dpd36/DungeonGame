#include "Engine/Resources/DebugConfig.h"

#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using nlohmann::json;

// ---------------------------------------------------------
// Singleton instance
// ---------------------------------------------------------
DebugConfig& DebugConfig::Get()
{
    static DebugConfig instance;
    return instance;
}

// ---------------------------------------------------------
// Helpers
// ---------------------------------------------------------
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

// ---------------------------------------------------------
// LoadConfig
// ---------------------------------------------------------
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

    // ---------------------------------------------------------
    // Logging
    // ---------------------------------------------------------
    if (j.contains("logging") && j["logging"].is_object())
    {
        const auto& jl = j["logging"];
        ApplyIfExists(jl, "enabled", logging.enabled);
        ApplyIfExists(jl, "level",   logging.level);
        ApplyIfExists(jl, "fsm",     logging.fsm);
    }

    // ---------------------------------------------------------
    // Overlay
    // ---------------------------------------------------------
    if (j.contains("overlay") && j["overlay"].is_object())
    {
        const auto& jo = j["overlay"];

        ApplyIfExists(jo, "enabled", overlay.enabled);

        if (jo.contains("opacity") && jo["opacity"].is_number())
            overlay.opacity = jo["opacity"].get<float>();

        if (jo.contains("scale") && jo["scale"].is_number())
            overlay.scale = jo["scale"].get<float>();

        // Player
        if (jo.contains("player") && jo["player"].is_object())
        {
            const auto& jp = jo["player"];
            ApplyIfExists(jp, "position",    overlay.player.position);
            ApplyIfExists(jp, "velocity",    overlay.player.velocity);
            ApplyIfExists(jp, "facing",      overlay.player.facing);
            ApplyIfExists(jp, "jumpBuffer",  overlay.player.jumpBuffer);
            ApplyIfExists(jp, "coyoteTimer", overlay.player.coyoteTimer);
        }

        // FSM Panel
        if (jo.contains("fsmPanel") && jo["fsmPanel"].is_object())
        {
            const auto& jf = jo["fsmPanel"];
            ApplyIfExists(jf, "currentState",  overlay.fsmPanel.currentState);
            ApplyIfExists(jf, "lastTransition",overlay.fsmPanel.lastTransition);
            ApplyIfExists(jf, "timeInState",   overlay.fsmPanel.timeInState);
        }

        // Physics
        if (jo.contains("physics") && jo["physics"].is_object())
        {
            const auto& jph = jo["physics"];
            ApplyIfExists(jph, "collisions", overlay.physics.collisions);
            ApplyIfExists(jph, "grounded",   overlay.physics.grounded);
            ApplyIfExists(jph, "raycasts",   overlay.physics.raycasts);
        }

        // Chunks
        if (jo.contains("chunks") && jo["chunks"].is_object())
        {
            const auto& jc = jo["chunks"];
            ApplyIfExists(jc, "loadedChunks",  overlay.chunks.loadedChunks);
            ApplyIfExists(jc, "activeChunk",   overlay.chunks.activeChunk);
            ApplyIfExists(jc, "generationTime",overlay.chunks.generationTime);
        }

        // Performance
        if (jo.contains("performance") && jo["performance"].is_object())
        {
            const auto& jp = jo["performance"];
            ApplyIfExists(jp, "fps",        overlay.performance.fps);
            ApplyIfExists(jp, "frameTime",  overlay.performance.frameTime);
            ApplyIfExists(jp, "drawCalls",  overlay.performance.drawCalls);
        }
    }

    // ---------------------------------------------------------
    // Rendering
    // ---------------------------------------------------------
    if (j.contains("rendering") && j["rendering"].is_object())
    {
        const auto& jr = j["rendering"];
        ApplyIfExists(jr, "showGrid",        rendering.showGrid);
        ApplyIfExists(jr, "showChunkBounds", rendering.showChunkBounds);
        ApplyIfExists(jr, "showTileIDs",     rendering.showTileIDs);
    }

    // ---------------------------------------------------------
    // Editor
    // ---------------------------------------------------------
    if (j.contains("editor") && j["editor"].is_object())
    {
        const auto& je = j["editor"];
        ApplyIfExists(je, "showDebugOverlay", editor.showDebugOverlay);
        ApplyIfExists(je, "snapToGrid",       editor.snapToGrid);
    }

    // ---------------------------------------------------------
    // Paths
    // ---------------------------------------------------------
    if (j.contains("paths") && j["paths"].is_object())
    {
        const auto& jp = j["paths"];
        ApplyIfExists(jp, "assetRoot",       paths.assetRoot);
        ApplyIfExists(jp, "editorLayoutDir", paths.editorLayoutDir);
    }

    std::cout << "[DebugSystem] Loaded config from " << path << "\n";
    return true;
}
