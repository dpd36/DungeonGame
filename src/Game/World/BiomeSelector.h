#pragma once
#include <string>

namespace Game
{
    class BiomeSelector
    {
    public:
        static std::string GetBiomeForChunk(int chunkX, int chunkY, int seed);
        // Determines biome using deterministic noise → ensures same world layout for same seed
    };
}