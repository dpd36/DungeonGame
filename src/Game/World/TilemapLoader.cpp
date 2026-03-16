#include "Game/World/TilemapLoader.h"
#include "Game/World/Tilemap.h"
#include "Game/World/Tile.h"

// ============================================================================
// LoadTestMap
// ----------------------------------------------------------------------------
// PURPOSE:
//   Construct a simple 10×10 test tilemap with full Tile metadata.
//
// NOTES:
//   • Border tiles are solid walls.
//   • Interior tiles are empty.
//   • Tile objects are fully initialized (id, type, collision flags).
//   • Tile size is temporary until tileset loading (SCRUM‑130) is complete.
// ============================================================================
Tilemap TilemapLoader::LoadTestMap()
{
    constexpr int width      = 10;
    constexpr int height     = 10;
    constexpr int tileWidth  = 16;   // TEMP: replaced by tileset JSON later
    constexpr int tileHeight = 16;

    Tilemap map(width, height, tileWidth, tileHeight);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            Tile& tile = map.GetTile(x, y);

            // Identification
            tile.id   = 1;
            tile.type = TileType::Empty;

            // Collision metadata
            const bool isBorder =
                (x == 0) || (x == width - 1) ||
                (y == 0) || (y == height - 1);

            tile.isSolid     = isBorder;
            tile.isOneWay    = false;
            tile.isHazard    = false;
            tile.isLadder    = false;
            tile.isSlope     = false;
            tile.isBreakable = false;

            // Custom properties remain empty
        }
    }

    return map;
}

