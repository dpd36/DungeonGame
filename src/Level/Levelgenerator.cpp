/**
 * LevelGenerator.cpp
 * ------------------
 * Implements the modular pipeline level generator.
 */

#include "LevelGenerator.h"
#include <iostream>
#include <ctime>
#include <algorithm>
#include <queue>
#include <stdexcept>

// ========== CONSTRUCTOR ==========

LevelGenerator::LevelGenerator(int levelWidth, int levelHeight, 
                               int chunkW, int chunkH, int tileSz)
    : targetWidth(levelWidth)
    , targetHeight(levelHeight)
    , chunkWidth(chunkW)
    , chunkHeight(chunkH)
    , tileSize(tileSz)
    , context(levelWidth, levelHeight, chunkW, chunkH, tileSz)
{
    // Validate inputs
    if (levelWidth <= 0 || levelHeight <= 0)
        throw std::invalid_argument("Level dimensions must be positive");
    
    if (chunkW <= 0 || chunkH <= 0)
        throw std::invalid_argument("Chunk dimensions must be positive");
    
    if (tileSz <= 0)
        throw std::invalid_argument("Tile size must be positive");
    
    if (levelWidth % chunkWidth != 0 || levelHeight % chunkHeight != 0)
    {
        LogDebug("Warning: Level dimensions not multiple of chunk dimensions. "
                 "Last chunk will be partial.");
    }
}

// ========== PUBLIC API ==========

LevelData LevelGenerator::GenerateLevel(std::optional<int> seed)
{
    try {
        LogDebug("=== Starting Level Generation Pipeline ===");
        
        // Run pipeline stages in order
        InitializeSeed(seed);
        SelectChunks();
        
        if (context.selectedChunkTemplates.empty())
        {
            throw std::runtime_error("No chunks selected for generation");
        }
        
        GenerateChunks();
        StitchChunks();
        
        // Build final tilemap
        std::unique_ptr<Tilemap> finalMap = BuildTilemapFromChunks();
        
        // Validate
        ValidatePlayability(*finalMap);
        
        // Create result
        LevelData result(targetWidth, targetHeight, tileSize, context.seed);
        result.tilemap = std::move(finalMap);
        result.isValid = context.playable;
        
        LogDebug("=== Generation Complete (Valid: " + std::string(result.isValid ? "Yes" : "No") + ") ===");
        
        return result;
    }
    catch (const std::exception& e) {
        LogDebug(std::string("Generation failed: ") + e.what());
        LevelData result(targetWidth, targetHeight, tileSize, context.seed);
        result.isValid = false;
        result.warnings.push_back(e.what());
        return result;
    }
}