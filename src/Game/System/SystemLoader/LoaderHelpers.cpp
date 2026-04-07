/**
 * ============================================================================
 * @file LoaderHelpers.cpp
 * @brief Utility helpers for JSON file loading and saving.
 *
 * OVERVIEW
 * --------
 * These helpers provide low-level JSON I/O functionality for SystemLoader and
 * its loader modules. They perform *only* file reading/writing and JSON parsing.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - All paths passed into these functions MUST be absolute.
 * - No path reconstruction or GetProjectPath() calls occur here.
 * - SystemLoader is responsible for resolving project-relative paths before
 *   calling any loader module.
 *
 * - LoadJsonFile():
 *      Reads a file into memory and parses it as JSON.
 *      Returns an empty json object on failure.
 *
 * - SaveJsonFile():
 *      Writes JSON to disk using an atomic write strategy:
 *          1. Write to <path>.tmp
 *          2. Rename over the original file
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoaderHelpers.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"

#include <filesystem>
#include <nlohmann/json.hpp>

namespace Game
{
    using json = nlohmann::json;

    json LoadJsonFile(const std::string& path)
    {
        std::string raw;
        if (!FileSystem::ReadTextFile(path, raw))
        {
            Log::Error("LoaderHelpers",
                       "Failed to read JSON file: %s",
                       path.c_str());
            return {};
        }

        try
        {
            return json::parse(raw);
        }
        catch (const std::exception& e)
        {
            Log::Error("LoaderHelpers",
                       "JSON parse error in %s: %s",
                       path.c_str(),
                       e.what());
            return {};
        }
    }

    bool SaveJsonFile(const std::string& path, const json& data)
    {
        //
        // Atomic write:
        // 1. Write to <path>.tmp
        // 2. Rename over original
        //
        const std::string tempPath = path + ".tmp";

        if (!FileSystem::WriteTextFile(tempPath, data.dump(4)))
        {
            Log::Error("LoaderHelpers",
                       "Failed to write temp JSON file: %s",
                       tempPath.c_str());
            return false;
        }

        try
        {
            std::filesystem::rename(tempPath, path);
            return true;
        }
        catch (const std::exception& e)
        {
            Log::Error("LoaderHelpers",
                       "Failed to replace JSON file '%s': %s",
                       path.c_str(),
                       e.what());
            return false;
        }
    }

} // namespace Game
