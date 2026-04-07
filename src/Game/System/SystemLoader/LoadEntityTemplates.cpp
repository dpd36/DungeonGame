/**
 * ============================================================================
 * @file LoadEntityTemplates.cpp
 * @brief Loads all entityConfig JSON templates referenced by EntityDataIndex.
 *
 * OVERVIEW
 * --------
 * This loader receives ONLY absolute paths from SystemLoader. It performs no
 * path reconstruction and never calls GetProjectPath(). All file I/O is done
 * using the absolute paths provided by SystemLoader.
 *
 * DATA INVARIANTS
 * ---------------
 * - entityIndex: contains absolute paths for entityConfig, spriteMetadata,
 *   and textureRoot. SystemLoader resolves these paths immediately after
 *   loading EntityDataIndex.json.
 *
 * - LoadEntityTemplates reads each entityConfig JSON file and stores the
 *   parsed template in outTemplates keyed by entity ID.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadEntityTemplates.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{

bool LoadEntityTemplates(const EntityDataIndex& entityIndex,
                         std::unordered_map<int, nlohmann::json>& outTemplates)
{
    Log::Info("SystemLoader", "Loading entity templates…");

    outTemplates.clear();

    //
    // entityIndex.GetAll() now returns ID → EntityDataEntry.
    // No path reconstruction is performed here.
    //
    for (const auto& [id, entry] : entityIndex.GetAll())
    {
        const std::string& absolutePath = entry.entityConfig;

        std::cout << "Loading entity template for ID " << id
                  << " from path: " << absolutePath << std::endl;

        if (absolutePath.empty())
        {
            Log::Error("SystemLoader",
                       "Entity %d has empty entityConfig path",
                       entry.id);
            return false;
        }

        if (!FileSystem::Exists(absolutePath))
        {
            Log::Error("SystemLoader",
                       "Entity template missing: %s",
                       absolutePath.c_str());
            return false;
        }

        std::string text;
        if (!FileSystem::ReadTextFile(absolutePath, text))
        {
            Log::Error("SystemLoader",
                       "Failed to read entity template: %s",
                       absolutePath.c_str());
            return false;
        }

        try
        {
            outTemplates[entry.id] = nlohmann::json::parse(text);
        }
        catch (const std::exception& e)
        {
            Log::Error("SystemLoader",
                       "JSON parse error in %s: %s",
                       absolutePath.c_str(),
                       e.what());
            return false;
        }
    }

    return true;
}

} // namespace Game
