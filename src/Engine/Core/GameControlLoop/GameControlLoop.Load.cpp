/**
 * @file GameControlLoop.Load.cpp
 * @brief Load-path responsibilities for GameControlLoop.
 *
 * Responsibilities in this unit:
 * - Parse save JSON into runtime options and world state.
 * - Handle backward-compatible defaults for older save payloads.
 * - Reconstruct chunk/world graph/entity spawn payloads.
 *
 * Non-responsibilities:
 * - Save serialization and file deletion (handled in GameControlLoop.Save.cpp).
 */

#include "Engine/Core/GameControlLoop.h"

#include "Game/World/SpawnRequest.h"
#include "Game/System/SystemLoader/SystemLoader.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace
{
    constexpr int kMinWorldNodeCap = 50;
    constexpr int kMaxWorldNodeCap = 200;
}

namespace Game
{
    extern SystemLoader* g_SystemLoader;

    bool GameControlLoop::LoadSaveFile(const std::string& filename,
                                       LoadedGame& outLoaded,
                                       NewGameOptions& outOpts) const
    {
        if (!g_SystemLoader)
        {
            Log::Error("GameLoop", "Cannot load save: SystemLoader is not available");
            return false;
        }

        json root;
        if (!g_SystemLoader->LoadWorldSnapshot(filename, root))
            return false;

        NewGameOptions opts{};

        if (root.contains("newGameOptions") && root["newGameOptions"].is_object())
        {
            const json& ng = root["newGameOptions"];

            opts.difficulty = ng.value("difficulty", std::string("Normal"));
            opts.worldSize = ng.value("worldSize", std::string("Medium"));
            opts.playerClass = ng.value("playerClass", std::string("Knight"));
            opts.useRandomSeed = ng.value("useRandomSeed", false);
            opts.seed = ng.value("seed", 1337);
            opts.worldNodeCap = std::clamp(
                ng.value("worldNodeCap", 200),
                kMinWorldNodeCap,
                kMaxWorldNodeCap);
            opts.chestSpawnChancePercent = std::clamp(
                ng.value("chestSpawnChancePercent", 15),
                0,
                100);

            opts.dungeonScore = 5;
            opts.forestScore = 3;
            opts.desertScore = 3;
            opts.caveScore = 3;

            if (ng.contains("biomeScores") && ng["biomeScores"].is_object())
            {
                const json& bs = ng["biomeScores"];
                opts.forestScore = std::clamp(bs.value("forest", opts.forestScore), 0, 5);
                opts.desertScore = std::clamp(bs.value("desert", opts.desertScore), 0, 5);
                opts.caveScore = std::clamp(bs.value("cave", opts.caveScore), 0, 5);
            }

            if (ng.contains("selectedBiomes") && ng["selectedBiomes"].is_array())
            {
                for (const auto& biome : ng["selectedBiomes"])
                {
                    if (biome.is_string())
                        opts.selectedBiomes.push_back(biome.get<std::string>());
                }
            }
        }

        if (opts.selectedBiomes.empty())
            opts.selectedBiomes.push_back("Dungeon");

        opts.dungeonScore = 5;
        opts.forestScore = std::clamp(opts.forestScore, 0, 5);
        opts.desertScore = std::clamp(opts.desertScore, 0, 5);
        opts.caveScore = std::clamp(opts.caveScore, 0, 5);

        if (opts.selectedBiomes.size() == 1 && opts.selectedBiomes.front() == "Dungeon")
        {
            // Backward-compatible default for older saves that only stored selectedBiomes.
            opts.forestScore = std::max(opts.forestScore, 3);
            opts.desertScore = std::max(opts.desertScore, 3);
            opts.caveScore = std::max(opts.caveScore, 3);
        }

        if (opts.seed <= 0)
            opts.seed = 1337;

        opts.worldNodeCap = std::clamp(opts.worldNodeCap,
                                       kMinWorldNodeCap,
                                       kMaxWorldNodeCap);
        opts.chestSpawnChancePercent = std::clamp(opts.chestSpawnChancePercent,
                                                  0,
                                                  100);

        const std::string kind = root.value("kind", std::string("world_preset"));
        if (kind != "runtime_state" || !root.contains("world"))
        {
            outOpts = opts;
            outLoaded = BuildWorldFromOptions(opts);
            return true;
        }

        const json& world = root["world"];
        if (!world.contains("chunks") || !world["chunks"].is_array() || world["chunks"].empty())
        {
            Log::Error("GameLoop", "Save '%s' does not contain world chunks.", filename.c_str());
            return false;
        }

        std::vector<Tilemap> chunks;
        chunks.reserve(world["chunks"].size());

        for (const auto& jChunk : world["chunks"])
        {
            const int width = jChunk.value("width", 0);
            const int height = jChunk.value("height", 0);
            const int tileW = jChunk.value("tileWidth", 0);
            const int tileH = jChunk.value("tileHeight", 0);

            if (width <= 0 || height <= 0 || tileW <= 0 || tileH <= 0)
                continue;

            Tilemap chunk(width, height, tileW, tileH);
            chunk.worldX = jChunk.value("worldX", 0);
            chunk.worldY = jChunk.value("worldY", 0);
            chunk.tilesetId = jChunk.value("tilesetId", 0);

            if (jChunk.contains("layers") && jChunk["layers"].is_array())
            {
                for (const auto& jLayer : jChunk["layers"])
                {
                    chunk.AddLayer(jLayer.value("name", std::string("layer")));

                    auto& dst = chunk.GetLayer(chunk.GetLayerCount() - 1);
                    if (jLayer.contains("tiles") && jLayer["tiles"].is_array())
                    {
                        dst.tiles.clear();
                        dst.tiles.reserve(jLayer["tiles"].size());
                        for (const auto& tile : jLayer["tiles"])
                            dst.tiles.push_back(tile.get<int>());
                    }
                }
            }

            if (jChunk.contains("exits") && jChunk["exits"].is_array())
            {
                for (const auto& marker : jChunk["exits"])
                {
                    TransitionMarker t{};
                    t.type = marker.value("type", std::string(""));
                    t.x = marker.value("x", 0);
                    t.y = marker.value("y", 0);
                    chunk.exits.push_back(std::move(t));
                }
            }

            if (jChunk.contains("entrances") && jChunk["entrances"].is_array())
            {
                for (const auto& marker : jChunk["entrances"])
                {
                    TransitionMarker t{};
                    t.type = marker.value("type", std::string(""));
                    t.x = marker.value("x", 0);
                    t.y = marker.value("y", 0);
                    chunk.entrances.push_back(std::move(t));
                }
            }

            chunks.push_back(std::move(chunk));
        }

        if (chunks.empty())
        {
            Log::Error("GameLoop", "Save '%s' has no valid chunks.", filename.c_str());
            return false;
        }

        Tilemap rootTilemap = chunks.front();

        WorldGrid restoredGrid;
        restoredGrid.InitializePlaced();
        for (auto& chunk : chunks)
        {
            const int worldX = chunk.worldX;
            const int worldY = chunk.worldY;
            restoredGrid.AddPlacedChunk(std::move(chunk), worldX, worldY);
        }

        restoredGrid.globalBackdropId = world.value("globalBackdropId", 0);

        RoomGraph restoredGraph;
        if (world.contains("roomNodes") && world["roomNodes"].is_array())
        {
            for (const auto& jNode : world["roomNodes"])
            {
                WorldNode node{};
                node.nodeId = jNode.value("nodeId", 0);
                node.chunkId = jNode.value("chunkId", 0);
                node.biomeId = jNode.value("biomeId", 0);
                node.worldTileX = jNode.value("worldTileX", 0);
                node.worldTileY = jNode.value("worldTileY", 0);
                node.worldTileZ = jNode.value("worldTileZ", 0);
                node.widthTiles = jNode.value("widthTiles", 0);
                node.heightTiles = jNode.value("heightTiles", 0);

                auto loadConnectors = [](const json& arr, std::vector<WorldConnector>& out)
                {
                    if (!arr.is_array())
                        return;

                    for (const auto& c : arr)
                    {
                        WorldConnector wc{};
                        wc.id = c.value("id", std::string(""));
                        wc.direction = WorldDirectionFromString(
                            c.value("direction", std::string("none")));
                        wc.localTileX = c.value("localTileX", 0);
                        wc.localTileY = c.value("localTileY", 0);
                        wc.worldTileX = c.value("worldTileX", 0);
                        wc.worldTileY = c.value("worldTileY", 0);
                        out.push_back(std::move(wc));
                    }
                };

                if (jNode.contains("entrances"))
                    loadConnectors(jNode["entrances"], node.entrances);
                if (jNode.contains("exits"))
                    loadConnectors(jNode["exits"], node.exits);

                if (node.nodeId > 0)
                    restoredGraph.AddNode(node);
            }
        }

        if (world.contains("roomEdges") && world["roomEdges"].is_array())
        {
            for (const auto& jEdge : world["roomEdges"])
            {
                restoredGraph.AddConnection(
                    jEdge.value("fromNodeId", 0),
                    jEdge.value("toNodeId", 0),
                    WorldDirectionFromString(jEdge.value("direction", std::string("none"))),
                    jEdge.value("fromExitIndex", -1),
                    jEdge.value("toEntranceIndex", -1)
                );
            }
        }

        restoredGraph.SetActiveNode(world.value("activeNodeId", 1));

        LoadedGame restored(std::move(rootTilemap), std::move(restoredGrid));
        restored.roomGraph = std::move(restoredGraph);
        restored.globalBackdropId = world.value("globalBackdropId", 0);

        if (root.contains("entities") && root["entities"].is_array())
        {
            for (const auto& entity : root["entities"])
            {
                const int entityId = entity.value("entityId", 0);
                if (entityId <= 0)
                    continue;

                SpawnRequest req{};
                req.entityId = entityId;
                req.level = entityId % 100;
                req.source = SpawnSource::Direct;
                req.useWorldPosition = true;
                req.worldX = entity.value("worldX", 0.0f);
                req.worldY = entity.value("worldY", 0.0f);

                if (entity.contains("health") && entity["health"].is_object())
                {
                    req.overrideHealth = true;
                    req.healthCurrent = entity["health"].value("current", 1);
                    req.healthMax = entity["health"].value("max", 1);
                }

                if (entity.contains("inventory") && entity["inventory"].is_object())
                {
                    req.overrideInventory = true;
                    req.inventoryGold = entity["inventory"].value("gold", 0);
                    req.inventoryLesserHealingPotions = entity["inventory"].value("lesserHealingPotions", 0);
                    req.inventoryHealingPotions = entity["inventory"].value("healingPotions", 0);
                    req.inventoryGreaterHealingPotions = entity["inventory"].value("greaterHealingPotions", 0);
                }

                if (entity.contains("facing") && entity["facing"].is_string())
                {
                    req.overrideFacing = true;
                    req.facingDirection = entity["facing"].get<std::string>();
                }

                restored.pendingSpawns.push_back(std::move(req));
            }
        }

        outOpts = opts;
        outLoaded = std::move(restored);
        return true;
    }
}
