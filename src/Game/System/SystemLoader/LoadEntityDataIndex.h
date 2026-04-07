#pragma once

/**
 * ============================================================================
 * @file LoadEntityDataIndex.h
 * @brief Loads the unified EntityDataIndex.json metadata registry.
 *
 * OVERVIEW
 * --------
 * EntityDataIndex is the authoritative metadata registry for all entities
 * defined in EntityDataIndex.json. It supports lookup by:
 *
 *   • name (JSON key)
 *   • typed PMMMXX ID
 *
 * This module performs JSON parsing only. All file I/O is handled by
 * SystemLoader before calling Load().
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Parse EntityDataIndex.json
 *   • Populate EntityDataEntry structures
 *   • Provide lookup by name and by typed ID
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • File I/O (SystemLoader handles this)
 *   • Entity instantiation
 *   • Sprite metadata loading
 *
 * ============================================================================
 */

#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include "Game/System/EntityDataEntry.h"

namespace Game
{
    class EntityDataIndex
    {
    public:
        /**
         * @brief Load entity metadata from parsed JSON.
         * @param path Path to EntityDataIndex.json
         * @return true on success, false on validation failure
         */
        bool Load(const std::string& path);

        /**
         * @brief Lookup by JSON key (string name)
         */
        const EntityDataEntry* Get(const std::string& name) const;

        /**
         * @brief Lookup by typed PMMMXX ID
         */
        const EntityDataEntry* GetById(int id) const;

        /**
         * @brief Access all entries (ID → entry) as read‑only.
         *
         * Used by most subsystems (factories, runtime, editor).
         */
        const std::unordered_map<int, EntityDataEntry>& GetAll() const
        {
            return entriesById;
        }

        /**
         * @brief Access all entries (ID → entry) as mutable.
         *
         * IMPORTANT:
         * ----------
         * Only SystemLoader is permitted to mutate entries, and ONLY
         * immediately after loading, to resolve project‑relative paths
         * into absolute paths.
         *
         * All other subsystems must use GetAll() (const).
         */
        std::unordered_map<int, EntityDataEntry>& GetAllMutable()
        {
            return entriesById;
        }

        /**
         * @brief Update an entry by ID.
         * Used when saving modified entity metadata.
         */
        void Update(const EntityDataEntry& entry);

    private:
        // ============================================================================
        // PRIMARY STORAGE
        // ---------------
        // ID is the authoritative primary key for all entity metadata.
        // ============================================================================
        std::unordered_map<int, EntityDataEntry> entriesById;
    };
}
