/**
 * ChunkRegistry.cpp
 * ------------------
 * Implements the ChunkRegistry class, which stores and manages all loaded
 * ChunkTemplate objects used by the procedural generation system.
 *
 * Context:
 * -----------------
 * Introduces the ability to load individual ChunkTemplate objects
 * from JSON files. Builds on that foundation by creating a centralized
 * registry that:
 *
 *   - Loads all chunk templates from a directory.
 *   - Stores them in memory for fast access.
 *   - Provides lookup and filtering utilities for the generator.
 *
 * The registry is the authoritative source of chunk data for the procedural
 * stitching system and for editor tools that preview or validate
 * chunk templates.
 */

#include "ChunkRegistry.h"
#include "ChunkTemplateLoader.h"
#include "Random.h"  // for seeded RNG

#include <algorithm>    // for std::remove_if, std::shuffle
#include <filesystem>   // for directory iteration
#include <stdexcept>    // for std::runtime_error
#include <iostream>     // for debug logging

namespace fs = std::filesystem;

/**
 * LoadAll(const std::string& directory)
 * -------------------------------------
 * Clears the registry and loads all chunk templates from the given directory.
 *
 * Behavior:
 *  - Clears existing chunks and lookup tables.
 *  - Uses ChunkTemplateLoader to parse each JSON file.
 *  - Populates the ID → index lookup map.
 *
 * Throws:
 *  - std::runtime_error if the directory does not exist.
 */
void ChunkRegistry::LoadAll(const std::string& directory)
{
    if (!fs::exists(directory))
    {
        throw std::runtime_error("ChunkRegistry: Directory does not exist: " + directory);
    }

    chunks.clear();
    idLookup.clear();

    // Load all templates from the directory
    auto loaded = ChunkTemplateLoader::LoadAllFromDirectory(directory);

    // Move into registry storage
    chunks = std::move(loaded);

    // Build ID lookup table
    for (size_t i = 0; i < chunks.size(); ++i)
    {
        idLookup[chunks[i].id] = i;
    }
}

/**
 * GetById(const std::string& id)
 * -------------------------------
 * Returns a pointer to the chunk template with the given ID.
 * Returns nullptr if no such chunk exists.
 */
ChunkTemplate* ChunkRegistry::GetById(const std::string& id)
{
    auto it = idLookup.find(id);
    if (it == idLookup.end())
        return nullptr;

    return &chunks[it->second];
}

/**
 * GetAll()
 * --------
 * Returns a vector of const pointers to all loaded chunk templates.
 * Useful for random selection, iteration, or when pointer semantics are needed.
 *
 * This version is future-proof: it avoids copying large templates and allows
 * safe pointer-based access without const_cast hacks.
 */
std::vector<const ChunkTemplate*> ChunkRegistry::GetAll() const
{
    std::vector<const ChunkTemplate*> result;
    result.reserve(chunks.size());
    for (const auto& chunk : chunks) {
        result.push_back(&chunk);
    }
    return result;
}

/**
 * FilterByBiome(const std::string& biome)
 * ---------------------------------------
 * Returns a list of chunk templates that match the given biome.
 */
std::vector<ChunkTemplate*> ChunkRegistry::FilterByBiome(const std::string& biome)
{
    std::vector<ChunkTemplate*> result;

    for (auto& chunk : chunks)
    {
        if (chunk.biome == biome)
        {
            result.push_back(&chunk);
        }
    }

    return result;
}

/**
 * FilterByDifficulty(int min, int max)
 * ------------------------------------
 * Returns all chunks whose difficulty is within the given range.
 */
std::vector<ChunkTemplate*> ChunkRegistry::FilterByDifficulty(int min, int max)
{
    std::vector<ChunkTemplate*> result;

    for (auto& chunk : chunks)
    {
        if (chunk.difficulty >= min && chunk.difficulty <= max)
        {
            result.push_back(&chunk);
        }
    }

    return result;
}

/**
 * FilterByEntrances(...)
 * -----------------------
 * Returns all chunks whose entrance configuration matches the given flags.
 *
 * This is essential for the stitching system (SCRUM‑30), which must ensure
 * that chunks connect properly when generating a dungeon layout.
 */
std::vector<ChunkTemplate*> ChunkRegistry::FilterByEntrances(
    bool left, bool right, bool top, bool bottom)
{
    std::vector<ChunkTemplate*> result;

    for (auto& chunk : chunks)
    {
        if (chunk.entranceLeft   == left   &&
            chunk.entranceRight  == right  &&
            chunk.entranceTop    == top    &&
            chunk.entranceBottom == bottom)
        {
            result.push_back(&chunk);
        }
    }

    return result;
}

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
void ChunkRegistry::SetGenerationSeed(uint32_t seed)
{
    Random::SetSeed(seed);
    std::cout << "[Registry] Generation seed set to " << seed << std::endl;
}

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
Chunk ChunkRegistry::GenerateLevel(int length, const std::string& biome)
{
    std::cout << "[Generator] Creating level of length " << length
              << " in biome '" << biome << "' with seed " << Random::GetSeed() << std::endl;

    // Step 1: Get starting chunk (hardcoded or lookup for now)
    Chunk levelStart;
    levelStart.id = "level_start";
    levelStart.width = 10;
    levelStart.height = 6;
    levelStart.tiles.resize(6, std::vector<int>(10, 0));
    levelStart.tiles[5].assign(10, 1);  // solid floor
    levelStart.hasRightExit = true;
    levelStart.worldX = 0;
    levelStart.worldY = 0;
    levelStart.isPlayable = true;
    levelStart.difficultyRating = 1;
    levelStart.biome = biome.empty() ? "default" : biome;

    // Step 2: Append additional chunks (simple random selection)
    int currentX = levelStart.width;

    for (int i = 0; i < length; ++i)
    {
        // Filter candidates by biome (or all if biome empty)
        std::vector<const ChunkTemplate*> candidates;
        if (biome.empty() || biome == "default") {
            candidates = GetAll();  // future-proof pointer version
        } else {
            // FilterByBiome returns non-const pointers — convert to const
            auto nonConst = FilterByBiome(biome);
            candidates.reserve(nonConst.size());
            for (auto* p : nonConst) {
                candidates.push_back(p);
            }
        }

        if (candidates.empty()) {
            std::cerr << "[Generator] No chunks available for biome '" << biome << "'\n";
            break;
        }

        // Pick one randomly (seeded RNG)
        Random::Shuffle(candidates);
        const ChunkTemplate* chosen = candidates[0];

        Chunk nextChunk;
        nextChunk.id = chosen->id;
        nextChunk.width = chosen->width;
        nextChunk.height = chosen->height;
        nextChunk.tiles = chosen->tiles;
        nextChunk.hasLeftExit = chosen->entranceLeft;
        nextChunk.hasRightExit = chosen->entranceRight;
        nextChunk.worldX = currentX;
        nextChunk.worldY = 0;  // horizontal only for MVP
        nextChunk.isPlayable = true;  // validation in Task 4
        nextChunk.difficultyRating = chosen->difficulty;
        nextChunk.biome = chosen->biome;

        // TODO (Task 3): Check compatibility with previous chunk's exit
        // TODO (Task 4): Run playability validation

        std::cout << "  Added chunk: " << nextChunk.id << " @ x=" << nextChunk.worldX << std::endl;

        currentX += nextChunk.width;
    }

    // For MVP: return only the start chunk (full level later)
    return levelStart;
}