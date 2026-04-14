#pragma once

/**
 * ============================================================================
 * @file BiomeSelector.h
 * @brief Deterministic biomeId selector for chunk-grid coordinates.
 *
 * OVERVIEW
 * --------
 * BiomeSelector assigns a numeric biomeId (0–99) to each chunk coordinate
 * using deterministic low-frequency value noise. This ensures:
 *   • Stable biome regions for a given seed
 *   • Smooth transitions between biome zones
 *   • No biome *names* anywhere in the engine (numeric-only architecture)
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * • Returns ONLY numeric biomeId (0–99)
 * • Performs ZERO file I/O
 * • Performs ZERO path resolution
 * • Deterministic: same (chunkX, chunkY, seed) → same biomeId
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * • Does NOT map biomeId to biome names
 * • Does NOT load biome data
 * • Does NOT interpret PBBDDD chunk IDs
 *
 * ============================================================================
 */

namespace Game
{
    class BiomeSelector
    {
    public:
        /**
         * @brief Returns a numeric biomeId (0–99) for a given chunk coordinate.
         *
         * @param chunkX Chunk grid X coordinate
         * @param chunkY Chunk grid Y coordinate
         * @param seed   World seed
         *
         * @return int biomeId (0–99)
         */
        static int GetBiomeIdForChunk(int chunkX, int chunkY, int seed);
    };
}
