#pragma once

/**
 * ============================================================================
 * @file LoadEntityTemplates.h
 * @brief Loads all entityConfig JSON templates listed in EntityDataIndex.
 *
 * OVERVIEW
 * --------
 * LoadEntityTemplates is responsible for reading and parsing all entityConfig
 * JSON files referenced by EntityDataIndex. It performs all file I/O required
 * for entity template loading and populates an ID → JSON map.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Validate entityConfig file paths
 *   • Read JSON files from disk
 *   • Parse JSON into memory
 *   • Populate the entityTemplates map (id → JSON)
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • Sprite metadata loading
 *   • Entity instantiation
 *   • Runtime file access outside initialization
 *
 * ============================================================================
 */

#include <unordered_map>
#include <nlohmann/json.hpp>

namespace Game
{
    class EntityDataIndex;

    /**
     * @brief Load all entityConfig JSON templates listed in EntityDataIndex.
     *
     * @param entityIndex   Unified entity registry
     * @param outTemplates  Output map: entityId → parsed JSON template
     * @return true on success, false on failure
     */
    bool LoadEntityTemplates(const EntityDataIndex& entityIndex,
                             std::unordered_map<int, nlohmann::json>& outTemplates);
}
