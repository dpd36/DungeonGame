/**
 * ChunkRegistry.h
 * ----------------
 * Declares the ChunkRegistry class, which stores and manages all loaded
 * ChunkTemplate objects used by the procedural generation system.
 *
 * Context:
 * -----------------
 * Introduces the concept of ChunkTemplate objects and the ability to
 * load them from JSON files and builds on that foundation by creating a
 * centralized registry that:
 *
 *  - Holds all available chunk templates in memory.
 *  - Allows the generator to query chunks by ID, biome, difficulty, or entrance
 *    configuration.
 *  - Ensures that templates are loaded once and reused efficiently.
 *
 * Responsibilities of ChunkRegistry:
 * ----------------------------------
 * - Load all chunk templates from a directory (via ChunkTemplateLoader).
 * - Store templates in a searchable container.
 * - Provide lookup functions for:
 *      * ID-based retrieval
 *      * Filtering by biome
 *      * Filtering by entrance configuration
 *      * Filtering by difficulty
 * - Serve as the authoritative source of chunk data for the generator.
 *
 * What ChunkRegistry is NOT responsible for:
 * ------------------------------------------
 * - JSON parsing (handled by ChunkTemplateLoader).
 * - Stitching chunks together (handled by the generator).
 * - Rendering or collision logic (handled by Tilemap / Tile).
 *
 * This class is intentionally lightweight and acts only as a centralized storage 
 * and retrieval system for chunk templates.
 */

#pragma once
#include "Game/World/ChunkTemplate.h"

#include <string>
#include <vector>
#include <unordered_map>

class ChunkRegistry
{
public:

    /**
     * LoadAll(const std::string& directory)
     * -------------------------------------
     * Loads all chunk templates from the given directory and stores them in the
     * registry. Existing entries are cleared.
     *
     * Example:
     *   registry.LoadAll("Assets/Chunks/");
     */
    void LoadAll(const std::string& directory);

    /**
     * GetById(const std::string& id)
     * -------------------------------
     * Returns a pointer to the chunk template with the given ID.
     * Returns nullptr if no such chunk exists.
     *
     * Example:
     *   ChunkTemplate* room = registry.GetById("chunk_start");
     */
    ChunkTemplate* GetById(const std::string& id);

    /**
     * GetAll()
     * --------
     * Returns a const reference to the internal list of all chunk templates.
     * Useful for debugging, editor tools, and random selection.
     */
    const std::vector<ChunkTemplate>& GetAll() const { return chunks; }

    /**
     * FilterByBiome(const std::string& biome)
     * ---------------------------------------
     * Returns a list of chunks that match the given biome.
     *
     * Example:
     *   auto lavaRooms = registry.FilterByBiome("lava");
     */
    std::vector<ChunkTemplate*> FilterByBiome(const std::string& biome);

    /**
     * FilterByDifficulty(int min, int max)
     * ------------------------------------
     * Returns all chunks whose difficulty is within the given range.
     *
     * Example:
     *   auto easyRooms = registry.FilterByDifficulty(1, 2);
     */
    std::vector<ChunkTemplate*> FilterByDifficulty(int min, int max);

    /**
     * FilterByEntrances(...)
     * -----------------------
     * Returns all chunks whose entrance configuration matches the given flags.
     *
     * Example:
     *   auto leftToRight = registry.FilterByEntrances(true, true, false, false);
     */
    std::vector<ChunkTemplate*> FilterByEntrances(
        bool left, bool right, bool top, bool bottom);

private:

    /**
     * Internal storage of all chunk templates.
     *
     * Stored in a vector for:
     *  - Fast iteration
     *  - Cache-friendly access
     *  - Easy random selection
     */
    std::vector<ChunkTemplate> chunks;

    /**
     * Lookup table for ID → index in `chunks`.
     *
     * Allows O(1) retrieval by ID.
     */
    std::unordered_map<std::string, size_t> idLookup;
};
