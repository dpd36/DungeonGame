#include "Game/World/BiomeSelector.h"
#include <cmath>
#include <cstdint>


namespace Game
{
    /*
    // Simple deterministic pseudo-noise (NO dependencies, no libs)
    static float SimpleNoise(int x, int y, int seed)
    {
        int n = x * 49632 + y * 325176 + seed;
        n = (n << 13) ^ n;
        return 1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f;
        // Generates value between -1 and 1 → used to assign biome zones safely
    }

    std::string BiomeSelector::GetBiomeForChunk(int chunkX, int chunkY, int seed)
    {
        float noise = SimpleNoise(chunkX, chunkY, seed);

        if (noise < -0.3f)
            return "Desert";   // Low noise → dry biome

        if (noise < 0.3f)
            return "Forest";   // Mid noise → balanced biome

        return "Cave";         // High noise → underground biome

        // This mapping ensures at least 3 biomes and keeps distribution simple and stable
    } */
    namespace
    {
        static float HashToUnitFloat(int x, int y, int seed)
        {
            // Converts chunk-space coordinates + seed into a stable pseudo-random value.
            // This stays deterministic without adding third-party noise libraries.
            std::uint32_t n =
                static_cast<std::uint32_t>(x) * 374761393u ^
                static_cast<std::uint32_t>(y) * 668265263u ^
                static_cast<std::uint32_t>(seed) * 2246822519u;

            n = (n ^ (n >> 13)) * 1274126177u;
            n ^= (n >> 16);

            return static_cast<float>(n) / static_cast<float>(0xFFFFFFFFu);
            // Returns 0..1 → useful as the base value for smooth biome sampling.
        }

        static float SmoothStep(float t)
        {
            // Smooth interpolation curve to avoid sharp biome edges between chunk regions.
            // This helps create larger natural-looking biome zones.
            return t * t * (3.0f - 2.0f * t);
        }

        static float Lerp(float a, float b, float t)
        {
            // Simple interpolation helper used by value noise sampling.
            return a + (b - a) * t;
        }

        static float SampleSmoothValueNoise(float x, float y, int seed)
        {
            // Samples low-frequency deterministic value noise using bilinear interpolation.
            // This creates regional biome clustering instead of noisy per-chunk flipping.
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

    std::string BiomeSelector::GetBiomeForChunk(int chunkX, int chunkY, int seed)
    {
        // Samples chunk coordinates at a lower frequency so neighboring chunks
        // tend to belong to the same biome region.
        const float biomeScale = 0.35f;
        const float noise = SampleSmoothValueNoise(
            static_cast<float>(chunkX) * biomeScale,
            static_cast<float>(chunkY) * biomeScale,
            seed);

        if (noise < 0.33f)
            return "Desert"; // Lower range → dry/open biome region

        if (noise < 0.66f)
            return "Forest"; // Middle range → balanced biome region

        return "Cave";       // Upper range → enclosed/underground biome region
    }
}