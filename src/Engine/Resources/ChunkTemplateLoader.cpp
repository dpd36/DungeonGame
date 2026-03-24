/**
 * ChunkTemplateLoader.cpp
 * ------------------------
 * Implements the ChunkTemplateLoader class, which loads ChunkTemplate objects
 * from JSON files stored on disk.
 *
 * Context:
 * -----------------
 * Chunk templates form the foundation of the procedural generation pipeline.
 * This loader converts JSON files into ChunkTemplate structures that can be
 * stored in the ChunkRegistry and used by the generator.
 *
 * Responsibilities:
 *  - Parse JSON files.
 *  - Validate required fields.
 *  - Convert tile arrays into std::vector<std::vector<int>>.
 *  - Provide directory‑wide loading utilities.
 *
 * This implementation uses nlohmann::json for parsing.
 */

#include "Engine/Resources/ChunkTemplateLoader.h"

#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <iostream>


using json = nlohmann::json;
namespace fs = std::filesystem;


/**
 * LoadFromFile(const std::string& filepath)
 * -----------------------------------------
 * Loads a single chunk template from a JSON file.
 *
 * Expected JSON structure:
 *  {
 *      "id": "chunk_01",
 *      "width": 10,
 *      "height": 6,
 *      "difficulty": 2,
 *      "biome": "default",
 *      "entrances": { "left": false, "right": true, ... },
 *      "tiles": [ [1,1,1,...], [...], ... ]
 *  }
 *
 * Throws:
 *  - std::runtime_error if the file cannot be opened or parsed.
 */
ChunkTemplate ChunkTemplateLoader::LoadFromFile(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        throw std::runtime_error("ChunkTemplateLoader: Failed to open file: " + filepath);
    }

    //test code
    std::cout << "DEBUG: Loading from absolute path: " 
          << std::filesystem::absolute(filepath) << "\n";


    json j;
    file >> j;

    ChunkTemplate chunk;

    // Basic metadata
    chunk.id        = j.value("id", "");
    chunk.width     = j.value("width", 0);
    chunk.height    = j.value("height", 0);
    chunk.difficulty = j.value("difficulty", 1);
    chunk.biome     = j.value("biome", "default");

    // Entrances
    if (j.contains("entrances"))
    {
        const auto& e = j["entrances"];
        chunk.entranceLeft   = e.value("left", false);
        chunk.entranceRight  = e.value("right", false);
        chunk.entranceTop    = e.value("top", false);
        chunk.entranceBottom = e.value("bottom", false);
    }

    // Tiles
    if (!j.contains("tiles"))
    {
        throw std::runtime_error("ChunkTemplateLoader: Missing 'tiles' array in " + filepath);
    }

    for (const auto& row : j["tiles"])
    {
        std::vector<int> tileRow;
        for (const auto& t : row)
        {
            tileRow.push_back(t.get<int>());
        }
        chunk.tiles.push_back(tileRow);
    }

    // Optional: Validate dimensions
    if (chunk.height != static_cast<int>(chunk.tiles.size()))
    {
        throw std::runtime_error("ChunkTemplateLoader: Height mismatch in " + filepath);
    }

    for (const auto& row : chunk.tiles)
    {
        if (static_cast<int>(row.size()) != chunk.width)
        {
            throw std::runtime_error("ChunkTemplateLoader: Width mismatch in " + filepath);
        }
    }
    // ------------------------------------------------------
    // Compute derived metrics for difficulty-aware generation
    // ------------------------------------------------------
    // This keeps difficulty behavior data-driven without forcing us to edit
    // every chunk JSON file with extra metadata fields.
    int totalTiles = chunk.width * chunk.height;

    for (const auto& row : chunk.tiles)
    {
        for (int tileId : row)
        {
            if (tileId == 0)
                chunk.emptyTileCount++;   // Open space the player can move through
            else if (tileId == 1)
                chunk.solidTileCount++;   // Solid walls / filled structure
            else if (tileId == 3)
                chunk.hazardTileCount++;  // Hazard placeholder tiles
        }
    }

    if (totalTiles > 0)
    {
        chunk.openRatio =
            static_cast<float>(chunk.emptyTileCount) / static_cast<float>(totalTiles);

        chunk.hazardRatio =
            static_cast<float>(chunk.hazardTileCount) / static_cast<float>(totalTiles);
    }

    return chunk;
}


/**
 * LoadAllFromDirectory(const std::string& directory)
 * --------------------------------------------------
 * Loads all JSON chunk templates from the given directory.
 *
 * Behavior:
 *  - Iterates through all files in the directory.
 *  - Loads only files with the ".json" extension.
 *  - Returns a vector of ChunkTemplate objects.
 *
 * Throws:
 *  - std::runtime_error if the directory does not exist.
 */
std::vector<ChunkTemplate> ChunkTemplateLoader::LoadAllFromDirectory(const std::string& directory)
{
    if (!fs::exists(directory))
    {
        throw std::runtime_error("ChunkTemplateLoader: Directory does not exist: " + directory);
    }

    std::vector<ChunkTemplate> result;

    for (const auto& entry : fs::directory_iterator(directory))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".json")
        {
            result.push_back(LoadFromFile(entry.path().string()));
        }
    }

    return result;
}
