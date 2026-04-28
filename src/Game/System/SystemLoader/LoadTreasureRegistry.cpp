#include "Game/System/SystemLoader/LoadTreasureRegistry.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Game/System/TreasureRegistry.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

namespace Game
{
    bool LoadTreasureRegistry(const std::string& dataRoot)
    {
        const std::string path = JoinPath(dataRoot, "TreasureRegistry.json");

        if (!FileSystem::Exists(path))
        {
            Log::Warning("LoadTreasureRegistry",
                         "TreasureRegistry.json not found at %s — skipping.",
                         path.c_str());
            return true;
        }

        json j = LoadJsonFile(path);

        if (j.is_null())
        {
            Log::Error("LoadTreasureRegistry",
                       "Failed to load TreasureRegistry.json from %s",
                       path.c_str());
            return false;
        }

        if (!TreasureRegistry::LoadFromJson(j))
        {
            Log::Error("LoadTreasureRegistry",
                       "Failed to parse TreasureRegistry.json from %s",
                       path.c_str());
            return false;
        }

        Log::Info("LoadTreasureRegistry",
                  "Loaded treasure registry from %s",
                  path.c_str());

        return true;
    }
}