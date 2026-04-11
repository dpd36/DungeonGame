#pragma once

/**
 * ============================================================================
 * @file TileMetadataRegistry.h
 * @brief Global registry for tile metadata definitions.
 *
 * OVERVIEW
 * --------
 * TileMetadataRegistry stores the *meaning* of each tile ID:
 *   • collision + physics
 *   • hazards
 *   • breakable tiles
 *   • doors + switches
 *   • biome-driven spawn pools
 *
 * JSON FORMAT (REAL STRUCTURE)
 * ----------------------------
 * {
 *   "tiles": {
 *      "01": { "label": "...", "solid": true, "uvIndex": 1 },
 *      "31": { "label": "...", "solid": false, "uvIndex": 1 }
 *   }
 * }
 *
 * - Keys are STRING tile IDs ("01", "31")
 * - They must be converted to integers
 * - uvIndex overrides the PNG tile index
 *
 * LOADING PIPELINE
 * ----------------
 * 1. SystemLoader parses TileMetadata.json
 * 2. For each entry inside "tiles":
 *        Register(idString, jsonObject)
 * 3. After all entries → Finalize()
 *
 * Finalize() builds a dense vector for fast index-based lookup.
 *
 * ============================================================================
 */

#include <string>
#include <unordered_map>
#include <vector>
#include <nlohmann/json.hpp>
#include "Engine/Resources/TileMetadata.h"

namespace Game
{
    class TileMetadataRegistry
    {
    public:

        // ---------------------------------------------------------------------
        // Register a single tile entry from JSON:
        //   idString = "01", "31", etc.
        //   j        = metadata object for that tile
        // ---------------------------------------------------------------------
        static void Register(const std::string& idString,
                             const nlohmann::json& j);

        // Called once after ALL entries are registered
        static bool Finalize();

        // Map-style lookup (legacy)
        static const TileMetadata* Get(int tileId);

        // Dense index-based lookup (required by TilesetLoader)
        static bool HasIndex(int index);
        static const TileMetadata& GetByIndex(int index);
        static int GetCount();

        static std::vector<int> GetAllIds();
        static void Clear();

    private:
        static std::unordered_map<int, TileMetadata> registry; // raw entries
        static std::vector<TileMetadata> dense;                // finalized table
    };
} // namespace Game
