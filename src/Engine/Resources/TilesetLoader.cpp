#include "Engine/Resources/TilesetLoader.h"
#include "Engine/Core/Logging/Log.h"

#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

/**
 * @brief Loads a tileset definition from a JSON file.
 *
 * This function performs the following steps:
 *  1. Attempts to open the JSON file.
 *  2. Parses the JSON into a structured format.
 *  3. Extracts required fields (texture, tileWidth, tileHeight, columns, rows).
 *  4. Validates the resulting Tileset using Tileset::IsValid().
 *  5. Logs detailed errors if anything is missing or invalid.
 *
 * The function does not:
 *  - Load the PNG texture (TextureManager handles that)
 *  - Perform rendering (TileRenderer handles that)
 *  - Interpret tilemaps (TilemapLoader handles that)
 *
 * @param jsonPath Path to the JSON file describing the tileset.
 * @return std::optional<Tileset> A valid Tileset on success, std::nullopt on failure.
 */
std::optional<Tileset> TilesetLoader::Load(const std::string& jsonPath) const
{
    std::ifstream file(jsonPath);
    if (!file.is_open())
    {
        Log::Error("TilesetLoader: Failed to open tileset file '" + jsonPath + "'");
        return std::nullopt;
    }

    json data;
    try
    {
        file >> data;
    }
    catch (const std::exception& e)
    {
        Log::Error("TilesetLoader: JSON parse error in '" + jsonPath + "': " + e.what());
        return std::nullopt;
    }

    Tileset ts;
    ts.texturePath = data.value("texture", "");
    ts.tileWidth   = data.value("tileWidth", 0);
    ts.tileHeight  = data.value("tileHeight", 0);
    ts.columns     = data.value("columns", 0);
    ts.rows        = data.value("rows", 0);

    if (!ts.IsValid())
    {
        Log::Error(
            "TilesetLoader: Invalid tileset metadata in '" + jsonPath +
            "'. texture='" + ts.texturePath +
            "', tileWidth=" + std::to_string(ts.tileWidth) +
            ", tileHeight=" + std::to_string(ts.tileHeight) +
            ", columns=" + std::to_string(ts.columns) +
            ", rows=" + std::to_string(ts.rows)
        );
        return std::nullopt;
    }

    Log::Debug(
        "TilesetLoader: Loaded tileset '" + ts.texturePath +
        "' (" + std::to_string(ts.tileWidth) + "x" + std::to_string(ts.tileHeight) +
        ", " + std::to_string(ts.columns) + " cols, " + std::to_string(ts.rows) + " rows)"
    );

    return ts;
}

