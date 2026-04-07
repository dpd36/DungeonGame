/**
 * ============================================================================
 * @file LoadTileMetadata.cpp
 * @brief Loads TileMetadata.json and registers tile metadata entries.
 *
 * OVERVIEW
 * --------
 * This loader receives ONLY absolute paths from SystemLoader. It performs no
 * path reconstruction and never calls GetProjectPath(). All file I/O is done
 * using the absolute paths provided by SystemLoader.
 *
 * DATA INVARIANTS
 * ---------------
 * - dataRoot: absolute path to the engine's Data/ directory.
 * - TileMetadata.json is stored relative to PROJECT_ROOT in data files, but
 *   SystemLoader resolves dataRoot to an absolute path before calling this
 *   loader.
 *
 * TileMetadata.json format:
 * {
 *     "tiles": {
 *         "0": { ... },
 *         "1": { ... },
 *         ...
 *     }
 * }
 *
 * Each tile entry is injected with its integer ID before registration.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadTileMetadata.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Game/World/TileMetadataRegistry.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

namespace Game
{

bool LoadTileMetadata(const std::string& dataRoot)
{
    //
    // dataRoot is absolute.
    // TileMetadata.json lives directly inside this directory.
    //
    const std::string path = JoinPath(dataRoot, "TileMetadata.json");

    if (!FileSystem::Exists(path))
    {
        Log::Warning("SystemLoader",
                     "TileMetadata.json not found — skipping.");
        return true;
    }

    json j = LoadJsonFile(path);

    if (!j.contains("tiles"))
    {
        Log::Error("SystemLoader",
                   "TileMetadata.json must contain a 'tiles' object.");
        return false;
    }

    for (auto& [idStr, entry] : j["tiles"].items())
    {
        int id = std::stoi(idStr);

        //
        // Inject ID into the metadata entry so downstream systems
        // do not need to infer it from the dictionary key.
        //
        entry["id"] = id;

        TileMetadataRegistry::Register(entry);
    }

    Log::Info("SystemLoader",
              "Loaded %zu tile metadata entries.",
              j["tiles"].size());

    if (!TileMetadataRegistry::Finalize())
    {
        Log::Error("SystemLoader",
                "TileMetadataRegistry::Finalize() failed.");
        return false;
    }
    return true;
}

} // namespace Game
