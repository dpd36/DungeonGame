/**
 * ChunkTemplateLoader.h
 * ----------------------
 * Declares the ChunkTemplateLoader class, responsible for loading ChunkTemplate
 * objects from JSON files on disk.
 *
 * Context:
 * -----------------
 * Introduces the concept of reusable chunk templates stored as JSON.
 * This loader provides the functionality to:
 *
 *   - Parse JSON files into ChunkTemplate structures.
 *   - Load all templates from a directory.
 *   - Validate tile dimensions and metadata.
 *
 * The loader is intentionally stateless and exposes only static functions.
 * It is used by ChunkRegistry and the procedural generator.
 */

#pragma once
#include "Game/World/ChunkTemplate.h"

#include <string>
#include <vector>


class ChunkTemplateLoader
{
public:

    /**
     * LoadFromFile(const std::string& filepath)
     * -----------------------------------------
     * Loads a single chunk template from a JSON file.
     *
     * Throws:
     *  - std::runtime_error if the file cannot be opened or parsed.
     */
    static ChunkTemplate LoadFromFile(const std::string& filepath);

    /**
     * LoadAllFromDirectory(const std::string& directory)
     * --------------------------------------------------
     * Loads all JSON chunk templates from the given directory.
     *
     * Returns:
     *  - A vector of ChunkTemplate objects.
     *
     * Behavior:
     *  - Only files with the ".json" extension are processed.
     *  - Invalid or unreadable files throw exceptions.
     */
    static std::vector<ChunkTemplate> LoadAllFromDirectory(const std::string& directory);
};
