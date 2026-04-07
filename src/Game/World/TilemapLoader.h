#pragma once

#include "Game/World/Tilemap.h"
#include "Game/World/ChunkTemplate.h"

/**
 * ============================================================================
 * @file TilemapLoader.h
 * @brief Converts ChunkTemplate objects into runtime Tilemap instances.
 *
 * OVERVIEW
 * --------
 * TilemapLoader builds Tilemap objects from ChunkTemplate data. It performs
 * structural validation (layer sizes, row widths, tile counts) and copies tile
 * IDs into Tilemap layers. It contains no rendering or collision logic.
 *
 * IMPORTANT
 * ---------
 * TilemapLoader does NOT interpret TileMetadata. TileMetadata is handled by:
 *   • TilesetLoader (loading)
 *   • Tileset       (storage)
 *   • TilemapCollision (lookup)
 *
 * ============================================================================
 */

namespace Game
{
    class TilemapLoader
    {
    public:
        static Tilemap BuildFromTemplate(const ChunkTemplate& chunk);

        /// Legacy 10×10 test map for debugging.
        static Tilemap LoadTestMap();
    };
} // namespace Game