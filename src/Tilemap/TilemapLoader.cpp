/**
 * TilemapLoader.cpp
 * -----------------
 * Implements the TilemapLoader class, responsible for constructing Tilemap
 * objects. In a full engine, this loader will parse external map files
 * (JSON, TMX, CSV, etc.) and populate tile metadata accordingly.
 *
 * Context:
 * -----------------
 * This loader is the first system that assigns collision metadata to tiles.
 * It demonstrates how tile properties should be initialized and provides a
 * stable foundation for future file‑based map loading.
 *
 * Responsibilities:
 * -----------------
 *  - Create Tilemap instances.
 *  - Assign tile IDs and collision metadata.
 *  - Provide a simple test map for early engine development.
 *
 * Forward Compatibility:
 * ----------------------
 * Even though the current sprint does not require hazards, ladders, slopes,
 * or breakable tiles, initializing these fields now ensures:
 *   - The editor (SCRUM‑96) can expose them immediately.
 *   - No schema migrations are needed later.
 *   - All tiles start with predictable, safe defaults.
 */

#include "TilemapLoader.h"
#include <iostream> // Optional debug output



//-------------------------------------------------------------
// TEMPORARY TEST MAP LOADER (Delete after editor is implemented)
//-------------------------------------------------------------


/**
 * LoadTestMap()
 * -------------
 * Creates a simple 10×10 tilemap for testing collision behavior.
 *
 * Layout:
 *   - Border tiles (outer edges) are solid walls.
 *   - Interior tiles are empty (non‑solid).
 *
 * This map is intentionally simple:
 *   - It validates AABB collision resolution.
 *   - It ensures the player cannot leave the test area.
 *   - It demonstrates how tile metadata is assigned.
 *
 * Future Expansion:
 *   - Replace this with JSON/TMX loading.
 *   - Add multiple layers (collision, background, decoration).
 *   - Load custom properties from external editors like Tiled.
 */
Tilemap TilemapLoader::LoadTestMap()
{
    const int width = 10;
    const int height = 6;
    const int tileSizePx = 32;

    // Create a tilemap of the desired size
    Tilemap map(width, height,tileSizePx);

    // Populate the map with tiles
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
             map.SetTileType(x, y, TileType::Empty);
        }
    }

     // Create solid wall borders around the test map.
    for (int x = 0; x < width; x++) {
        map.SetTileType(x, 0, TileType::Wall);
        map.SetTileType(x, height - 1, TileType::Wall);
    }

    for (int y = 0; y < height; y++) {
        map.SetTileType(0, y, TileType::Wall);
        map.SetTileType(width - 1, y, TileType::Wall);
    }

    // Add a small floor path to validate non-empty interior placement.
    map.SetTileType(1, 1, TileType::Floor);
    map.SetTileType(2, 1, TileType::Floor);
    map.SetTileType(3, 1, TileType::Floor);
    map.SetTileType(4, 1, TileType::Floor);
    map.SetTileType(4, 2, TileType::Floor);
    map.SetTileType(4, 3, TileType::Floor);
    map.SetTileType(5, 3, TileType::Floor);
    map.SetTileType(6, 3, TileType::Floor);

    // Add an exit door near the lower-right interior.
    map.SetTileType(8, 4, TileType::ExitDoor);
    return map;
}
/*
            Tile& tile = map.GetTile(x, y);

            // -----------------------------------------------------------------
            // Tile Identification
            // -----------------------------------------------------------------
            tile.id = 1; // Arbitrary placeholder ID for demonstration


            // -----------------------------------------------------------------
            // Collision Metadata Assignment
            // -----------------------------------------------------------------
            // Border tiles are solid; interior tiles are empty.
            bool isBorder =
                (x == 0) || (x == width - 1) ||
                (y == 0) || (y == height - 1);

            tile.isSolid = isBorder;

            // One‑way platforms are not used in this test map
            tile.isOneWay = false;

            // Forward‑compatible fields (all disabled for now)
            tile.isHazard = false;
            tile.isLadder = false;
            tile.isSlope = false;
            tile.isBreakable = false;

            // Custom properties remain empty
        }
    }

    return map;
}
*/