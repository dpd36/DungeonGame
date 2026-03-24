// Game/Difficulty/DifficultyConfig.h
#pragma once
#include <algorithm>

/**
 * DifficultyConfig
 * ----------------
 * Pure data container for all difficulty scaling parameters.
 * SRP: Only responsible for holding configuration data.
 * 
 * All values are clamped to valid ranges to prevent invalid generation.
 */
struct DifficultyConfig {
    // Platform generation parameters (0.0-1.0)
    float platformDensity{0.5f};        // How many platforms per chunk
    float gapFrequency{0.3f};            // How often gaps appear between platforms
    float verticalVariation{0.4f};        // How much vertical movement required
    float hazardFrequency{0.2f};          // How often hazards appear
    
    // Chunk selection parameters (0.0-1.0)
    float minChunkDifficulty{0.0f};        // Minimum difficulty for chunk selection
    float maxChunkDifficulty{1.0f};        // Maximum difficulty for chunk selection
    
    // Clamp all values to valid ranges
    void Clamp() {
        platformDensity = std::clamp(platformDensity, 0.0f, 1.0f);
        gapFrequency = std::clamp(gapFrequency, 0.0f, 1.0f);
        verticalVariation = std::clamp(verticalVariation, 0.0f, 1.0f);
        hazardFrequency = std::clamp(hazardFrequency, 0.0f, 1.0f);
        minChunkDifficulty = std::clamp(minChunkDifficulty, 0.0f, 1.0f);
        maxChunkDifficulty = std::clamp(maxChunkDifficulty, minChunkDifficulty, 1.0f);
    }
    
    // Constructor ensures values are clamped
    DifficultyConfig() {
        Clamp();
    }
};