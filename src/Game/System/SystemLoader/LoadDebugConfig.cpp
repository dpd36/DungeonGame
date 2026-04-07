/**
 * ============================================================================
 * @file LoadDebugConfig.cpp
 * @brief Loads DebugConfig.json from the resolved debugRoot directory.
 *
 * OVERVIEW
 * --------
 * This loader receives ONLY absolute paths from SystemLoader. It performs no
 * path reconstruction and never calls GetProjectPath(). All file I/O is done
 * using the absolute paths provided by SystemLoader.
 *
 * DATA INVARIANTS
 * ---------------
 * - debugRoot: absolute path to the directory containing DebugConfig.json
 * - DebugConfig.json is stored relative to PROJECT_ROOT in data files, but
 *   SystemLoader resolves debugRoot before calling this loader.
 *
 * This loader performs I/O only. Interpretation of the JSON is delegated to
 * DebugConfigLoader or other debug subsystems.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadDebugConfig.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

namespace Game
{

bool LoadDebugConfig(const std::string& debugRoot)
{
    //
    // debugRoot is absolute.
    // DebugConfig.json lives directly inside this directory.
    //
    const std::string path = JoinPath(debugRoot, "DebugConfig.json");

    if (!FileSystem::Exists(path))
    {
        Log::Warning("LoadDebugConfig",
                     "DebugConfig.json not found at %s — skipping.",
                     path.c_str());
        return true;
    }

    json j = LoadJsonFile(path);

    //
    // NOTE:
    // This loader performs I/O only.
    // DebugConfigLoader (or another subsystem) is responsible for
    // interpreting the JSON and applying settings to the engine.
    //
    Log::Info("LoadDebugConfig",
              "Loaded DebugConfig.json from %s",
              path.c_str());

    return true;
}

} // namespace Game
