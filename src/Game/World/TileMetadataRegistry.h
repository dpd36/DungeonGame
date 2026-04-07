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
 * NEW ARCHITECTURE
 * ----------------
 * - Tile IDs MUST be dense (0..N-1).
 * - TilesetLoader resolves per-tile metadata by index.
 * - Therefore TileMetadataRegistry exposes:
 *        • HasIndex()
 *        • GetByIndex()
 *        • GetCount()
 *
 * LOADING PIPELINE
 * ----------------
 * 1. SystemLoader parses TileMetadata.json
 * 2. For each entry → Register(json)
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
        // Called once per JSON entry
        static void Register(const nlohmann::json& j);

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
