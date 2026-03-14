#pragma once

#include <optional>
#include <string>
#include "Tileset.h"

/**
 * @brief Loads a Tileset definition from a JSON file.
 *
 * TilesetLoader is responsible for reading metadata that describes how a PNG
 * tilesheet should be sliced into individual tiles. It does not load textures,
 * does not interact with SDL, and does not perform any rendering. Its sole
 * responsibility is to parse JSON and populate a Tileset structure.
 *
 * Expected JSON format:
 * {
 *     "texture": "path/to/tileset.png",
 *     "tileWidth": 16,
 *     "tileHeight": 16,
 *     "columns": 8,
 *     "rows": 8
 * }
 *
 * Responsibilities:
 *  - Open and parse a JSON file
 *  - Extract tileset metadata
 *  - Validate required fields
 *  - Return a fully populated Tileset object
 *
 * Non‑Responsibilities:
 *  - Loading PNG textures (TextureManager)
 *  - Rendering tiles (TileRenderer)
 *  - Loading tilemaps (TilemapLoader)
 */
class TilesetLoader
{
public:
    /**
     * @brief Loads a tileset definition from a JSON file.
     *
     * @param jsonPath Path to the JSON file describing the tileset.
     * @return std::optional<Tileset> A populated Tileset if successful,
     *         or std::nullopt if the file is missing, malformed, or invalid.
     */
    std::optional<Tileset> Load(const std::string& jsonPath) const;
};
