/**
 * LevelGenerator.h
 * ----------------
 * Declares the LevelGenerator class with a modular pipeline architecture.
 */

#pragma once
#include "Tilemap/Tilemap.h"
#include <string>
#include <functional>
#include <memory>
#include <vector>
#include <random>
#include <optional>
#include <stdexcept>

// Forward declarations for pipeline stage interfaces
class ChunkSource;
class ChunkGenerator;
class ChunkStitcher;
class LevelValidator;

/**
 * TileType
 * --------
 * Constants for tile identification
 */
enum TileType {
    TILE_EMPTY = 0,
    TILE_SOLID = 1,
    TILE_PLATFORM = 2,
    TILE_EXIT = 3,
    TILE_ENTRANCE = 4
};

/**
 * Chunk
 * -----
 * Represents a single chunk of level data (a smaller tile grid).
 */
struct Chunk
{
    int id;                          // Unique identifier for this chunk
    int width;                       // Width in tiles
    int height;                      // Height in tiles
    std::vector<Tile> tiles;         // Tile data (row-major)
    std::string templateName;        // Name of source template (if any)
    
    // Metadata for stitching (positions are set during stitching stage)
    int gridX = -1;                   // Position in chunk grid
    int gridY = -1;
    
    // Helper to get tile at local coordinates
    Tile& GetTile(int x, int y) 
    { 
        return tiles[y * width + x]; 
    }
    
    const Tile& GetTile(int x, int y) const 
    { 
        return tiles[y * width + x]; 
    }
    
    // Check if local coordinates are valid
    bool IsInBounds(int x, int y) const
    {
        return x >= 0 && x < width && y >= 0 && y < height;
    }
};