/**
 * ============================================================================
 * @file LoadWorldSnapshot.cpp
 * @brief Load-path file I/O implementation for world snapshots.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - All paths must be absolute before calling this function.
 * - savesDir is resolved by SystemLoader via GetProjectPath().
 * - JSON deserialization into game types is NOT performed here.
 * - This module is responsible ONLY for file existence checks, reading,
 *   and parsing the raw JSON root object.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadWorldSnapshot.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    bool LoadWorldSnapshot(const std::string& savesDir,
                           const std::string& filename,
                           json& outRoot)
    {
        const std::string path = savesDir + "/" + filename;

        if (!FileSystem::Exists(path))
        {
            Log::Error("LoadWorldSnapshot",
                       "Save file not found: '%s'",
                       path.c_str());
            return false;
        }

        const json data = LoadJsonFile(path);

        if (!data.is_object() || data.empty())
        {
            Log::Error("LoadWorldSnapshot",
                       "Failed to parse save file: '%s'",
                       path.c_str());
            return false;
        }

        outRoot = data;
        return true;
    }

} // namespace Game
