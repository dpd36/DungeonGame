#pragma once

/**
 * ============================================================================
 * @file TilemapRegistry.h
 * @brief Global registry for Tilemap definitions.
 *
 * OVERVIEW
 * --------
 * TilemapRegistry stores pre‑authored tilemap definitions loaded by
 * SystemLoader. These represent:
 *
 *   • Static handcrafted maps
 *   • Prefabs for rooms
 *   • Overworld maps
 *
 * The registry is a passive data store. It does NOT:
 *   • Perform file I/O
 *   • Construct Tilemaps for world placement
 *   • Perform procedural generation
 *
 * RESPONSIBILITIES
 * ----------------
 * • Store tilemap definitions in memory
 * • Provide ID‑based lookup
 * • Provide enumeration for editor/debug tools
 * • Provide clone‑out copies for world‑building systems
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * • World placement (WorldGrid handles this)
 * • Tilemap construction (TilemapBuilder handles this)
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
         * @brief Register a tilemap with a unique ID (move‑enabled).
         */
        static void Register(const std::string& id, Tilemap&& map);

        /**
         * @brief Lookup a tilemap by ID.
         * @return nullptr if not found.
         */
        static const Tilemap* Get(const std::string& id);

        /**
         * @brief Clone a tilemap definition by ID.
         * Used by world‑building systems to obtain a fresh instance.
         */
        static Tilemap Clone(const std::string& id);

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
