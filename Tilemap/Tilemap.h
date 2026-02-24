/**
 * Tilemap.h
 * ---------
 * Declares the Tilemap class, which stores a 2D grid of Tile objects.
 *
 * This class is a foundational component of the engine. It allows the game
 * to represent world geometry, collision boundaries, and tile-based gameplay
 * elements. SCRUM-64 builds on this by adding collision metadata to each Tile.
 */

#pragma once
#include <vector>
#include "Tile.h"

class Tilemap {
public:
    int width;                  // Number of tiles horizontally
    int height;                 // Number of tiles vertically
    std::vector<Tile> tiles;    // Flat array storing all tiles

    // Constructor: creates a tilemap of the given size
    Tilemap(int width, int height);

    // Accessors for reading/writing tiles
    Tile& GetTile(int x, int y);
    const Tile& GetTile(int x, int y) const;

    // Bounds checking helper
    bool IsInBounds(int x, int y) const;
};
