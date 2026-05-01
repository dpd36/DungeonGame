/**
 * ============================================================================
 * @file SaveEntityData.cpp
 * @brief Save-path implementations for entity templates and entity data entries.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - All paths must be absolute before calling these functions.
 * - JSON construction is NOT performed here; callers supply the json object.
 * - SaveJsonFile() writes atomically via a .tmp rename strategy.
 * - LoadJsonFile() is used to read the existing index before patching.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/SaveEntityData.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{
    bool SaveEntityTemplate(const std::string& entityConfigPath, const json& data)
    {
        if (entityConfigPath.empty())
        {
            Log::Error("SaveEntityData", "Cannot save entity template: empty path");
            return false;
        }

        return SaveJsonFile(entityConfigPath, data);
    }

    bool SaveEntityDataEntry(const std::string& indexPath, const EntityDataEntry& entry)
    {
        if (indexPath.empty())
        {
            Log::Error("SaveEntityData", "Cannot save entity data entry: empty index path");
            return false;
        }

        json index = LoadJsonFile(indexPath);

        if (!index.is_object())
        {
            Log::Error("SaveEntityData",
                       "EntityDataIndex not found or invalid at '%s'",
                       indexPath.c_str());
            return false;
        }

        // Patch only the affected entry, leaving all others intact.
        const std::string key = std::to_string(entry.id);
        index[key]["id"]             = entry.id;
        index[key]["name"]           = entry.name;
        index[key]["category"]       = entry.category;
        index[key]["entityConfig"]   = entry.entityConfig;
        index[key]["spriteMetadata"] = entry.spriteMetadata;
        index[key]["textureRoot"]    = entry.textureRoot;

        return SaveJsonFile(indexPath, index);
    }

} // namespace Game
