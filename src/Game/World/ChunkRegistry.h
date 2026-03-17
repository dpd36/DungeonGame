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
#include "Chunk.h"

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
     * Returns a vector of const pointers to all loaded chunk templates.
     * Useful for random selection, iteration, or when pointer semantics are needed.
     *
     * This version is future-proof: it avoids copying large templates and allows
     * safe pointer-based access without const_cast hacks.
     */
    std::vector<const ChunkTemplate*> GetAll() const;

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

    /**
     * SetGenerationSeed(uint32_t seed)
     * --------------------------------
     * Sets the global random seed used for all procedural generation operations
     * performed by this registry and its downstream consumers (level generator,
     * validators, hazard placement, loot tables, etc.).
     *
     * Purpose:
     *  - Enables deterministic, reproducible dungeon layouts for debugging,
     *    regression testing, daily challenges, shareable seeds, or player-reported
     *    issues.
     *  - Ensures that the same seed value produces the exact same sequence of
     *    random decisions (chunk selection, transition choices, variation rules)
     *    across multiple runs.
     *
     * Behavior:
     *  - Resets the shared RNG (Random::rng) with the provided 32-bit seed.
     *  - Affects all subsequent calls to Random::Int(), Random::Float(), etc.
     *    made during generation.
     *  - If seed == 0, behavior is implementation-defined (typically falls back
     *    to time-based or default entropy).
     *  - Overwrites any previous seed value.
     *
     * Thread Safety:
     *  - Not thread-safe. Must be called from the main thread before any
     *    generation begins.
     *
     * Related Tasks:
     *  - SCRUM-29 (Level Generator): seed ensures reproducible stitching results
     *  - SCRUM-30 (Stitching Logic): same seed → identical layout
     *  - SCRUM-35 (Playability Validation): reproducible failures for debugging
     *
     * Example Usage:
     *   registry.SetGenerationSeed(12345);           // fixed seed for testing
     *   registry.SetGenerationSeed(SDL_GetTicks());  // pseudo-random per run
     *   registry.SetGenerationSeed(0);               // fully random
     *
     * @param seed 32-bit seed value (0 typically means non-deterministic)
     */
    void SetGenerationSeed(uint32_t seed);

    /**
     * GenerateLevel(int length = 10, const std::string& biome = "default")
     * --------------------------------------------------------------------
     * Generates a complete dungeon level by selecting and stitching together
     * a sequence of chunks from the registry.
     *
     * Current Scope (MVP / Stub Implementation):
     *  - Creates a simple horizontal level of 'length' chunks
     *  - Starts with a fixed or registry-based start chunk
     *  - Appends random chunks filtered by biome (if provided)
     *  - Uses seeded RNG (via SetGenerationSeed) for reproducibility
     *  - Does NOT yet perform full stitching validation (see Task 3)
     *  - Does NOT yet run playability checks (see Task 4)
     *  - Returns only the first chunk (future: std::vector<Chunk> or Level)
     *
     * Future Evolution:
     *  - Real connection matching and stitching (SCRUM-30)
     *  - Difficulty ramping and progression logic
     *  - Vertical variation and multi-floor support
     *  - Hazard/loot placement rules
     *  - Full playability validation pass (SCRUM-35)
     *
     * Parameters:
     *  @param length   Number of chunks to generate (excluding start chunk)
     *                  Default = 10 (short test level)
     *  @param biome    Optional biome/theme filter
     *                  If empty or "default", uses all available chunks
     *
     * Returns:
     *  - A Chunk object representing the start of the generated level.
     *    (Future versions will return full stitched level data structure)
     *
     * Throws:
     *  - std::runtime_error if no valid chunks exist for the biome
     *
     * Example Usage:
     *   ChunkRegistry registry;
     *   registry.LoadAll("Assets/Chunks/");
     *   registry.SetGenerationSeed(12345);
     *   Chunk level = registry.GenerateLevel(15, "lava");
     *   level.PrintDebug();
     *
     * @param length  Desired number of additional chunks (default 10)
     * @param biome   Biome/theme filter (default "default")
     * @return        The first Chunk of the generated level
     */
    Chunk GenerateLevel(int length = 10, const std::string& biome = "default");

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
