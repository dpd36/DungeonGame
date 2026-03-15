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