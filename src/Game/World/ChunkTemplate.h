#pragma once

/**
 * ============================================================================
 * @file ChunkTemplate.h
 * @brief Data‑only description of a reusable chunk of world geometry.
 *
 * OVERVIEW
 * --------
 * ChunkTemplate represents a pre-authored piece of level geometry used by the
 * procedural LevelGenerator and by static map loading. It contains:
 *
 *   • Tile layers (2D tile indices)
 *   • Entrances (connectivity flags)
 *   • Biome metadata
 *   • Difficulty metadata
 *   • Explicit entity spawn points (PMMMXX)
 *   • Optional tags for advanced filtering
 *   • A numeric tilesetId referencing a tileset loaded by TilesetRegistry
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • ChunkTemplate performs ZERO file I/O.
 * • ChunkTemplate performs ZERO path resolution.
 * • ChunkTemplate performs ZERO texture loading.
 * • Loader modules (LoadChunkRegistry, LoadChunkTemplates) are the ONLY
 *   subsystems that:
 *      – Load chunk JSON files from disk
 *      – Parse them into JSON objects
 *      – Call ChunkTemplate::FromJson()
 *
 * RESPONSIBILITIES
 * ----------------
 * • Parse a single chunk definition from JSON (FromJson)
 * • Validate internal consistency (Validate)
 *      – Valid ID
 *      – Valid dimensions
 *      – Valid tilesetId
 *      – Non-empty biome
 *      – Layer dimensions match width/height
 *      – Direct spawns are in bounds
 * • Provide debug introspection (ToDebugString)
 * • Construct a Tilemap instance for runtime use (BuildTilemap)
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * • Does NOT load textures
 * • Does NOT perform rendering
 * • Does NOT perform procedural generation
 * • Does NOT interact with TextureManager
 * • Does NOT store or resolve file paths
 *
 * LIFETIME
 * --------
 * ChunkTemplate is a pure data container. All instances are owned by
 * ChunkRegistry for the duration of the program.
 *
 * ============================================================================
 */

#include <string>
#include <vector>
#include <optional>
#include <random>
#include <nlohmann/json.hpp>

namespace Game
{
    class Tilemap; // forward declaration

    /**
     * @brief Explicit entity spawn point inside a chunk.
     *
     * All IDs use the PMMMXX 6‑digit format and must correspond to entries
     * in EntityDataIndex.
     */
    struct DirectSpawn
    {
        int entityId = 0;   ///< PMMMXX (6 digits)
        int x        = 0;   ///< Tile coordinate
        int y        = 0;   ///< Tile coordinate
    };

    /**
     * @brief Data‑only template describing a reusable chunk of world geometry.
     */
    struct ChunkTemplate
    {
        // -------------------------------------------------------------------------
        // Identification (PBBDDD numeric ID)
        // -------------------------------------------------------------------------
        int id = 0;          ///< Numeric chunk ID (PBBDDD)
        std::string biome;   ///< Biome name (must be non-empty)
        int difficulty = 1;  ///< Difficulty rating

        // Optional tags (e.g., "treasure", "boss", "connector")
        std::vector<std::string> tags;

        // -------------------------------------------------------------------------
        // Dimensions (in tiles)
        // -------------------------------------------------------------------------
        int width  = 0;
        int height = 0;

        // -------------------------------------------------------------------------
        // Tileset reference (numeric ID loaded by TilesetRegistry)
        // -------------------------------------------------------------------------
        int tilesetId = 0;   ///< Must be > 0 and correspond to a loaded tileset

        // -------------------------------------------------------------------------
        // Multi‑layer tile data
        // -------------------------------------------------------------------------
        struct Layer
        {
            std::string name;
            std::vector<std::vector<int>> tiles; ///< 2D tile indices
        };
        std::vector<Layer> layers; ///< layers[0] is the primary tile layer

        // -------------------------------------------------------------------------
        // Entrances (for connectivity)
        // -------------------------------------------------------------------------
        bool entranceLeft   = false;
        bool entranceRight  = false;
        bool entranceTop    = false;
        bool entranceBottom = false;

        // -------------------------------------------------------------------------
        // Explicit PMMMXX spawns
        // -------------------------------------------------------------------------
        std::vector<DirectSpawn> directSpawns;

        // -------------------------------------------------------------------------
        // Tile Access
        // -------------------------------------------------------------------------
        int GetTileId(int x, int y) const;
        int GetVariantTileId(int x, int y, std::mt19937& rng) const;

        // -------------------------------------------------------------------------
        // Validation
        // -------------------------------------------------------------------------
        std::string Validate() const;

        // -------------------------------------------------------------------------
        // Debug dump
        // -------------------------------------------------------------------------
        std::string ToDebugString() const;

        // -------------------------------------------------------------------------
        // Build runtime Tilemap
        // -------------------------------------------------------------------------
        Tilemap BuildTilemap(int tileWidth, int tileHeight) const;

        // -------------------------------------------------------------------------
        // Construct from JSON (called by loader modules)
        // -------------------------------------------------------------------------
        static ChunkTemplate FromJson(const nlohmann::json& j);
    };

} // namespace Game
