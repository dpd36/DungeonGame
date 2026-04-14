#include "Game/World/TilemapRegistry.h"
#include "Engine/Core/Logging/Log.h"
#include "Game/World/Tilemap.h"

#include <utility>
#include <stdexcept>

namespace Game
{
    // Static storage
    std::unordered_map<std::string, Tilemap> TilemapRegistry::registry{};

    // ----------------------------------------------------------------------------
    // Register a tilemap (move‑enabled)
    // ----------------------------------------------------------------------------
    void TilemapRegistry::Register(const std::string& id, Tilemap&& map)
    {
        if (id.empty())
        {
            Log::Error("TilemapRegistry", "Attempted to register tilemap with empty ID");
            return;
        }

        auto it = registry.find(id);
        if (it != registry.end())
        {
            Log::Warning(
                "TilemapRegistry",
                ("Tilemap with ID '" + id + "' already exists. Overwriting.").c_str()
            );
        }

        registry.insert_or_assign(id, std::move(map));
    }

    // ----------------------------------------------------------------------------
    // Lookup
    // ----------------------------------------------------------------------------
    const Tilemap* TilemapRegistry::Get(const std::string& id)
    {
        auto it = registry.find(id);
        return (it == registry.end()) ? nullptr : &it->second;
    }

    // ----------------------------------------------------------------------------
    // Clone (for world‑building)
    // ----------------------------------------------------------------------------
    Tilemap TilemapRegistry::Clone(const std::string& id)
    {
        auto it = registry.find(id);
        if (it == registry.end())
        {
            Log::Error("TilemapRegistry",
                       ("Clone requested for missing ID: " + id).c_str());
            throw std::runtime_error("TilemapRegistry::Clone - ID not found: " + id);
        }

        return Tilemap(it->second); // copy constructor
    }

    // ----------------------------------------------------------------------------
    // Get all IDs
    // ----------------------------------------------------------------------------
    std::vector<std::string> TilemapRegistry::GetAllIds()
    {
        std::vector<std::string> ids;
        ids.reserve(registry.size());

        for (const auto& [id, _] : registry)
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
