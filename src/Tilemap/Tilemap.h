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
#include <SDL2/SDL.h>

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


    // -------------------------------------------------------------------------
    // Bounds Checking
    // -------------------------------------------------------------------------
    // Returns true if (x, y) is inside the tilemap.
    // This is essential for preventing invalid memory access.
    bool IsInBounds(int x, int y) const;

    /**
     * PrintToConsole()
     * ----------------
     * Prints the tilemap using one character per tile.
     *
     * This is useful for and quick debugging.
     */
    void PrintToConsole() const;

private:
    /**
     * GetIndex(x, y)
     * --------------
     * Converts 2D grid coordinates into the flat vector index.
     *
     * Kept private because callers should not rely on storage details directly.
     */
    int GetIndex(int x, int y) const;
};

