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