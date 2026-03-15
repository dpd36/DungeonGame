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
/**
 * LevelData
 * ---------
 * Complete level output from the generator.
 * Contains both the tilemap and metadata about the level.
 */
struct LevelData
{
    std::unique_ptr<Tilemap> tilemap;  // Final tile grid
    int seed;                           // Seed used for generation
    bool isValid;                        // Whether level passed validation
    std::vector<std::string> warnings;   // Any generation warnings
    
    // Constructor - creates empty level data
    explicit LevelData(int seedValue)
        : tilemap(nullptr)
        , seed(seedValue)
        , isValid(false)
    {}
    
    // Constructor with dimensions - creates tilemap
    LevelData(int width, int height, int tileSizePx, int seedValue)
        : tilemap(std::make_unique<Tilemap>(width, height))
        , seed(seedValue)
        , isValid(false)
    {}
    
    // Move constructor
    LevelData(LevelData&& other) noexcept
        : tilemap(std::move(other.tilemap))
        , seed(other.seed)
        , isValid(other.isValid)
        , warnings(std::move(other.warnings))
    {}
    
    // Move assignment
    LevelData& operator=(LevelData&& other) noexcept
    {
        if (this != &other)
        {
            tilemap = std::move(other.tilemap);
            seed = other.seed;
            isValid = other.isValid;
            warnings = std::move(other.warnings);
        }
        return *this;
    }
    
    // Disable copy
    LevelData(const LevelData&) = delete;
    LevelData& operator=(const LevelData&) = delete;
    
    // Destructor
    ~LevelData() = default;
};

/**
 * GenerationContext
 * -----------------
 * Shared context passed through pipeline stages.
 */
struct GenerationContext
{
    // Configuration
    int seed;                          // Current seed
    int levelWidth;                    // Target level width (in tiles)
    int levelHeight;                    // Target level height (in tiles)
    int chunkWidth;                     // Standard chunk width
    int chunkHeight;                     // Standard chunk height
    int tileSize;                       // Tile size in pixels
    
    // Stage 1: Seed initialized here
    
    // Stage 2: Chunk Selection output
    std::vector<std::string> selectedChunkTemplates;
    std::vector<int> selectedChunkIds;
    
    // Stage 3: Chunk Generation output
    std::vector<Chunk> generatedChunks;
    
    // Stage 4: Stitching output (positions set in chunks)
    
    // Stage 5: Validation result
    bool playable = false;
    
    // Random number generator (seeded deterministically)
    std::mt19937 rng;
    
    // Constructor
    GenerationContext(int width, int height, int chunkW, int chunkH, int tileSz)
        : levelWidth(width)
        , levelHeight(height)
        , chunkWidth(chunkW)
        , chunkHeight(chunkH)
        , tileSize(tileSz)
        , rng(0) // Will be reseeded during seed initialization
    {}
};