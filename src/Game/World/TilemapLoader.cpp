#include "Game/World/TilemapLoader.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <stdexcept>

/**
 * ============================================================================
 * @file TilemapLoader.cpp
 * @brief Implementation of Tilemap construction from ChunkTemplate data.
 *
 * TilemapLoader validates chunk dimensions and layer consistency, then builds
 * a Tilemap with one layer per ChunkTemplate::Layer. It contains no rendering
 * or collision logic — only data construction.
 *
 * ============================================================================
 */

namespace Game
{
    Tilemap TilemapLoader::BuildFromTemplate(const ChunkTemplate& chunk)
    {
        if (chunk.width <= 0 || chunk.height <= 0)
        {
            DebugOverlay::Get().LogError(
                "tilemap",
                "TilemapLoader: Invalid chunk dimensions: " +
                std::to_string(chunk.width) + "x" + std::to_string(chunk.height)
            );
            throw std::runtime_error("TilemapLoader: Invalid chunk dimensions.");
        }

        Tilemap map(chunk.width, chunk.height, 0, 0);

        // -------------------------------------------------------------------------
        // Add layers
        // -------------------------------------------------------------------------
        for (const auto& layer : chunk.layers)
        {
            map.AddLayer(layer.name);

            if (layer.tiles.size() != static_cast<std::size_t>(chunk.height))
            {
                DebugOverlay::Get().LogError(
                    "tilemap",
                    "TilemapLoader: Layer '" + layer.name +
                    "' height mismatch. Expected " + std::to_string(chunk.height) +
                    ", got " + std::to_string(layer.tiles.size())
                );
                throw std::runtime_error("TilemapLoader: Layer height mismatch.");
            }

            for (int y = 0; y < chunk.height; ++y)
            {
                const auto& row = layer.tiles[y];

                if (row.size() != static_cast<std::size_t>(chunk.width))
                {
                    DebugOverlay::Get().LogError(
                        "tilemap",
                        "TilemapLoader: Layer '" + layer.name +
                        "' width mismatch at row " + std::to_string(y) +
                        ". Expected " + std::to_string(chunk.width) +
                        ", got " + std::to_string(row.size())
                    );
                    throw std::runtime_error("TilemapLoader: Layer width mismatch.");
                }

                for (int x = 0; x < chunk.width; ++x)
                {
                    map.SetTileID(map.GetLayerCount() - 1, x, y, row[x]);
                }
            }
        }

        return map;
    }

    // -----------------------------------------------------------------------------
    // Legacy 10×10 test map
    // -----------------------------------------------------------------------------
    Tilemap TilemapLoader::LoadTestMap()
    {
        constexpr int width      = 10;
        constexpr int height     = 10;
        constexpr int tileWidth  = 16;
        constexpr int tileHeight = 16;

        Tilemap map(width, height, tileWidth, tileHeight);
        map.AddLayer("test");

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const bool isBorder =
                    (x == 0) || (x == width - 1) ||
                    (y == 0) || (y == height - 1);

                map.SetTileID(0, x, y, isBorder ? 1 : 0);
            }
        }

        return map;
    }
} // namespace Game
