#pragma once

#include <vector>
#include "Game/World/Tile.h"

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

class Tilemap {
public:

    // -------------------------------------------------------------------------
    // Dimensions
    // -------------------------------------------------------------------------
    // Width and height are measured in tiles, not pixels.
    // These values are immutable after construction.
    int width;      // Number of tiles horizontally
    int height;     // Number of tiles vertically

    // -------------------------------------------------------------------------
    // Rendering Metadata (NEW)
    // -------------------------------------------------------------------------
    // Pixel size of each tile for rendering. Does not affect collision logic.
    int tileSizePx = 32;

    // -------------------------------------------------------------------------
    // Tile Storage
    // -------------------------------------------------------------------------
    // Tiles are stored in a flat vector for cache efficiency.
    // Indexing formula: index = y * width + x
    std::vector<Tile> tiles;

    // -------------------------------------------------------------------------
    // Constructor
    // -------------------------------------------------------------------------
    // Allocates a tilemap of the given size.
    // All tiles are default‑initialized (id = 0, all metadata = false).
    Tilemap(int width, int height);

    // -------------------------------------------------------------------------
    // Accessors (NEW)
    // -------------------------------------------------------------------------
    int GetWidth() const  { return width; }
    int GetHeight() const { return height; }

    // -------------------------------------------------------------------------
    // Tile Accessors
    // -------------------------------------------------------------------------
    // These functions return references to tiles at (x, y).
    //
    // IMPORTANT:
    //   - These functions DO NOT perform bounds checking.
    //   - Call IsInBounds(x, y) before using them if safety is required.
    Tile& GetTile(int x, int y);
    const Tile& GetTile(int x, int y) const;

    // -------------------------------------------------------------------------
    // Bounds Checking
    // -------------------------------------------------------------------------
    bool IsInBounds(int x, int y) const;
};