#include "Game/World/Tilemap.h"
#include <stdexcept>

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
};

/**
 * const Tile& GetTile(int x, int y) const
 * ---------------------------------------
 * Const version of GetTile() for read‑only access.
 */
const Tile& Tilemap::GetTile(int x, int y) const
{
    return tiles[y * width + x];
};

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
};