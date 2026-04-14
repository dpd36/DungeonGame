/**
 * ============================================================================
 * @file BiomeSelector.cpp
 * @brief Deterministic biomeId selector using smooth value noise.
 *
 * OVERVIEW
 * --------
 * Produces stable biome regions by sampling low-frequency value noise.
 * This avoids per-chunk flickering and creates natural biome clustering.
 *
 * OUTPUT
 * ------
 * Returns ONLY numeric biomeId (0–99). The engine no longer uses biome names.
 *
 * ============================================================================
 */

#include "Game/World/BiomeSelector.h"
#include <cmath>
#include <cstdint>

namespace Game
{
    // -------------------------------------------------------------------------
    // Internal deterministic hash → float 0..1
    // -------------------------------------------------------------------------
    namespace
    {
        static float HashToUnitFloat(int x, int y, int seed)
        {
            std::uint32_t n =
                static_cast<std::uint32_t>(x) * 374761393u ^
                static_cast<std::uint32_t>(y) * 668265263u ^
                static_cast<std::uint32_t>(seed) * 2246822519u;

            n = (n ^ (n >> 13)) * 1274126177u;
            n ^= (n >> 16);

            return static_cast<float>(n) / static_cast<float>(0xFFFFFFFFu);
        }

        static float SmoothStep(float t)
        {
            return t * t * (3.0f - 2.0f * t);
        }

        static float Lerp(float a, float b, float t)
        {
            return a + (b - a) * t;
        }

        static float SampleSmoothValueNoise(float x, float y, int seed)
        {
            const int x0 = static_cast<int>(std::floor(x));
            const int y0 = static_cast<int>(std::floor(y));
            const int x1 = x0 + 1;
            const int y1 = y0 + 1;

            const float tx = SmoothStep(x - static_cast<float>(x0));
            const float ty = SmoothStep(y - static_cast<float>(y0));

            const float v00 = HashToUnitFloat(x0, y0, seed);
            const float v10 = HashToUnitFloat(x1, y0, seed);
            const float v01 = HashToUnitFloat(x0, y1, seed);
            const float v11 = HashToUnitFloat(x1, y1, seed);

            const float top    = Lerp(v00, v10, tx);
            const float bottom = Lerp(v01, v11, tx);

            return Lerp(top, bottom, ty);
        }
    } // namespace

    // -------------------------------------------------------------------------
    // PUBLIC API — returns numeric biomeId (0–99)
    // -------------------------------------------------------------------------
    int BiomeSelector::GetBiomeIdForChunk(int chunkX, int chunkY, int seed)
    {
        // Lower frequency → larger biome regions
        const float biomeScale = 0.35f;

        const float noise = SampleSmoothValueNoise(
            static_cast<float>(chunkX) * biomeScale,
            static_cast<float>(chunkY) * biomeScale,
            seed);

        // Map noise ranges to biome IDs.
        // These IDs must match BiomeSpawnRules.json and ChunkRegistry usage.
        if (noise < 0.33f)
            return 1; // Desert biomeId

        if (noise < 0.66f)
            return 2; // Forest biomeId

        return 3;     // Cave biomeId
    }

} // namespace Game
