/**
 * @file GameControlLoop.Save.cpp
 * @brief Save-path responsibilities for GameControlLoop.
 *
 * Responsibilities in this unit:
 * - Enumerate available save files.
 * - Serialize runtime state + options to JSON.
 * - Delete existing save files.
 *
 * Non-responsibilities:
 * - Parsing save JSON (handled in GameControlLoop.Load.cpp).
 * - World generation (handled in GameControlLoop.WorldBuild.cpp).
 */

#include "Engine/Core/GameControlLoop.h"

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/InventoryComponent.h"

#include "Game/System/SystemLoader/SystemLoader.h"

#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <ctime>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace
{
    constexpr int kMinWorldNodeCap = 50;
    constexpr int kMaxWorldNodeCap = 200;

    // Maps runtime enemy type string back to persistent entity catalog ID.
    int ResolveMonsterEntityId(const Game::SystemLoader* loader,
                               const std::string& enemyType)
    {
        if (!loader || enemyType.empty())
            return 0;

        for (const auto& [id, entry] : loader->entityIndex.GetAll())
        {
            if (entry.category == "Monster" && entry.name == enemyType)
                return id;
        }

        return 0;
    }
}

namespace Game
{
    extern ECS::EntityRegistry   g_EntityRegistry;
    extern ECS::ComponentManager g_ComponentManager;
    extern SystemLoader*         g_SystemLoader;

    std::vector<std::string> GameControlLoop::ListSaveFiles() const
    {
        if (!g_SystemLoader)
            return {};

        return g_SystemLoader->ListSaveFiles();
    }

