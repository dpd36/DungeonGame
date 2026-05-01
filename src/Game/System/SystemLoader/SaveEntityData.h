#pragma once

/**
 * ============================================================================
 * @file SaveEntityData.h
 * @brief Save-path helpers for entity templates and entity data entries.
 *
 * OVERVIEW
 * --------
 * Free functions that perform all entity-data save I/O on behalf of
 * SystemLoader. These are the ONLY functions permitted to write entity
 * template JSON and EntityDataEntry metadata to disk.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Write an entityConfig JSON template for a given entity ID.
 *   • Write an updated EntityDataEntry to EntityDataIndex on disk.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   • Path resolution (paths must be absolute before calling).
 *   • JSON construction (callers supply the fully-built JSON).
 *   • Entity instantiation or ECS access.
 *
 * USAGE
 * -----
 * Called exclusively by SystemLoader::SaveEntityTemplate and
 * SystemLoader::SaveEntityDataEntry delegates, and by the Tilemap editor.
 * Do NOT call these directly from gameplay code.
 *
 * ============================================================================
 */

#include <string>
#include <nlohmann/json.hpp>
#include "Game/System/EntityDataEntry.h"

namespace Game
{
    using json = nlohmann::json;

    /**
     * @brief Write an entityConfig JSON template to disk.
     *
     * @param entityConfigPath  Absolute path to the target .json file.
     * @param data              Fully-built entity template JSON.
     * @return true on success, false on I/O failure.
     */
    bool SaveEntityTemplate(const std::string& entityConfigPath, const json& data);

    /**
     * @brief Persist a mutated EntityDataEntry back to EntityDataIndex.json.
     *
     * Reads the existing index, updates the entry for the given ID,
     * and writes the result atomically.
     *
     * @param indexPath  Absolute path to EntityDataIndex.json.
     * @param entry      Updated entry to write.
     * @return true on success, false on I/O failure.
     */
    bool SaveEntityDataEntry(const std::string& indexPath, const EntityDataEntry& entry);

} // namespace Game
