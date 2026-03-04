/**
 * Tilemap.cpp
 * ------------
 * This file implements the Tilemap class, which represents a 2D grid of tiles
 * used by the game world. Each tile contains metadata (such as collision
 * properties) that the engine uses for physics, rendering, and gameplay logic.
 *
 * SCRUM-64 Context:
 * -----------------
 * The Tilemap system did not previously exist in the project. SCRUM-64 requires
 * defining tile-level collision properties (e.g., solid tiles, one-way tiles).
 * To support that, we must first create a Tilemap structure capable of storing
 * and retrieving Tile objects in a 2D grid.
 *
 * Responsibilities of Tilemap:
 * ----------------------------
 * - Store a width × height grid of Tile objects.
 * - Provide safe access to tiles using (x, y) coordinates.
 * - Offer bounds checking to prevent invalid memory access.
 * - Serve as the foundation for collision detection and world generation.
 *
 * This implementation is intentionally minimal. It provides the essential
 * functionality needed for SCRUM-64 and future tasks such as loading maps
 * from files, rendering tile layers, and integrating with the collision system.
 */

#include "Tilemap.h"
#include <stdexcept>   // for std::runtime_error


/**
 * Constructor: Tilemap(int width, int height)
 * -------------------------------------------
 * Creates a tilemap with the given dimensions.
 *
 * Parameters:
 *  - width:  number of tiles horizontally
 *  - height: number of tiles vertically
 *
 * Behavior:
 *  - Validates that dimensions are positive.
 *  - Allocates a flat vector of Tile objects sized width * height.
 *  - Tiles are default-initialized (id = 0, isSolid = false, etc.).
 */
Tilemap::Tilemap(int width, int height)
    : width(width), height(height)
{
    if (width <= 0 || height <= 0) {
        throw std::runtime_error("Tilemap dimensions must be positive");
    }

    // Allocate the tile grid (stored as a 1D vector for cache efficiency)
    tiles.resize(width * height);
}


/**
 * Tile& GetTile(int x, int y)
 * ---------------------------
 * Returns a reference to the tile at the given (x, y) coordinate.
 *
 * NOTE:
 *  - This function does NOT perform bounds checking for performance reasons.
 *  - Call IsInBounds(x, y) before using GetTile() if safety is required.
 *
 * Example:
 *  if (map.IsInBounds(px, py)) {
 *      Tile& t = map.GetTile(px, py);
 *      if (t.isSolid) { ... }
 *  }
 */
Tile& Tilemap::GetTile(int x, int y)
{
    return tiles[y * width + x];
}


/**
 * const Tile& GetTile(int x, int y) const
 * ---------------------------------------
 * Const version of GetTile() for read-only access.
 */
const Tile& Tilemap::GetTile(int x, int y) const
{
    return tiles[y * width + x];
}


/**
 * bool IsInBounds(int x, int y) const
 * -----------------------------------
 * Returns true if (x, y) is inside the tilemap.
 *
 * This is essential for preventing out-of-range access when performing:
 *  - Collision checks
 *  - Rendering
 *  - Pathfinding
 *  - Procedural generation
 */
bool Tilemap::IsInBounds(int x, int y) const
{
    return x >= 0 && x < width &&
           y >= 0 && y < height;
}