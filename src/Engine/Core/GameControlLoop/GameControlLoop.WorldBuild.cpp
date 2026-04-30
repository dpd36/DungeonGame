/**
 * @file GameControlLoop.WorldBuild.cpp
 * @brief Option-to-world conversion helpers.
 *
 * Responsibilities in this unit:
 * - Translate NewGameOptions into procedural generation inputs.
 * - Enforce biome weighting and dungeon defaults.
 * - Inject optional chest spawn requests onto generated worlds.
 *
 * Non-responsibilities:
 * - Runtime world installation into systems.
 * - Save-file parsing/serialization.
 */

#include "Engine/Core/GameControlLoop.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <limits>
#include <random>
#include <unordered_map>
#include <unordered_set>

namespace
{
    constexpr int kDungeonChestEntityId = 3020000;

    int BiomeIdFromName(const std::string& biomeName)
    {
        if (biomeName == "Dungeon") return 1;
        if (biomeName == "Forest")  return 2;
        if (biomeName == "Desert")  return 3;
        if (biomeName == "Cave")    return 4;
        return 1;
    }

    int RoomCountFromWorldSize(const std::string& worldSize)
    {
        if (worldSize == "Small")  return 5;
        if (worldSize == "Large")  return 12;
        return 8;
    }

    int64_t GridKey(int gridX, int gridY)
    {
        return (static_cast<int64_t>(gridX) << 32) ^
               static_cast<uint32_t>(gridY);
    }

    void AppendChestSpawnsAtChunkPlayerSpawns(Game::LoadedGame& game,
                                              int chestSpawnChancePercent,
                                              unsigned int seed)
    {
        const int chance = std::clamp(chestSpawnChancePercent, 0, 100);
        if (chance <= 0)
            return;

        std::unordered_set<int64_t> occupied;
        occupied.reserve(game.pendingSpawns.size() * 2);

        int playerStartX = std::numeric_limits<int>::min();
        int playerStartY = std::numeric_limits<int>::min();

        for (const auto& req : game.pendingSpawns)
        {
            occupied.insert(GridKey(req.gridX, req.gridY));

            if (req.entityId == 1001000)
            {
                playerStartX = req.gridX;
                playerStartY = req.gridY;
            }
        }

        std::mt19937 rng(seed ^ 0xC0FFEEu);
        std::uniform_int_distribution<int> roll(1, 100);

        const auto chunks = game.worldGrid.ExportChunks();
        for (const auto& chunk : chunks)
        {
            if (chunk.playerSpawnPoints.empty())
                continue;

            const int tileW = chunk.GetTileWidth();
            const int tileH = chunk.GetTileHeight();
            if (tileW <= 0 || tileH <= 0)
                continue;

            const int chunkTileX = chunk.worldX / tileW;
            const int chunkTileY = chunk.worldY / tileH;

            for (const auto& spawn : chunk.playerSpawnPoints)
            {
                if (roll(rng) > chance)
                    continue;

                const int worldTileX = chunkTileX + spawn.x;
                const int worldTileY = chunkTileY + spawn.y;

                if (worldTileX == playerStartX && worldTileY == playerStartY)
                    continue;

                const int64_t key = GridKey(worldTileX, worldTileY);
                if (occupied.find(key) != occupied.end())
                    continue;

                Game::SpawnRequest chest{};
                chest.entityId = kDungeonChestEntityId;
                chest.level = 0;
                chest.source = Game::SpawnSource::Direct;
                chest.gridX = worldTileX;
                chest.gridY = worldTileY;
                game.pendingSpawns.push_back(chest);

                occupied.insert(key);
            }
        }
    }
}

namespace Game
{
    LoadedGame GameControlLoop::BuildWorldFromOptions(const NewGameOptions& opts) const
    {
        GameLoader loader;

        const int roomCount = RoomCountFromWorldSize(opts.worldSize);

        unsigned int seed = opts.useRandomSeed
            ? static_cast<unsigned int>(SDL_GetTicks())
            : static_cast<unsigned int>(std::max(opts.seed, 1));

        if (seed == 0)
            seed = 1337;

        std::vector<int> biomeIds;
        biomeIds.push_back(1); // Dungeon is mandatory in world generation.

        std::unordered_map<int, int> biomeWeights;
        biomeWeights[1] = 5; // Dungeon is always fixed at 5.
        biomeWeights[2] = std::clamp(opts.forestScore, 0, 5);
        biomeWeights[3] = std::clamp(opts.desertScore, 0, 5);
        biomeWeights[4] = std::clamp(opts.caveScore, 0, 5);

        auto addBiomeIdIfMissing = [&biomeIds](int biomeId)
        {
            if (biomeId <= 0)
                return;

            if (std::find(biomeIds.begin(), biomeIds.end(), biomeId) == biomeIds.end())
                biomeIds.push_back(biomeId);
        };

        for (const std::string& biomeName : opts.selectedBiomes)
            addBiomeIdIfMissing(BiomeIdFromName(biomeName));

        for (const auto& [biomeId, score] : biomeWeights)
        {
            if (score > 0)
                addBiomeIdIfMissing(biomeId);
        }

        LoadedGame loaded =
            loader.BuildProceduralWorldFromRegistry(biomeIds, roomCount, seed, 0, biomeWeights);

        AppendChestSpawnsAtChunkPlayerSpawns(loaded,
                                             opts.chestSpawnChancePercent,
                                             seed);

        return loaded;
    }
}
