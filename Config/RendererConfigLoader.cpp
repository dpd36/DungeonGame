/**
 * @file RendererConfigLoader.cpp
 * @brief Loads and validates renderer configuration from JSON.
 *
 * OVERVIEW
 * --------
 * RendererConfigLoader is responsible for reading the renderer’s configuration
 * file (RendererConfig.json) and producing a fully-populated RendererConfig
 * struct. This configuration determines which tileset texture the renderer
 * loads at startup.
 *
 * WHY THIS EXISTS
 * ---------------
 * The renderer cannot initialize without a valid tileset texture. This loader
 * ensures:
 *   - The JSON file exists and is readable.
 *   - The JSON parses correctly.
 *   - Required fields (tilesetKey, tilesetPath) are present.
 *   - Any failure is logged explicitly instead of silently returning defaults.
 *
 * FAILURE MODES
 * -------------
 * If anything goes wrong (missing file, parse error, missing fields), the
 * loader returns an empty RendererConfig. The renderer then performs its own
 * validation and aborts initialization with a clear error message.
 *
 * This prevents silent failures such as LoadTexture("", "") which previously
 * caused confusing SDL errors.
 */

#include "RendererConfigLoader.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <filesystem>

using json = nlohmann::json;

RendererConfig RendererConfigLoader::Load(const std::string& path)
{
    RendererConfig cfg; // Starts empty; validated later by Renderer.

    // ------------------------------------------------------------------------
    // Step 1: Verify file exists
    // ------------------------------------------------------------------------
    if (!std::filesystem::exists(path))
    {
        DebugOverlay::Get().LogError(
            std::string("[RendererConfigLoader] File not found: '") + path + "'"
        );
        return cfg;
    }

    // ------------------------------------------------------------------------
    // Step 2: Attempt to open file
    // ------------------------------------------------------------------------
    std::ifstream file(path);
    if (!file.is_open())
    {
        DebugOverlay::Get().LogError(
            std::string("[RendererConfigLoader] Failed to open: '") + path + "'"
        );
        return cfg;
    }

    // ------------------------------------------------------------------------
    // Step 3: Parse JSON
    // ------------------------------------------------------------------------
    json data;
    try
    {
        file >> data;
    }
    catch (const std::exception& e)
    {
        DebugOverlay::Get().LogError(
            std::string("[RendererConfigLoader] JSON parse error in '") +
            path + "': " + e.what()
        );
        return cfg;
    }

    // ------------------------------------------------------------------------
    // Step 4: Extract required fields
    // ------------------------------------------------------------------------
    cfg.tilesetKey  = data.value("tilesetKey",  "");
    cfg.tilesetPath = data.value("tilesetPath", "");

    // ------------------------------------------------------------------------
    // Step 5: Validate required fields
    // ------------------------------------------------------------------------
    if (cfg.tilesetKey.empty())
    {
        DebugOverlay::Get().LogError(
            "[RendererConfigLoader] Missing required field: tilesetKey"
        );
    }

    if (cfg.tilesetPath.empty())
    {
        DebugOverlay::Get().LogError(
            "[RendererConfigLoader] Missing required field: tilesetPath"
        );
    }

    // ------------------------------------------------------------------------
    // Step 6: Final diagnostic log
    // ------------------------------------------------------------------------
    DebugOverlay::Get().LogInfo(
        std::string("[RendererConfigLoader] Loaded config: key='") +
        cfg.tilesetKey + "', path='" + cfg.tilesetPath + "'"
    );

    return cfg;
}
