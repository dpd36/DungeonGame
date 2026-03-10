/**
 * Tilemap.cpp
 * ------------
 * Implements the Tilemap class, which represents a 2D grid of Tile objects.
 *
 * Responsibilities:
 *   - Allocate and store a tile grid.
 *   - Provide fast access to tile metadata.
 *   - Ensure safe bounds checking when needed.
 *
 * Context:
 * -----------------
 * The Tilemap is the backbone of tile‑level collision. Each Tile contains
 * metadata such as:
 *   - isSolid
 *   - isOneWay
 *   - isHazard
 *   - isLadder
 *   - isSlope
 *   - isBreakable
 *
 * The collision system (Collision.cpp) queries this metadata through
 * Tilemap::GetTile() during AABB resolution.
 *
 * Design Notes:
 * -------------
 *   - Tiles are stored in a flat vector for cache locality.
 *   - No bounds checking is performed in GetTile() for performance reasons.
 *   - IsInBounds() is provided for safety when needed.
 */

#include "Tilemap.h"
#include <stdexcept>   // for std::runtime_error
#include <iostream>    // for debug printing


/**
 * Constructor: Tilemap(int width, int height)
 * -------------------------------------------
 * Creates a tilemap with the given dimensions.
 *
 * Parameters:
 *   width  - number of tiles horizontally
 *   height - number of tiles vertically
 *
 * Behavior:
 *   - Validates that dimensions are positive.
 *   - Allocates a flat vector of Tile objects sized width * height.
 *   - Tiles are default‑initialized (id = 0, all metadata = false).
 *
 * Rationale:
 *   - Using a flat vector improves iteration performance.
 *   - Default initialization ensures predictable behavior.
 */
Tilemap::Tilemap(int width, int height,int tileSizePx)
    : width(width), height(height),tileSizePx(32)
{
    if (width <= 0 || height <= 0) {
        throw std::runtime_error("Tilemap dimensions must be positive");
    }
     if (tileSizePx <= 0) {
        throw std::runtime_error("Tile size must be positive");
    }

    // Allocate the tile grid (stored as a 1D vector for cache efficiency)
    tiles.resize(width * height);
}

/**
 * GetIndex(x, y)
 * --------------
 * Converts 2D tile coordinates to the row-major flat index:
 * index = y * width + x
 * Keeping this logic in one function reduces the chance of indexing bugs.
 */
int Tilemap::GetIndex(int x, int y) const
{
    return y * width + x;
}

/**
 * Tile& GetTile(int x, int y)
 * ---------------------------
 * Returns a reference to the tile at the given (x, y) coordinate.
 *
 * NOTE:
 *   - This function does NOT perform bounds checking.
 *   - Call IsInBounds(x, y) before using GetTile() if safety is required.
 *
 * Example:
 *   if (map.IsInBounds(px, py)) {
 *       Tile& t = map.GetTile(px, py);
 *       if (t.isSolid) { ... }
 *   }
 *
 * Performance:
 *   - This function is called frequently by collision and rendering systems.
 *   - Avoiding bounds checks keeps the inner loops tight.
 */
Tile& Tilemap::GetTile(int x, int y)
{
    return tiles[y * width + x];
}


/**
 * const Tile& GetTile(int x, int y) const
 * ---------------------------------------
 * Const version of GetTile() for read‑only access.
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
 * This is essential for preventing out‑of‑range access when performing:
 *   - Collision checks
 *   - Rendering
 *   - Pathfinding
 *   - Procedural generation
 *
 * Rationale:
 *   - Keeping bounds checks separate allows GetTile() to remain fast.
 */
bool Tilemap::IsInBounds(int x, int y) const
{
    return x >= 0 && x < width &&
           y >= 0 && y < height;
}
