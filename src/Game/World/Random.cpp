#include "Game/World/Random.h"

namespace Random
{
    std::mt19937 rng;
    uint32_t currentSeed = 0;
} // namespace Random