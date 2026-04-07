/**
 * ============================================================================
 * @file ChunkTemplate.cpp
 * @brief Data structure representing a pre-authored chunk template.
 *
 * OVERVIEW
 * --------
 * ChunkTemplate is a pure data container. It performs:
 *   • JSON → ChunkTemplate parsing (FromJson)
 *   • Structural validation (Validate)
 *   • Tile lookup helpers
 *   • Debug string generation
 *   • Tilemap construction
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 *   • File I/O (handled by loader modules)
 *   • Path resolution (handled by LoadChunkRegistry)
 *   • Tileset loading (handled by LoadChunkTemplates + TilesetRegistry)
 *   • Entity instantiation
 *
 * ============================================================================
 */

#include "Game/World/ChunkTemplate.h"
#include "Game/World/Tilemap.h"
#include "Engine/Core/Logging/Log.h"

#include <sstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace Game
{

// ============================================================================
// FromJson
// ============================================================================
ChunkTemplate ChunkTemplate::FromJson(const json& j)
{
    ChunkTemplate ct;

    // Identification (numeric PBBDDD)
    ct.id = j.value("id", 0);

    // Dimensions
    ct.width  = j.value("width", 0);
    ct.height = j.value("height", 0);

    // Tileset reference (ID-based)
    ct.tilesetId = j.value("tilesetId", 0);

    // Biome + difficulty
    ct.biome      = j.value("biome", "");
    ct.difficulty = j.value("difficulty", 1);

    // Tags
    if (j.contains("tags") && j["tags"].is_array())
    {
        for (const auto& t : j["tags"])
            ct.tags.push_back(t.get<std::string>());
    }

    // Entrances
    ct.entranceLeft   = j.value("entranceLeft",   false);
    ct.entranceRight  = j.value("entranceRight",  false);
    ct.entranceTop    = j.value("entranceTop",    false);
    ct.entranceBottom = j.value("entranceBottom", false);

    // Layers
    if (j.contains("layers") && j["layers"].is_array())
    {
        for (const auto& layerJson : j["layers"])
        {
            Layer layer;
            layer.name = layerJson.value("name", "");

            if (layerJson.contains("tiles") && layerJson["tiles"].is_array())
            {
                for (const auto& row : layerJson["tiles"])
                    layer.tiles.push_back(row.get<std::vector<int>>());
            }

            ct.layers.push_back(std::move(layer));
        }
    }

    // Direct spawns (explicit PMMMXX)
    if (j.contains("directSpawns") && j["directSpawns"].is_array())
    {
        for (const auto& s : j["directSpawns"])
        {
            DirectSpawn ds;
            ds.entityId = s.value("entityId", 0);
            ds.x        = s.value("x", 0);
            ds.y        = s.value("y", 0);
            ct.directSpawns.push_back(ds);
        }
    }

    return ct;
}

// ============================================================================
// GetTileId
// ============================================================================
int ChunkTemplate::GetTileId(int x, int y) const
{
    if (layers.empty())
        return 0;

    if (y < 0 || y >= static_cast<int>(layers[0].tiles.size()))
        return 0;

    if (x < 0 || x >= static_cast<int>(layers[0].tiles[y].size()))
        return 0;

    return layers[0].tiles[y][x];
}

// ============================================================================
// GetVariantTileId (placeholder)
// ============================================================================
int ChunkTemplate::GetVariantTileId(int x, int y, std::mt19937& rng) const
{
    (void)rng;
    // TODO: Implement variant tile selection rules
    return GetTileId(x, y);
}

// ============================================================================
// Validate
// ============================================================================
std::string ChunkTemplate::Validate() const
{
    // ID
    if (id <= 0)
        return "Missing or invalid ID";

    // Dimensions
    if (width <= 0 || height <= 0)
    {
        return "Invalid dimensions: width=" + std::to_string(width) +
               ", height=" + std::to_string(height);
    }

    // Tileset
    if (tilesetId <= 0)
        return "Invalid or missing tilesetId";

    // Biome
    if (biome.empty())
        return "Missing biome";

    // Layers
    if (layers.empty())
        return "No layers defined";

    for (const auto& layer : layers)
    {
        if (layer.name.empty())
            return "Layer with empty name";

        if (static_cast<int>(layer.tiles.size()) != height)
        {
            return "Layer '" + layer.name + "' has " +
                   std::to_string(layer.tiles.size()) +
                   " rows, expected " + std::to_string(height);
        }

        for (const auto& row : layer.tiles)
        {
            if (static_cast<int>(row.size()) != width)
            {
                return "Layer '" + layer.name + "' has a row with " +
                       std::to_string(row.size()) +
                       " columns, expected " + std::to_string(width);
            }
        }
    }

    // Direct spawns
    for (const auto& s : directSpawns)
    {
        if (s.x < 0 || s.x >= width ||
            s.y < 0 || s.y >= height)
        {
            return "Direct spawn out of bounds: (" +
                   std::to_string(s.x) + ", " +
                   std::to_string(s.y) + ")";
        }
    }

    return ""; // valid
}

// ============================================================================
// ToDebugString
// ============================================================================
std::string ChunkTemplate::ToDebugString() const
{
    std::ostringstream out;

    out << "ChunkTemplate: " << id
        << " (" << width << "x" << height << ")\n";

    out << "TilesetId: " << tilesetId << "\n";

    out << "Entrances:"
        << " L=" << entranceLeft
        << " R=" << entranceRight
        << " T=" << entranceTop
        << " B=" << entranceBottom << "\n";

    out << "Difficulty: " << difficulty
        << ", Biome: " << biome << "\n";

    if (!tags.empty())
    {
        out << "Tags: ";
        for (const auto& t : tags)
            out << t << " ";
        out << "\n";
    }

    for (const auto& layer : layers)
    {
        out << "Layer: " << layer.name << "\n";
        for (const auto& row : layer.tiles)
        {
            out << "  ";
            for (int t : row)
                out << t << " ";
            out << "\n";
        }
    }

    if (!directSpawns.empty())
    {
        out << "Direct Spawns:\n";
        for (const auto& s : directSpawns)
        {
            out << "  ID=" << s.entityId
                << " at (" << s.x << ", " << s.y << ")\n";
        }
    }

    return out.str();
}

// ============================================================================
// BuildTilemap
// ============================================================================
Tilemap ChunkTemplate::BuildTilemap(int tileWidth, int tileHeight) const
{
    Tilemap map(width, height, tileWidth, tileHeight);
    map.tilesetId = tilesetId;
    map.LoadLayersFromTemplate(layers);
    return map;
}

} // namespace Game
