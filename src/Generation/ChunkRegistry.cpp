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
