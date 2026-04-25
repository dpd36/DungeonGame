#include "Engine/Resources/DebugConfigLoader.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace Game
{
    // -----------------------------------------------------------------------------
    // Constructor
    // -----------------------------------------------------------------------------
    DebugConfigLoader::DebugConfigLoader() = default;

    // -----------------------------------------------------------------------------
    // Helper functions
    // -----------------------------------------------------------------------------
    static bool GetBool(const json& j, const char* key, bool defaultValue)
    {
        return (j.contains(key) && j[key].is_boolean()) ? j[key].get<bool>() : defaultValue;
    }

    static int GetInt(const json& j, const char* key, int defaultValue)
    {
        return (j.contains(key) && j[key].is_number_integer()) ? j[key].get<int>() : defaultValue;
    }

    static float GetFloat(const json& j, const char* key, float defaultValue)
    {
        return (j.contains(key) && j[key].is_number()) ? j[key].get<float>() : defaultValue;
    }

    static std::string GetString(const json& j, const char* key, const std::string& defaultValue)
    {
        return (j.contains(key) && j[key].is_string()) ? j[key].get<std::string>() : defaultValue;
    }

    // -----------------------------------------------------------------------------
    // LoadFromJson (NEW — replaces LoadFromFile)
    // -----------------------------------------------------------------------------
    bool DebugConfigLoader::LoadFromJson(const json& j)
    {
        try
        {
            // ---------------------------------------------------------------------
            // LOGGING
            // ---------------------------------------------------------------------
            if (j.contains("logging") && j["logging"].is_object())
            {
                const json& log = j["logging"];
                config.logging.enabled      = GetBool(log, "enabled",      config.logging.enabled);
                config.logging.level        = GetString(log, "level",      config.logging.level);
                config.logging.fsm          = GetBool(log, "fsm",          config.logging.fsm);
                config.logging.input        = GetBool(log, "input",        config.logging.input);
                config.logging.physics      = GetBool(log, "physics",      config.logging.physics);
                config.logging.animation    = GetBool(log, "animation",    config.logging.animation);
                config.logging.collision    = GetBool(log, "collision",    config.logging.collision);
                config.logging.targetEntity = GetInt  (log, "targetEntity", config.logging.targetEntity);
            }

            // ---------------------------------------------------------------------
            // OVERLAY
            // ---------------------------------------------------------------------
            if (j.contains("overlay") && j["overlay"].is_object())
            {
                const json& ov = j["overlay"];

                config.overlay.enabled = GetBool (ov, "enabled", config.overlay.enabled);
                config.overlay.opacity = GetFloat(ov, "opacity", config.overlay.opacity);
                config.overlay.scale   = GetFloat(ov, "scale",   config.overlay.scale);

                // Entity Panel
                if (ov.contains("entityPanel") && ov["entityPanel"].is_object())
                {
                    const json& ep = ov["entityPanel"];
                    config.overlay.entityPanel.enabled  = GetBool(ep, "enabled",  config.overlay.entityPanel.enabled);
                    config.overlay.entityPanel.entityId = GetBool(ep, "entityId", config.overlay.entityPanel.entityId);
                    config.overlay.entityPanel.position = GetBool(ep, "position", config.overlay.entityPanel.position);
                    config.overlay.entityPanel.velocity = GetBool(ep, "velocity", config.overlay.entityPanel.velocity);
                    config.overlay.entityPanel.facing   = GetBool(ep, "facing",   config.overlay.entityPanel.facing);
                }

                // FSM Panel
                if (ov.contains("fsmPanel") && ov["fsmPanel"].is_object())
                {
                    const json& fp = ov["fsmPanel"];
                    config.overlay.fsmPanel.enabled        = GetBool(fp, "enabled",        config.overlay.fsmPanel.enabled);
                    config.overlay.fsmPanel.currentState   = GetBool(fp, "currentState",   config.overlay.fsmPanel.currentState);
                    config.overlay.fsmPanel.previousState  = GetBool(fp, "previousState",  config.overlay.fsmPanel.previousState);
                    config.overlay.fsmPanel.timeInState    = GetBool(fp, "timeInState",    config.overlay.fsmPanel.timeInState);
                    config.overlay.fsmPanel.attackCooldown = GetBool(fp, "attackCooldown", config.overlay.fsmPanel.attackCooldown);
                    config.overlay.fsmPanel.dashCooldown   = GetBool(fp, "dashCooldown",   config.overlay.fsmPanel.dashCooldown);
                }

                // Input Panel
                if (ov.contains("inputPanel") && ov["inputPanel"].is_object())
                {
                    const json& ip = ov["inputPanel"];
                    config.overlay.inputPanel.enabled       = GetBool(ip, "enabled",       config.overlay.inputPanel.enabled);
                    config.overlay.inputPanel.moveX         = GetBool(ip, "moveX",         config.overlay.inputPanel.moveX);
                    config.overlay.inputPanel.jumpHeld      = GetBool(ip, "jumpHeld",      config.overlay.inputPanel.jumpHeld);
                    config.overlay.inputPanel.jumpPressed   = GetBool(ip, "jumpPressed",   config.overlay.inputPanel.jumpPressed);
                    config.overlay.inputPanel.attack        = GetBool(ip, "attack",        config.overlay.inputPanel.attack);
                    config.overlay.inputPanel.attackPressed = GetBool(ip, "attackPressed", config.overlay.inputPanel.attackPressed);
                    config.overlay.inputPanel.dashPressed   = GetBool(ip, "dashPressed",   config.overlay.inputPanel.dashPressed);
                }

                // Animation Panel
                if (ov.contains("animationPanel") && ov["animationPanel"].is_object())
                {
                    const json& ap = ov["animationPanel"];
                    config.overlay.animationPanel.enabled          = GetBool(ap, "enabled",          config.overlay.animationPanel.enabled);
                    config.overlay.animationPanel.currentAnimation = GetBool(ap, "currentAnimation", config.overlay.animationPanel.currentAnimation);
                    config.overlay.animationPanel.frame            = GetBool(ap, "frame",            config.overlay.animationPanel.frame);
                    config.overlay.animationPanel.frameTimer       = GetBool(ap, "frameTimer",       config.overlay.animationPanel.frameTimer);
                    config.overlay.animationPanel.targetEntity     = GetBool(ap, "targetEntity",     config.overlay.animationPanel.targetEntity);
                }

                // Physics Panel
                if (ov.contains("physicsPanel") && ov["physicsPanel"].is_object())
                {
                    const json& pp = ov["physicsPanel"];
                    config.overlay.physicsPanel.enabled  = GetBool(pp, "enabled",  config.overlay.physicsPanel.enabled);
                    config.overlay.physicsPanel.grounded = GetBool(pp, "grounded", config.overlay.physicsPanel.grounded);
                    config.overlay.physicsPanel.vx       = GetBool(pp, "vx",       config.overlay.physicsPanel.vx);
                    config.overlay.physicsPanel.vy       = GetBool(pp, "vy",       config.overlay.physicsPanel.vy);
                }

                // Performance Panel
                if (ov.contains("performance") && ov["performance"].is_object())
                {
                    const json& perf = ov["performance"];
                    config.overlay.performance.fps       = GetBool(perf, "fps",       config.overlay.performance.fps);
                    config.overlay.performance.frameTime = GetBool(perf, "frameTime", config.overlay.performance.frameTime);
                    config.overlay.performance.drawCalls = GetBool(perf, "drawCalls", config.overlay.performance.drawCalls);
                }
            }

            // ---------------------------------------------------------------------
            // RENDERING
            // ---------------------------------------------------------------------
            if (j.contains("rendering") && j["rendering"].is_object())
            {
                const json& r = j["rendering"];
                config.rendering.showGrid        = GetBool(r, "showGrid",        config.rendering.showGrid);
                config.rendering.showChunkBounds = GetBool(r, "showChunkBounds", config.rendering.showChunkBounds);
                config.rendering.showTileIDs     = GetBool(r, "showTileIDs",     config.rendering.showTileIDs);
                config.rendering.showLightmap    = GetBool(r, "showLightmap",    config.rendering.showLightmap);
                config.rendering.showLightValues = GetBool(r, "showLightValues", config.rendering.showLightValues);
                config.rendering.showLightRadii  = GetBool(r, "showLightRadii",  config.rendering.showLightRadii);
            }

            // ---------------------------------------------------------------------
            // EDITOR
            // ---------------------------------------------------------------------
            if (j.contains("editor") && j["editor"].is_object())
            {
                const json& e = j["editor"];
                config.editor.showDebugOverlay = GetBool(e, "showDebugOverlay", config.editor.showDebugOverlay);
                config.editor.snapToGrid       = GetBool(e, "snapToGrid",       config.editor.snapToGrid);
            }

            // ---------------------------------------------------------------------
            // PATHS
            // ---------------------------------------------------------------------
            if (j.contains("paths") && j["paths"].is_object())
            {
                const json& p = j["paths"];
                config.paths.assetRoot       = GetString(p, "assetRoot",       config.paths.assetRoot);
                config.paths.editorLayoutDir = GetString(p, "editorLayoutDir", config.paths.editorLayoutDir);
            }
        }
        catch (const std::exception& e)
        {
            DebugOverlay::Get().LogError("DebugConfigLoader",
                std::string("Field extraction error: ") + e.what());
            config = DebugConfig{};
            valid = false;
            return false;
        }

        valid = true;
        DebugOverlay::Get().LogInfo("DebugConfigLoader",
            "Successfully loaded debug config.");
        return true;
    }

    // -----------------------------------------------------------------------------
    // GetConfig
    // -----------------------------------------------------------------------------
    DebugConfig DebugConfigLoader::GetConfig() const
    {
        return config;
    }

    // -----------------------------------------------------------------------------
    // IsValid
    // -----------------------------------------------------------------------------
    bool DebugConfigLoader::IsValid() const
    {
        return valid;
    }
} // namespace Game
