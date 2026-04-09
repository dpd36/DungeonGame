#pragma once

/**
 * @file GeneratedLevel.h
 * @brief Value object returned by LevelGenerator.
 *
 * Pure data: no behavior, no ECS, no world mutation.
 */

#include <string>
#include <vector>

#include "Game/World/Tilemap.h"
#include "Game/World/SpawnRequest.h"

namespace Game
{

    struct GeneratedLevel
    {
        Tilemap tilemap;
        std::vector<Game::SpawnRequest> spawns;
        int seed = 0;
       // std::string biome;

        // FIX: Tilemap has no default constructor, so we must define one.
        GeneratedLevel(int width, int height, int tileSize)
            : tilemap(width, height, tileSize, tileSize)
        {}
    };
}