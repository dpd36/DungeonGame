/**
 * ============================================================================
 * @file LoadEntityDataIndex.cpp
 * @brief Implementation of the unified entity metadata registry loader.
 *
 * OVERVIEW
 * --------
 * LoadEntityDataIndex parses EntityDataIndex.json and populates the
 * EntityDataIndex registry with EntityDataEntry structures.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - This module performs JSON parsing ONLY.
 * - It stores paths *exactly as they appear in the JSON file*.
 * - Paths in EntityDataIndex.json are project-relative.
 * - SystemLoader resolves all paths to absolute paths immediately after load.
 * - No path resolution, no GetProjectPath(), no guessing occurs here.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Engine/Core/Logging/Log.h"

#include <fstream>

namespace Game
{

using json = nlohmann::json;

namespace
{
    int GetBaseEntityId(int id)
    {
        return (id / 100) * 100;
    }
}

bool EntityDataIndex::Load(const std::string& path)
{
    entriesById.clear();

    std::ifstream file(path);
    if (!file.is_open())
    {
        Log::Error("EntityDataIndex", "Failed to open: {}", path.c_str());
        return false;
    }

    json j;
    try { file >> j; }
    catch (const std::exception& e)
    {
        Log::Error("EntityDataIndex", "JSON parse error: {}", e.what());
        return false;
    }

    if (!j.is_object())
    {
        Log::Error("EntityDataIndex", "Root must be an object.");
        return false;
    }

    for (auto& [idStr, entry] : j.items())
    {
        EntityDataEntry e;

        // ID is the JSON key, converted to int
        e.id = std::stoi(idStr);

        e.name           = entry.value("name", "");
        e.category       = entry.value("category", "");
        e.entityConfig   = entry.value("entityConfig", "");
        e.spriteMetadata = entry.value("spriteMetadata", "");
        e.textureRoot    = entry.value("textureRoot", "");

        // Store by ID only
        entriesById[e.id] = e;


        std::cout << "EntityDataIndex: Loaded entity ID " << e.id << " (" << e.name << ")\n";
        std::cout << "  name: " << e.name << "\n";
        std::cout << "  category: " << e.category << "\n";
        std::cout << "  entityConfig: " << e.entityConfig << "\n";
        std::cout << "  spriteMetadata: " << e.spriteMetadata << "\n";
        std::cout << "  textureRoot: " << e.textureRoot << "\n";



    }

    Log::Info("EntityDataIndex", "Loaded {} entries.", entriesById.size());
    return true;
}

const EntityDataEntry* EntityDataIndex::Get(const std::string& name) const
{
    // Name lookup preserved for compatibility
    for (const auto& [id, entry] : entriesById)
    {
        if (entry.name == name)
            return &entry;
    }
    return nullptr;
}

const EntityDataEntry* EntityDataIndex::GetById(int id) const
{
    auto it = entriesById.find(id);
    if (it != entriesById.end())
        return &it->second;

    const int baseId = GetBaseEntityId(id);
    if (baseId == id)
        return nullptr;

    it = entriesById.find(baseId);
    return (it != entriesById.end()) ? &it->second : nullptr;
}

void EntityDataIndex::Update(const EntityDataEntry& entry)
{
    // Update by ID only
    entriesById[entry.id] = entry;
}

} // namespace Game
