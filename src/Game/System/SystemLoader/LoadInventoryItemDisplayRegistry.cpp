#include "Game/System/SystemLoader/LoadInventoryItemDisplayRegistry.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Game/System/InventoryItemDisplayRegistry.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

namespace Game
{
    bool LoadInventoryItemDisplayRegistry(const std::string& dataRoot)
    {
        const std::string path =
            JoinPath(dataRoot, "InventoryItemDisplayRegistry.json");

        if (!FileSystem::Exists(path))
        {
            Log::Warning("LoadInventoryItemDisplayRegistry",
                         "InventoryItemDisplayRegistry.json not found at %s — skipping.",
                         path.c_str());
            return true;
        }

        json j = LoadJsonFile(path);

        if (j.is_null())
        {
            Log::Error("LoadInventoryItemDisplayRegistry",
                       "Failed to load InventoryItemDisplayRegistry.json from %s",
                       path.c_str());
            return false;
        }

        if (!InventoryItemDisplayRegistry::LoadFromJson(j))
        {
            Log::Error("LoadInventoryItemDisplayRegistry",
                       "Failed to parse InventoryItemDisplayRegistry.json from %s",
                       path.c_str());
            return false;
        }

        Log::Info("LoadInventoryItemDisplayRegistry",
                  "Loaded inventory item display registry from %s",
                  path.c_str());

        return true;
    }
}