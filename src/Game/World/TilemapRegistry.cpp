#include "Game/World/TilemapRegistry.h"
#include "Engine/Core/Logging/Log.h"
#include "Game/World/Tilemap.h"

#include <utility>

namespace Game
{
    // Static storage
    std::unordered_map<std::string, Tilemap> TilemapRegistry::registry{};

    // ----------------------------------------------------------------------------
    // Register a tilemap
    // ----------------------------------------------------------------------------
    void TilemapRegistry::Register(const std::string& id, const Tilemap& map)
    {
        if (id.empty())
        {
            Log::Error("TilemapRegistry", "Attempted to register tilemap with empty ID");
            return;
        }
        auto it = TilemapRegistry::registry.find(id);
        if (it != TilemapRegistry::registry.end())
        {
            Log::Warning(
                "TilemapRegistry",
                ("Tilemap with ID '" + id + "' already exists. Overwriting.").c_str()
            );
        }
        TilemapRegistry::registry.insert_or_assign(id, map);
    }

    // ----------------------------------------------------------------------------
    // Lookup
    // ----------------------------------------------------------------------------
    const Tilemap* TilemapRegistry::Get(const std::string& id)
    {
        auto it = TilemapRegistry::registry.find(id);
        return (it == TilemapRegistry::registry.end()) ? nullptr : &it->second;
    }

    // ----------------------------------------------------------------------------
    // Get all IDs
    // ----------------------------------------------------------------------------
    std::vector<std::string> TilemapRegistry::GetAllIds()
    {
        std::vector<std::string> ids;
        ids.reserve(TilemapRegistry::registry.size());

        for (const auto& [id, _] : TilemapRegistry::registry)
            ids.push_back(id);

        return ids;
    }

    // ----------------------------------------------------------------------------
    // Clear registry
    // ----------------------------------------------------------------------------
    void TilemapRegistry::Clear()
    {
        registry.clear();
    }
} // namespace Game
