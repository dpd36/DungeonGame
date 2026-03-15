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
