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
    : width(width), height(height),tileSizePx(tileSizePx)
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
 * GetWidth()
 * ----------
 * Returns the map width in tiles.
 */
int Tilemap::GetWidth() const
{
    return width;
}

/**
 * GetHeight()
 * -----------
 * Returns the map height in tiles.
 */
int Tilemap::GetHeight() const
{
    return height;
}
/**
 * GetTileSizePx()
 * ---------------
 * Returns the tile size in pixels.
 */
int Tilemap::GetTileSizePx() const
{
    return tileSizePx;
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
 * Tile GetTileSafe(int x, int y) const
 * ------------------------------------
 * Behavior:
 * - returns the requested tile if in bounds
 * - returns an Empty tile if out of bounds
 * Why a copy instead of a reference?
 * - references cannot safely refer to a temporary fallback tile
 * - a returned copy is simple and safe
 */
Tile Tilemap::GetTileSafe(int x, int y) const
{
    if (!IsInBounds(x, y)) {
        return Tile::MakeFromType(TileType::Empty);
    }

    return GetTile(x, y);
}


/**
 * SetTile(x, y, tile)
 * -------------------
 * Safely updates a tile in the map
 * Out-of-bounds writes are ignored to prevent crashes.
 */
void Tilemap::SetTile(int x, int y, const Tile& tile)
{
    if (!IsInBounds(x, y)) {
        return;
    }

    tiles[GetIndex(x, y)] = tile;
}


/**
 * SetTileType(x, y, type)
 * -----------------------
 * Convenience method that creates a tile from a logical type and stores it.
 *
 * This centralizes type-based tile creation and avoids duplicating setup logic.
 */
void Tilemap::SetTileType(int x, int y, TileType type)
{
    if (!IsInBounds(x, y)) {
        return;
    }

    tiles[GetIndex(x, y)] = Tile::MakeFromType(type);
}


/**
 * GetTileRect(x, y)
 * -----------------
 * Returns the world-space rectangle for the given tile.
 *
 * This supports:
 * - rendering
 * - collision debugging
 * - future editor tools
 */
SDL_Rect Tilemap::GetTileRect(int x, int y) const
{
    SDL_Rect rect;
    rect.x = x * tileSizePx;
    rect.y = y * tileSizePx;
    rect.w = tileSizePx;
    rect.h = tileSizePx;
    return rect;
}


/**
 * IsSolid(type)
 * -------------
 * Returns whether the logical tile type is considered solid.
 */
bool Tilemap::IsSolid(TileType type) const
{
    return Tile::IsSolidType(type);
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

/**
 * PrintToConsole()
 * ----------------
 * Prints the map in a simple text format for debugging.
 *
 * Example output:
 * W W W W W
 * W . . . W
 * W . E . W
 * W W W W W
 *
 * This directly supports the assignment requirement to verify tile placement.
 */
void Tilemap::PrintToConsole() const
{
    std::cout << "Tilemap (" << width << " x " << height
              << "), tileSizePx = " << tileSizePx << "\n";

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Tile& tile = GetTile(x, y);
            std::cout << Tile::ToDebugChar(tile.type) << ' ';
        }
        std::cout << '\n';
    }
}
