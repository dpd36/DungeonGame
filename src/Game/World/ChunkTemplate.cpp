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
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 *   • Chunk ID is numeric PBBDDD and authoritative.
 *   • Biome MUST be decoded from the numeric ID (PBBDDD → BB).
 *   • ChunkTemplate MUST NOT read biome from JSON.
 *   • Layer IDs are canonical:
 *       1 = background
 *       2 = collidable
 *       3 = entities (direct spawns)
 *   • Human-readable fields (names, descriptions) are optional and ignored
 *     by engine logic.
 *
 * ============================================================================
 */

#include "ChunkTemplate.h"
#include "Game/World/Tilemap.h"
#include "Game/World/ChunkRegistry.h"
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

    // Biome is derived from PBBDDD (BB)
    ct.biomeId = ChunkRegistry::DecodeBiomeFromChunkId(ct.id);

    // Dimensions
    ct.width  = j.value("width", 0);
    ct.height = j.value("height", 0);

    // Tileset reference (ID-based)
    ct.tilesetId = j.value("tilesetId", 0);

    // Difficulty (biome is derived from ID, not JSON)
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

    // Layers (canonical layer IDs)
    if (j.contains("layers") && j["layers"].is_array())
    {
        for (const auto& layerJson : j["layers"])
        {
            Layer layer;
            layer.name  = layerJson.value("name", "");
            layer.layer = layerJson.value("layer", -1); // REQUIRED

            if (layerJson.contains("tiles") && layerJson["tiles"].is_array())
            {
                for (const auto& row : layerJson["tiles"])
                    layer.tiles.push_back(row.get<std::vector<int>>());
            }

            ct.layers.push_back(std::move(layer));
        }
    }

    // Direct spawns (explicit PMMMXX, layer must be 3)
    if (j.contains("directSpawns") && j["directSpawns"].is_array())
    {
        for (const auto& s : j["directSpawns"])
        {
            DirectSpawn ds;
            ds.entityId = s.value("entityId", 0);
            ds.x        = s.value("x", 0);
            ds.y        = s.value("y", 0);
            ds.layer    = s.value("layer", 3); // default to entities layer
            ct.directSpawns.push_back(ds);
        }
    }

    if (j.contains("playerSpawnPoints") && j["playerSpawnPoints"].is_array())
    {
        for (const auto& s : j["playerSpawnPoints"])
        {
            PlayerSpawnPoint point{};
            point.x = s.value("x", 0);
            point.y = s.value("y", 0);
            ct.playerSpawnPoints.push_back(point);
        }
    }

    auto loadMarkers = [](const json& arr, std::vector<TransitionMarker>& out)
    {
        for (const auto& marker : arr)
        {
            if (!marker.is_object())
                continue;

            TransitionMarker tm;
            tm.type = marker.value("type", "");
            tm.x = marker.value("x", 0);
            tm.y = marker.value("y", 0);
            out.push_back(std::move(tm));
        }
    };

    if (j.contains("exits") && j["exits"].is_array())
        loadMarkers(j["exits"], ct.exits);

    if (j.contains("entrances") && j["entrances"].is_array())
        loadMarkers(j["entrances"], ct.entrances);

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

    // Layers
    if (layers.empty())
        return "No layers defined";

    for (const auto& layer : layers)
    {
        // Canonical layer IDs: 1=background, 2=collidable
        if (layer.layer < 1 || layer.layer > 2)
        {
            return "Layer '" + layer.name + "' has invalid layer ID " +
                   std::to_string(layer.layer) + " (expected 1 or 2)";
        }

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

        // Entities must live on canonical entities layer (3)
        if (s.layer != 3)
        {
            return "Direct spawn has invalid layer " +
                   std::to_string(s.layer) + " (expected 3)";
        }
    }

    for (const auto& p : playerSpawnPoints)
    {
        if (p.x < 0 || p.x >= width || p.y < 0 || p.y >= height)
        {
            return "Player spawn point out of bounds: (" +
                   std::to_string(p.x) + ", " +
                   std::to_string(p.y) + ")";
        }
    }

    auto markersInBounds = [&](const std::vector<TransitionMarker>& markers,
                               const char* label) -> std::string
    {
        for (const auto& marker : markers)
        {
            if (marker.type.empty())
                return std::string(label) + " marker missing type";

            if (marker.x < 0 || marker.x >= width ||
                marker.y < 0 || marker.y >= height)
            {
                return std::string(label) + " marker out of bounds: (" +
                       std::to_string(marker.x) + ", " +
                       std::to_string(marker.y) + ")";
            }
        }

        return "";
    };

    if (const std::string err = markersInBounds(exits, "Exit"); !err.empty())
        return err;

    if (const std::string err = markersInBounds(entrances, "Entrance"); !err.empty())
        return err;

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
        << ", BiomeId: " << biomeId << "\n";

    if (!tags.empty())
    {
        out << "Tags: ";
        for (const auto& t : tags)
            out << t << " ";
        out << "\n";
    }

    for (const auto& layer : layers)
    {
        out << "Layer: " << layer.name
            << " (id=" << layer.layer << ")\n";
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
                << " at (" << s.x << ", " << s.y << ")"
                << " layer=" << s.layer << "\n";
        }
    }

    if (!exits.empty())
    {
        out << "Exits:\n";
        for (const auto& marker : exits)
        {
            out << "  " << marker.type
                << " at (" << marker.x << ", " << marker.y << ")\n";
        }
    }

    if (!entrances.empty())
    {
        out << "Entrances:\n";
        for (const auto& marker : entrances)
        {
            out << "  " << marker.type
                << " at (" << marker.x << ", " << marker.y << ")\n";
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
    map.exits = exits;
    map.entrances = entrances;
    map.playerSpawnPoints = playerSpawnPoints;
    return map;
}

} // namespace Game
