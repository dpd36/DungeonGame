/**
 * TilemapLoader.cpp
 * -----------------
 * Implements the TilemapLoader class, which is responsible for constructing
 * Tilemap objects. In a full engine, this loader would parse external map
 * files (JSON, TMX, CSV, etc.) and populate tile metadata accordingly.
 *
 * SCRUM-64 Context:
 * -----------------
 * The project currently has no tilemap loading system. To support tile-level
 * collision properties (solid tiles, one-way tiles), we must introduce a
 * minimal loader that can create a Tilemap and assign collision metadata.
 *
 * This implementation provides:
 *  - A simple "test map" generator for early engine development.
 *  - A clear example of how tile collision properties should be assigned.
 *  - A foundation that can later be replaced with real file-based loading.
 *
 * Future Expansion:
 * -----------------
 * This loader can be extended to:
 *  - Load maps from JSON or TMX files.
 *  - Support multiple layers (collision, background, decoration).
 *  - Integrate with procedural generation systems.
 *  - Read custom tile properties from external editors like Tiled.
 */

#include "TilemapLoader.h"
#include <iostream> // Optional: for debug output


/**
 * TilemapLoader::LoadTestMap()
 * ----------------------------
 * Creates a simple 10×10 tilemap for testing collision behavior.
 *
 * Layout:
 *  - Border tiles (outer edges) are solid walls.
 *  - Interior tiles are empty (non-solid).
 *
 * This allows the player to move freely inside the map while being blocked
 * by the outer boundary — perfect for testing AABB collision integration.
 */
Tilemap TilemapLoader::LoadTestMap()
{
    const int width = 10;
    const int height = 10;

    // Create a tilemap of the desired size
    Tilemap map(width, height);

    // Populate the map with tiles
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {

            Tile& tile = map.GetTile(x, y);

            // Assign a simple ID for demonstration
            tile.id = 1;

            // Make the border tiles solid
            bool isBorder =
                (x == 0) || (x == width - 1) ||
                (y == 0) || (y == height - 1);

            tile.isSolid = isBorder;

            // Example: no one-way platforms in this test map
            tile.isOneWay = false;
        }
    }

    return map;
}