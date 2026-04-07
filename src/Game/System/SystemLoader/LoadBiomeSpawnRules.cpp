/**
 * ============================================================================
 * @file LoadBiomeSpawnRules.cpp
 * @brief Loads BiomeSpawnRules.json and forwards it to BiomeSpawnRules.
 *
 * OVERVIEW
 * --------
 * This loader receives ONLY absolute paths from SystemLoader. It performs no
 * path reconstruction and never calls GetProjectPath(). All file I/O is done
 * using the absolute paths provided by SystemLoader.
 *
 * DATA INVARIANTS
 * ---------------
 * - dataRoot: absolute path to the engine's Data/ directory
 * - BiomeSpawnRules.json is stored relative to PROJECT_ROOT in data files,
 *   but SystemLoader resolves dataRoot before calling this loader.
 *
 * This loader performs I/O only. Interpretation of the JSON is delegated to
 * BiomeSpawnRules::LoadFromJson().
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadBiomeSpawnRules.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Game/System/BiomeSpawnRules.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

namespace Game
{

bool LoadBiomeSpawnRules(const std::string& dataRoot)
{
    //
    // dataRoot is absolute.
    // BiomeSpawnRules.json lives directly inside this directory.
    //
    const std::string path = JoinPath(dataRoot, "BiomeSpawnRules.json");

    if (!FileSystem::Exists(path))
    {
        Log::Warning("LoadBiomeSpawnRules",
                     "BiomeSpawnRules.json not found at %s — skipping.",
                     path.c_str());
        return true;
    }

    json j = LoadJsonFile(path);

    try
    {
        //
        // BiomeSpawnRules handles interpretation and validation.
        //
        BiomeSpawnRules::LoadFromJson(j);

        Log::Info("LoadBiomeSpawnRules",
                  "Loaded biome spawn rules from %s",
                  path.c_str());

        return true;
    }
    catch (const std::exception& e)
    {
        Log::Error("LoadBiomeSpawnRules",
                   "Biome rules parse error in %s: %s",
                   path.c_str(),
                   e.what());
        return false;
    }
}

} // namespace Game
