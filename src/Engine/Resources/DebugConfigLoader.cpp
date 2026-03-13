#include "Engine/Resources/DebugConfigLoader.h"
#include "Engine/Resources/DebugConfig.h"
#include "Engine/DebugSystem/FSMLog.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>
using json = nlohmann::json;


// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------
DebugConfigLoader::DebugConfigLoader()
{
}

// ------------------------------------------------------------
// Helper functions
// ------------------------------------------------------------
static bool GetBool(const json& j, const char* key, bool defaultValue)
{
    return (j.contains(key) && j[key].is_boolean()) ? j[key].get<bool>() : defaultValue;
}

static float GetFloat(const json& j, const char* key, float defaultValue)
{
    return (j.contains(key) && j[key].is_number()) ? j[key].get<float>() : defaultValue;
}

static std::string GetString(const json& j, const char* key, const std::string& defaultValue)
{
    return (j.contains(key) && j[key].is_string()) ? j[key].get<std::string>() : defaultValue;
}

// ------------------------------------------------------------
// LoadFromFile
// ------------------------------------------------------------
bool DebugConfigLoader::LoadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        FSM_LOG("DebugConfigLoader: Could not open file: " + path);
        config = DebugConfig{};
        valid = false;
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    json j;
    try
    {
        j = json::parse(buffer.str());
    }
    catch (const std::exception& e)
    {
        FSM_LOG(std::string("DebugConfigLoader: JSON parse error: ") + e.what());
        config = DebugConfig{};
        valid = false;
        return false;
    }

    try
    {
        // ------------------------------------------------------------
        // LOGGING
        // ------------------------------------------------------------
        if (j.contains("logging") && j["logging"].is_object())
        {
            const json& log = j["logging"];
            config.logging.enabled = GetBool(log, "enabled", config.logging.enabled);
            config.logging.level   = GetString(log, "level", config.logging.level);
            config.logging.fsm     = GetBool(log, "fsm", config.logging.fsm);
        }

        // ------------------------------------------------------------
        // OVERLAY
        // ------------------------------------------------------------
        if (j.contains("overlay") && j["overlay"].is_object())
        {
            const json& ov = j["overlay"];

            config.overlay.enabled = GetBool(ov, "enabled", config.overlay.enabled);

            // Player
            if (ov.contains("player") && ov["player"].is_object())
            {
                const json& p = ov["player"];
                config.overlay.player.position    = GetBool(p, "position", config.overlay.player.position);
                config.overlay.player.velocity    = GetBool(p, "velocity", config.overlay.player.velocity);
                config.overlay.player.facing      = GetBool(p, "facing", config.overlay.player.facing);
                config.overlay.player.jumpBuffer  = GetBool(p, "jumpBuffer", config.overlay.player.jumpBuffer);
                config.overlay.player.coyoteTimer = GetBool(p, "coyoteTimer", config.overlay.player.coyoteTimer);
            }

            // FSM Panel
            if (ov.contains("fsmPanel") && ov["fsmPanel"].is_object())
            {
                const json& f = ov["fsmPanel"];
                config.overlay.fsmPanel.currentState   = GetBool(f, "currentState", config.overlay.fsmPanel.currentState);
                config.overlay.fsmPanel.lastTransition = GetBool(f, "lastTransition", config.overlay.fsmPanel.lastTransition);
                config.overlay.fsmPanel.timeInState    = GetBool(f, "timeInState", config.overlay.fsmPanel.timeInState);
            }

            // Physics
            if (ov.contains("physics") && ov["physics"].is_object())
            {
                const json& p = ov["physics"];
                config.overlay.physics.collisions = GetBool(p, "collisions", config.overlay.physics.collisions);
                config.overlay.physics.grounded   = GetBool(p, "grounded", config.overlay.physics.grounded);
                config.overlay.physics.raycasts   = GetBool(p, "raycasts", config.overlay.physics.raycasts);
            }

            // Chunks
            if (ov.contains("chunks") && ov["chunks"].is_object())
            {
                const json& c = ov["chunks"];
                config.overlay.chunks.loadedChunks   = GetBool(c, "loadedChunks", config.overlay.chunks.loadedChunks);
                config.overlay.chunks.activeChunk    = GetBool(c, "activeChunk", config.overlay.chunks.activeChunk);
                config.overlay.chunks.generationTime = GetBool(c, "generationTime", config.overlay.chunks.generationTime);
            }

            // Performance
            if (ov.contains("performance") && ov["performance"].is_object())
            {
                const json& p = ov["performance"];
                config.overlay.performance.fps        = GetBool(p, "fps", config.overlay.performance.fps);
                config.overlay.performance.frameTime  = GetBool(p, "frameTime", config.overlay.performance.frameTime);
                config.overlay.performance.drawCalls  = GetBool(p, "drawCalls", config.overlay.performance.drawCalls);
            }
        }

        // ------------------------------------------------------------
        // RENDERING
        // ------------------------------------------------------------
        if (j.contains("rendering") && j["rendering"].is_object())
        {
            const json& r = j["rendering"];
            config.rendering.showGrid        = GetBool(r, "showGrid", config.rendering.showGrid);
            config.rendering.showChunkBounds = GetBool(r, "showChunkBounds", config.rendering.showChunkBounds);
            config.rendering.showTileIDs     = GetBool(r, "showTileIDs", config.rendering.showTileIDs);
        }

        // ------------------------------------------------------------
        // EDITOR
        // ------------------------------------------------------------
        if (j.contains("editor") && j["editor"].is_object())
        {
            const json& e = j["editor"];
            config.editor.showDebugOverlay = GetBool(e, "showDebugOverlay", config.editor.showDebugOverlay);
            config.editor.snapToGrid       = GetBool(e, "snapToGrid", config.editor.snapToGrid);
        }

        // ------------------------------------------------------------
        // PATHS
        // ------------------------------------------------------------
        if (j.contains("paths") && j["paths"].is_object())
        {
            const json& p = j["paths"];
            config.paths.assetRoot       = GetString(p, "assetRoot", config.paths.assetRoot);
            config.paths.editorLayoutDir = GetString(p, "editorLayoutDir", config.paths.editorLayoutDir);
        }
    }
    catch (const std::exception& e)
    {
        FSM_LOG(std::string("DebugConfigLoader: Field extraction error: ") + e.what());
        config = DebugConfig{};
        valid = false;
        return false;
    }

    valid = true;
    FSM_LOG("DebugConfigLoader: Successfully loaded nested debug config.");
    return true;
}

// ------------------------------------------------------------
// GetConfig
// ------------------------------------------------------------
DebugConfig DebugConfigLoader::GetConfig() const
{
    return config;
}

// ------------------------------------------------------------
// IsValid
// ------------------------------------------------------------
bool DebugConfigLoader::IsValid() const
{
    return valid;
}

