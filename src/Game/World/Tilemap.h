#pragma once
#include "Game/World/Tile.h"
#include "Game/World/TileRect.h"  // Provides a renderer-independent rectangle type so Tilemap stays part of the core data layer.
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
    TileType GetTileType(int x, int y) const;  // Returns a tile's logical type safely and falls back to Empty for out-of-bounds access.
    void SetTile(int x, int y, TileType type); // Updates a tile's logical type safely while preserving Tile as the shared data object.
    TileRect GetTileRect(int x, int y) const;  // Returns a renderer-independent world-space rectangle for the tile.
    bool IsSolid(TileType type) const;         // Centralizes solid/non-solid rules so collision logic stays consistent.

    // -------------------------------------------------------------------------
    // Bounds Check
    // -------------------------------------------------------------------------
    bool IsInBounds(int x, int y) const;
};

