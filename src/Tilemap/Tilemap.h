/**
 * Tilemap.h
 * ---------
 * Declares the Tilemap class, which stores a 2D grid of Tile objects.
 *
 * Purpose:
 *   - Represent the world as a grid of tiles.
 *   - Provide fast, safe access to tile metadata (collision, hazards, etc.).
 *   - Serve as the authoritative data structure for collision, rendering,
 *     procedural generation, and editor integration.
 *
 * Context:
 * -----------------
 * Introduces tile‑level collision metadata (solid tiles, one‑way
 * platforms, hazards, ladders, slopes, breakable tiles). The Tilemap class
 * stores these Tile objects and exposes them to the collision system and
 * editor.
 *
 * Design Goals:
 * -------------
 *   - Efficient memory layout (flat vector for cache locality).
 *   - Simple, predictable indexing (row‑major order).
 *   - Explicit bounds checking helper (IsInBounds).
 *   - Zero hidden behavior — Tilemap is a transparent container.
 *
 * Future Expansion:
 * -----------------
 *   - Multi‑layer tilemaps (background, collision, decoration).
 *   - Streaming large maps (chunked loading).
 *   - Integration with file‑based map loaders (JSON, TMX).
 */

#pragma once
#include <vector>
#include "Tile.h"

/**
 * IntRect
 * -------
 * Simple engine-side rectangle type used by Tilemap.
 *
 * Tilemap must remain independent from SDL and rendering-layer types.
 * Conversion to SDL_Rect should happen in renderer or debug systems.
 */
struct IntRect
{
    int x;
    int y;
    int w;
    int h;
};

class Tilemap {
public:

    // -------------------------------------------------------------------------
    // Dimensions
    // -------------------------------------------------------------------------
    // Width and height are measured in tiles, not pixels.
    // These values are immutable after construction.
    int width;                  // Number of tiles horizontally
    int height;                 // Number of tiles vertically


    /**
     * tileSizePx
     * ----------
     * Width/height of one tile in pixels.
     * - Matches the transparent container style of the existing class.
     * - Keeps integration simple with rendering and collision systems.
     * Default:
     * - 32 pixels
     */
    int tileSizePx;

    // -------------------------------------------------------------------------
    // Tile Storage
    // -------------------------------------------------------------------------
    // Tiles are stored in a flat vector for cache efficiency.
    // Indexing formula: index = y * width + x
    //
    // This layout:
    //   - Improves iteration performance (tight loops in collision/rendering).
    //   - Simplifies serialization.
    //   - Matches common tilemap formats (Tiled, JSON arrays).
    std::vector<Tile> tiles;


    // -------------------------------------------------------------------------
    // Constructor
    // -------------------------------------------------------------------------
    // Allocates a tilemap of the given size.
    // All tiles are default‑initialized (id = 0, all metadata = false).
    Tilemap(int width, int height, int tileSizePx);

    // ---------------------------------------------------------------------
    // Dimension Accessors
    // ---------------------------------------------------------------------
    int GetWidth() const;
    int GetHeight() const;
    int GetTileSizePx() const;

    // -------------------------------------------------------------------------
    // Tile Accessors
    // -------------------------------------------------------------------------
    // These functions return references to tiles at (x, y).
    //
    // IMPORTANT:
    //   - These functions DO NOT perform bounds checking.
    //   - Call IsInBounds(x, y) before using them if safety is required.
    //
    // Rationale:
    //   - Collision and rendering systems call GetTile thousands of times
    //     per frame; removing bounds checks avoids unnecessary overhead.
    Tile& GetTile(int x, int y);
    const Tile& GetTile(int x, int y) const;

    /**
     * GetTileSafe(x, y)
     * -----------------
     * Returns a copy of the tile at (x, y).
     * - If out of bounds, return an Empty tile
     * - Never crash
     * We return the value?
     * - We need a safe return for out-of-bounds cases.
     * - Returning a copy avoids returning invalid references.
     */
    Tile GetTileSafe(int x, int y) const;

    /**
     * SetTile(x, y, tile)
     * -------------------
     * Safely writes a full tile into the map.
     * If out of bounds:
     * - does nothing
     * - does not crash
     */
    void SetTile(int x, int y, const Tile& tile);

    /**
     * SetTileType(x, y, type)
     * -----------------------
     * Convenience helper that creates a tile from a logical type
     * and stores it at the requested location.
     */
    void SetTileType(int x, int y, TileType type);

    /**
     * GetTileRect(x, y)
     * -----------------
     * Returns the world-space rectangle for the tile at grid position (x, y).
     * Example:
     * - x = 2, y = 3, tileSizePx = 32
     * - rect = {64, 96, 32, 32}
     */
    IntRect GetTileRect(int x, int y) const;

    /**
     * IsSolid(type)
     * -------------
     * Logical helper required by the assignment.
     * Delegates to Tile::IsSolidType().
     */
    bool IsSolid(TileType type) const;

    // -------------------------------------------------------------------------
    // Bounds Checking
    // -------------------------------------------------------------------------
    // Returns true if (x, y) is inside the tilemap.
    // This is essential for preventing invalid memory access.
    bool IsInBounds(int x, int y) const;


private:

  // ---------------------------------------------------------------------
    // Internal Dimensions
    // ---------------------------------------------------------------------
    int width;
    int height;
    int tileSizePx;

    // ---------------------------------------------------------------------
    // Tile Storage
    // ---------------------------------------------------------------------
    // Stored in row-major order
    std::vector<Tile> tiles;

    /**
     * GetIndex(x, y)
     * --------------
     * Converts 2D grid coordinates into the flat vector index.
     *
     * Kept private because callers should not rely on storage details directly.
     */
    int GetIndex(int x, int y) const;
};

