#include "Game/World/BiomeSelector.h"
#include <cmath>

namespace Game
{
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
    }
}