    bool GameControlLoop::SaveOptionsSnapshot(const std::string& filename,
                                              const NewGameOptions& opts) const
    {
        if (filename.empty())
            return false;

        if (!g_SystemLoader)
        {
            Log::Error("GameLoop", "Cannot save: SystemLoader is not available");
            return false;
        }

        const std::time_t now = std::time(nullptr);
        std::tm nowTm{};
#if defined(_WIN32)
        gmtime_s(&nowTm, &now);
#else
        gmtime_r(&now, &nowTm);
#endif
        char timeBuf[64] = {};
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%dT%H:%M:%SZ", &nowTm);

        json root;
        root["version"] = 2;
        root["kind"] = "runtime_state";
        root["savedAt"] = timeBuf;

        root["newGameOptions"] = {
            { "selectedBiomes", opts.selectedBiomes },
            { "biomeScores", {
                { "dungeon", 5 },
                { "forest", std::clamp(opts.forestScore, 0, 5) },
                { "desert", std::clamp(opts.desertScore, 0, 5) },
                { "cave", std::clamp(opts.caveScore, 0, 5) }
            } },
            { "difficulty", opts.difficulty },
            { "worldSize", opts.worldSize },
            { "playerClass", opts.playerClass },
            { "useRandomSeed", opts.useRandomSeed },
            { "seed", opts.seed },
            { "worldNodeCap", std::clamp(opts.worldNodeCap,
                                           kMinWorldNodeCap,
                                           kMaxWorldNodeCap) },
            { "chestSpawnChancePercent", std::clamp(opts.chestSpawnChancePercent, 0, 100) }
        };

        json world;
        world["globalBackdropId"] = worldGrid.globalBackdropId;
        world["activeNodeId"] = roomGraph.GetActiveNodeId();

        world["chunks"] = json::array();
        const auto chunks = worldGrid.ExportChunks();
        for (const auto& chunk : chunks)
        {
            json jChunk;
            jChunk["worldX"] = chunk.worldX;
            jChunk["worldY"] = chunk.worldY;
            jChunk["width"] = chunk.GetWidth();
            jChunk["height"] = chunk.GetHeight();
            jChunk["tileWidth"] = chunk.GetTileWidth();
            jChunk["tileHeight"] = chunk.GetTileHeight();
            jChunk["tilesetId"] = chunk.tilesetId;

            jChunk["layers"] = json::array();
            for (std::size_t i = 0; i < chunk.GetLayerCount(); ++i)
            {
                const auto& layer = chunk.GetLayer(i);
                jChunk["layers"].push_back({
                    { "name", layer.name },
                    { "tiles", layer.tiles }
                });
            }

            jChunk["exits"] = json::array();
            for (const auto& marker : chunk.exits)
            {
                jChunk["exits"].push_back({
                    { "type", marker.type },
                    { "x", marker.x },
                    { "y", marker.y }
                });
            }

            jChunk["entrances"] = json::array();
            for (const auto& marker : chunk.entrances)
            {
                jChunk["entrances"].push_back({
                    { "type", marker.type },
                    { "x", marker.x },
                    { "y", marker.y }
                });
            }

            world["chunks"].push_back(std::move(jChunk));
        }

        world["roomNodes"] = json::array();
        for (const auto& node : roomGraph.GetNodes())
        {
            json jNode;
            jNode["nodeId"] = node.nodeId;
            jNode["chunkId"] = node.chunkId;
            jNode["biomeId"] = node.biomeId;
            jNode["worldTileX"] = node.worldTileX;
            jNode["worldTileY"] = node.worldTileY;
            jNode["worldTileZ"] = node.worldTileZ;
            jNode["widthTiles"] = node.widthTiles;
            jNode["heightTiles"] = node.heightTiles;

            jNode["entrances"] = json::array();
            for (const auto& c : node.entrances)
            {
                jNode["entrances"].push_back({
                    { "id", c.id },
                    { "direction", WorldDirectionToString(c.direction) },
                    { "localTileX", c.localTileX },
                    { "localTileY", c.localTileY },
                    { "worldTileX", c.worldTileX },
                    { "worldTileY", c.worldTileY }
                });
            }

            jNode["exits"] = json::array();
            for (const auto& c : node.exits)
            {
                jNode["exits"].push_back({
                    { "id", c.id },
                    { "direction", WorldDirectionToString(c.direction) },
                    { "localTileX", c.localTileX },
                    { "localTileY", c.localTileY },
                    { "worldTileX", c.worldTileX },
                    { "worldTileY", c.worldTileY }
                });
            }

            world["roomNodes"].push_back(std::move(jNode));
        }

        world["roomEdges"] = json::array();
        for (const auto& edge : roomGraph.GetEdges())
        {
            world["roomEdges"].push_back({
                { "fromNodeId", edge.fromNodeId },
                { "toNodeId", edge.toNodeId },
                { "direction", WorldDirectionToString(edge.direction) },
                { "fromExitIndex", edge.fromExitIndex },
                { "toEntranceIndex", edge.toEntranceIndex }
            });
        }

        root["world"] = std::move(world);

        root["entities"] = json::array();
        for (const auto id : g_EntityRegistry.GetActiveIDs())
        {
            ECS::Entity e{id};
            if (!g_EntityRegistry.IsAlive(e))
                continue;

            if (!g_ComponentManager.Has<ECS::TransformComponent>(e))
                continue;

            int savedEntityId = 0;
            bool isPlayer = false;
            std::string enemyType;

            if (g_ComponentManager.Has<ECS::PlayerTag>(e))
            {
                savedEntityId = 1001000;
                isPlayer = true;
            }
            else if (g_ComponentManager.Has<ECS::EnemyTag>(e))
            {
                const auto& enemy = g_ComponentManager.Get<ECS::EnemyTag>(e);
                enemyType = enemy.baseType;
                savedEntityId = ResolveMonsterEntityId(g_SystemLoader, enemy.baseType);
            }

            if (savedEntityId <= 0)
                continue;

            const auto& tr = g_ComponentManager.Get<ECS::TransformComponent>(e);

            json entity;
            entity["entityId"] = savedEntityId;
            entity["isPlayer"] = isPlayer;
            entity["enemyType"] = enemyType;
            entity["worldX"] = tr.x;
            entity["worldY"] = tr.y;

            if (g_ComponentManager.Has<ECS::HealthComponent>(e))
            {
                const auto& hp = g_ComponentManager.Get<ECS::HealthComponent>(e);
                entity["health"] = {
                    { "current", hp.current },
                    { "max", hp.maxHP },
                    { "alive", hp.alive }
                };
            }

            if (g_ComponentManager.Has<ECS::InventoryComponent>(e))
            {
                const auto& inv = g_ComponentManager.Get<ECS::InventoryComponent>(e);
                entity["inventory"] = {
                    { "gold", inv.gold },
                    { "lesserHealingPotions", inv.lesserHealingPotions },
                    { "healingPotions", inv.healingPotions },
                    { "greaterHealingPotions", inv.greaterHealingPotions }
                };
            }

            if (g_ComponentManager.Has<ECS::FacingComponent>(e))
            {
                const auto& facing = g_ComponentManager.Get<ECS::FacingComponent>(e);
                entity["facing"] = Game::Direction::ToString(facing.dir);
            }

            root["entities"].push_back(std::move(entity));
        }

        return g_SystemLoader->SaveWorldSnapshot(filename, root);
    }

    bool GameControlLoop::DeleteSaveFile(const std::string& filename) const
    {
        if (!g_SystemLoader)
            return false;

        return g_SystemLoader->DeleteSaveFile(filename);
    }
}
