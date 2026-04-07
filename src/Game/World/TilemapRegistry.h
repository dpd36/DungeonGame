#pragma once

/**
 * ============================================================================
 * @file TilemapRegistry.h
 * @brief Global registry for Tilemap definitions.
 *
 * OVERVIEW
 * --------
 * TilemapRegistry stores pre‑authored tilemap definitions loaded by
 * SystemLoader. These may represent:
 *
 *   • Static handcrafted maps
 *   • Prefabs for rooms
 *   • Overworld maps
 *
 * The registry is a passive data store.
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store tilemap definitions in memory
 * • Provide ID‑based lookup
 * • Provide enumeration for editor/debug tools
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * • File I/O (SystemLoader handles this)
 * • Tilemap construction (Tilemap handles this)
 * • Procedural generation
 *
 * ============================================================================
 */

#include <string>
#include <vector>
#include <unordered_map>

namespace Game
{
    class Tilemap;

    class TilemapRegistry
    {
    public:
        /**
         * @brief Register a tilemap with a unique ID.
         */
        static void Register(const std::string& id, const Tilemap& map);

        /**
         * @brief Lookup a tilemap by ID.
         * @return nullptr if not found.
         */
        static const Tilemap* Get(const std::string& id);

        /**
         * @brief Get all registered tilemap IDs.
         */
        static std::vector<std::string> GetAllIds();

        /**
         * @brief Clear all registered tilemaps (used by editor reload).
         */
        static void Clear();

    private:
        static std::unordered_map<std::string, Tilemap> registry;
    };
} // namespace Game