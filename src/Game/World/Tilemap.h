#pragma once
#include "Game/World/Tile.h"
#include <vector>

/**
 * Tilemap.h
 * ---------
 * Stores a 2D grid of Tile objects in a flat vector.
 *
 * Responsibilities:
 *   - Provide fast access to tile metadata (solid, hazard, etc.)
 *   - Serve as the authoritative world representation for collision,
 *     rendering, and procedural generation.
 *
 * Notes:
 *   - Tiles are stored row‑major: index = y * width + x
 *   - Bounds checking is explicit (IsInBounds)
 *   - Tile size is constructor‑driven (no hard‑coded defaults)
 */

class Tilemap {
public:

    // -------------------------------------------------------------------------
    // Constructors
    // -------------------------------------------------------------------------
    Tilemap(int width, int height, int tileWidth, int tileHeight);

    // -------------------------------------------------------------------------
    // Dimensions (in tiles)
    // -------------------------------------------------------------------------
    int width;      // number of tiles horizontally
    int height;     // number of tiles vertically

    // -------------------------------------------------------------------------
    // Tile size (in pixels)
    // -------------------------------------------------------------------------
    int tileWidth;      // width of a tile in pixels
    int tileHeight;     // height of a tile in pixels

    // -------------------------------------------------------------------------
    // Tile Storage (full Tile objects)
    // -------------------------------------------------------------------------
    std::vector<Tile> tiles;

    // -------------------------------------------------------------------------
    // Accessors
    // -------------------------------------------------------------------------
    int GetWidth()      const { return width; }
    int GetHeight()     const { return height; }
    int GetTileWidth()  const { return tileWidth; }
    int GetTileHeight() const { return tileHeight; }

    // -------------------------------------------------------------------------
    // Tile Access
    // -------------------------------------------------------------------------
    Tile&       GetTile(int x, int y);
    const Tile& GetTile(int x, int y) const;

    // -------------------------------------------------------------------------
    // Bounds Check
    // -------------------------------------------------------------------------
    bool IsInBounds(int x, int y) const;
};

