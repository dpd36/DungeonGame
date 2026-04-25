#include <cassert>
#include <iostream>

#include "Game/World/BiomeSelector.h"

void TestBiomeIsDeterministic()
{
    int seed = 12345;
    int x = 2;
    int y = 3;

    int biome1 = Game::BiomeSelector::GetBiomeIdForChunk(x, y, seed);
    int biome2 = Game::BiomeSelector::GetBiomeIdForChunk(x, y, seed);

    assert(biome1 == biome2);
}

void TestBiomeIdIsValidRange()
{
    int seed = 12345;

    for (int x = 0; x < 5; x++)
    {
        for (int y = 0; y < 5; y++)
        {
            int biome = Game::BiomeSelector::GetBiomeIdForChunk(x, y, seed);

            // Must be between 0 and 99
            assert(biome >= 0 && biome <= 99);
        }
    }
}

void TestDifferentSeedsProduceValidBiome()
{
    int x = 1;
    int y = 1;

    for (int seed = 1; seed <= 10; seed++)
    {
        int biome = Game::BiomeSelector::GetBiomeIdForChunk(x, y, seed);

        assert(biome >= 0 && biome <= 99);
    }
}

int main()
{
    TestBiomeIsDeterministic();
    TestBiomeIdIsValidRange();
    TestDifferentSeedsProduceValidBiome();

    std::cout << "All Biome Assignment tests passed.\n";
    return 0;
}