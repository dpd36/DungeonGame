#include "RoomTransitionSystem.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"

#include "Engine/Core/Logging/Log.h"
#include "Engine/Resources/TilesetRegistry.h"
#include "Game/World/ChunkRegistry.h"

#include <algorithm>
#include <limits>
#include <random>
#include <unordered_set>

namespace Game
{
    namespace
    {
        constexpr int kZLayerStrideTiles = 200;
        constexpr int kMinWorldNodesCap = 50;
        constexpr int kMaxWorldNodesCap = 200;
        constexpr int kProactiveExpandDistanceTiles = 3;
        constexpr int kProactiveExpandPerTickBudget = 10;
        constexpr int kProactiveFrontierBatchSize = 10;
        constexpr int kProactiveMaxFrontierHops = 3;

        bool IsRuntimeChunkId(int chunkId)
        {
            return chunkId >= 900000;
        }

        WorldDirection RequiredEntranceDirection(WorldDirection exitDirection)
        {
            switch (exitDirection)
            {
                case WorldDirection::Left:     return WorldDirection::Right;
                case WorldDirection::Right:    return WorldDirection::Left;
                case WorldDirection::Up:       return WorldDirection::Down;
                case WorldDirection::Down:     return WorldDirection::Up;
                case WorldDirection::Backwall: return WorldDirection::Backwall;
                default:                       return WorldDirection::None;
            }
        }

        bool BoundsOverlap(int ax, int ay, int aw, int ah,
                           int bx, int by, int bw, int bh)
        {
            return ax < bx + bw &&
                   ax + aw > bx &&
                   ay < by + bh &&
                   ay + ah > by;
        }
    }

    RoomTransitionSystem::RoomTransitionSystem(Game::RoomGraph* roomGraph,
                                               Game::Tilemap* tilemap,
                                               Game::WorldGrid* worldGrid)
        : ECS::System(ECS::SystemPhase::Logic)
        , m_roomGraph(roomGraph)
        , m_tilemap(tilemap)
        , m_worldGrid(worldGrid)
    {
    }

    void RoomTransitionSystem::SetCollisionOracle(const Game::TilemapCollision* collision)
    {
        m_collision = collision;
    }

    void RoomTransitionSystem::SetWorldNodeCap(int maxNodes)
    {
        m_maxWorldNodes = std::clamp(maxNodes, kMinWorldNodesCap, kMaxWorldNodesCap);

        Log::Info("RoomTransitionSystem",
                  "Configured world node cap: %d (allowed range %d-%d).",
                  m_maxWorldNodes,
                  kMinWorldNodesCap,
                  kMaxWorldNodesCap);
    }

    void RoomTransitionSystem::Update(ECS::EntityRegistry& registry,
                                      ECS::ComponentManager& components,
                                      float /*deltaTime*/)
    {
        if (!m_roomGraph || m_roomGraph->IsEmpty())
            return;

        if (!m_tilemap ||
            m_tilemap->GetTileWidth() <= 0 ||
            m_tilemap->GetTileHeight() <= 0)
        {
            return;
        }

        for (auto id : registry.GetActiveIDs())
        {
            ECS::Entity e{id};

            if (!registry.IsAlive(e))
                continue;

            if (!components.Has<ECS::PlayerTag>(e))
                continue;

            const auto& tag = components.Get<ECS::PlayerTag>(e);
            if (!tag.isLocal)
                continue;

            TryTransition(e, components);
            return;
        }
    }

    bool RoomTransitionSystem::TryTransition(ECS::Entity player,
                                             ECS::ComponentManager& components)
    {
        if (!components.Has<ECS::TransformComponent>(player))
            return false;

        const auto& transform = components.Get<ECS::TransformComponent>(player);

        const int tileW = m_tilemap->GetTileWidth();
        const int tileH = m_tilemap->GetTileHeight();

        const int playerTileX = static_cast<int>(transform.x) / tileW;
        const int playerTileY = static_cast<int>(transform.y) / tileH;

        if (!m_hasLastPlayerTile)
        {
            m_lastPlayerTileX = playerTileX;
            m_lastPlayerTileY = playerTileY;
            m_hasLastPlayerTile = true;
            return false;
        }
        
        // Keep RoomGraph active node aligned with the room the player is actually in.
        // This fixes cases where the graph defaults to node 1 but the player spawns
        // in a different room.
        if (const Game::WorldNode* containingNode =
                m_roomGraph->FindNodeContainingTile(playerTileX, playerTileY))
        {
            if (containingNode->nodeId != m_roomGraph->GetActiveNodeId())
            {
                m_roomGraph->SetActiveNode(containingNode->nodeId);
            }
        }
        
        const Game::WorldNode* activeNode = m_roomGraph->GetActiveNode();
        if (!activeNode)
            return false;

        TryProactiveExpansion(*activeNode, playerTileX, playerTileY);

        Game::RoomGraphEdge edge{};
        if (!FindTransitionEdge(*activeNode,
                                m_lastPlayerTileX,
                                m_lastPlayerTileY,
                                playerTileX,
                                playerTileY,
                                edge))
        {
            int exitIndex = -1;
            if (TryFindCrossedExitIndex(*activeNode,
                                        m_lastPlayerTileX,
                                        m_lastPlayerTileY,
                                        playerTileX,
                                        playerTileY,
                                        exitIndex))
            {
                TryExpandAtExit(*activeNode, exitIndex, edge);
            }

            if (edge.toNodeId == 0)
            {
            m_lastPlayerTileX = playerTileX;
            m_lastPlayerTileY = playerTileY;
                return false;
            }
        }

        MovePlayerToEntrance(player, components, edge);

        const auto& updatedTransform = components.Get<ECS::TransformComponent>(player);
        m_lastPlayerTileX = static_cast<int>(updatedTransform.x) / tileW;
        m_lastPlayerTileY = static_cast<int>(updatedTransform.y) / tileH;
        
        return true;
    }

    bool RoomTransitionSystem::FindTransitionEdge(const Game::WorldNode& activeNode,
                                                    int previousTileX,
                                                    int previousTileY,
                                                    int playerTileX,
                                                    int playerTileY,
                                                    Game::RoomGraphEdge& outEdge) const
    {
        const auto edges = m_roomGraph->GetConnectionsFrom(activeNode.nodeId);

        for (const auto& edge : edges)
        {
            if (edge.fromExitIndex < 0 ||
                edge.fromExitIndex >= static_cast<int>(activeNode.exits.size()))
            {
                continue;
            }

            const auto& exit = activeNode.exits[edge.fromExitIndex];

            bool crossedIntoExit = false;

            switch (exit.direction)
            {
                case Game::WorldDirection::Left:
                    crossedIntoExit =
                        previousTileX > exit.worldTileX &&
                        playerTileX <= exit.worldTileX &&
                        playerTileY == exit.worldTileY;
                    break;
            
                case Game::WorldDirection::Right:
                    crossedIntoExit =
                        previousTileX < exit.worldTileX &&
                        playerTileX >= exit.worldTileX &&
                        playerTileY == exit.worldTileY;
                    break;
            
                case Game::WorldDirection::Up:
                    crossedIntoExit =
                        previousTileY > exit.worldTileY &&
                        playerTileY <= exit.worldTileY &&
                        playerTileX == exit.worldTileX;
                    break;
            
                case Game::WorldDirection::Down:
                    crossedIntoExit =
                        previousTileY < exit.worldTileY &&
                        playerTileY >= exit.worldTileY &&
                        playerTileX == exit.worldTileX;
                    break;

                case Game::WorldDirection::Backwall:
                    crossedIntoExit =
                        (previousTileX != playerTileX ||
                         previousTileY != playerTileY) &&
                        playerTileX == exit.worldTileX &&
                        playerTileY == exit.worldTileY;
                    break;
            
                default:
                    break;
            }
            
            if (crossedIntoExit)
            {
                outEdge = edge;
                return true;
            }
        }

        return false;
    }

    bool RoomTransitionSystem::TryFindCrossedExitIndex(const Game::WorldNode& activeNode,
                                                        int previousTileX,
                                                        int previousTileY,
                                                        int playerTileX,
                                                        int playerTileY,
                                                        int& outExitIndex) const
    {
        outExitIndex = -1;

        for (int i = 0; i < static_cast<int>(activeNode.exits.size()); ++i)
        {
            const auto& exit = activeNode.exits[i];

            bool crossedIntoExit = false;

            switch (exit.direction)
            {
                case Game::WorldDirection::Left:
                    crossedIntoExit =
                        previousTileX > exit.worldTileX &&
                        playerTileX <= exit.worldTileX &&
                        playerTileY == exit.worldTileY;
                    break;

                case Game::WorldDirection::Right:
                    crossedIntoExit =
                        previousTileX < exit.worldTileX &&
                        playerTileX >= exit.worldTileX &&
                        playerTileY == exit.worldTileY;
                    break;

                case Game::WorldDirection::Up:
                    crossedIntoExit =
                        previousTileY > exit.worldTileY &&
                        playerTileY <= exit.worldTileY &&
                        playerTileX == exit.worldTileX;
                    break;

                case Game::WorldDirection::Down:
                    crossedIntoExit =
                        previousTileY < exit.worldTileY &&
                        playerTileY >= exit.worldTileY &&
                        playerTileX == exit.worldTileX;
                    break;

                case Game::WorldDirection::Backwall:
                    crossedIntoExit =
                        playerTileX == exit.worldTileX &&
                        playerTileY == exit.worldTileY &&
                        (previousTileX != playerTileX || previousTileY != playerTileY);
                    break;

                default:
                    break;
            }

            if (!crossedIntoExit)
                continue;

            const auto edges = m_roomGraph->GetConnectionsFrom(activeNode.nodeId);
            bool alreadyResolved = false;
            for (const auto& edge : edges)
            {
                if (edge.fromExitIndex == i)
                {
                    alreadyResolved = true;
                    break;
                }
            }

            if (alreadyResolved)
                continue;

            outExitIndex = i;
            return true;
        }

        return false;
    }

    bool RoomTransitionSystem::TryExpandAtExit(const Game::WorldNode& activeNode,
                                               int exitIndex,
                                               Game::RoomGraphEdge& outEdge)
    {
        if (!m_worldGrid || !m_tilemap)
            return false;

        if (exitIndex < 0 || exitIndex >= static_cast<int>(activeNode.exits.size()))
            return false;

        const auto& sourceExit = activeNode.exits[exitIndex];
        const WorldDirection requiredEntranceDir = RequiredEntranceDirection(sourceExit.direction);
        if (requiredEntranceDir == WorldDirection::None)
            return false;

        const int tileW = m_tilemap->GetTileWidth();
        const int tileH = m_tilemap->GetTileHeight();
        if (tileW <= 0 || tileH <= 0)
            return false;

        const auto& nodes = m_roomGraph->GetNodes();
        const int currentNodeCount = static_cast<int>(nodes.size());

        if (currentNodeCount >= m_maxWorldNodes)
        {
            Log::Warning("RoomTransitionSystem",
                         "World expansion blocked at cap (%d nodes).",
                         m_maxWorldNodes);
            return false;
        }

        const bool capMode = (currentNodeCount >= (m_maxWorldNodes - 1));

        std::unordered_set<int> allowedBiomes;
        for (const auto& n : nodes)
        {
            if (n.biomeId > 0)
                allowedBiomes.insert(n.biomeId);
        }

        if (allowedBiomes.empty())
            allowedBiomes.insert(1);
        allowedBiomes.insert(1);

        std::vector<const ChunkTemplate*> candidates;
        std::vector<const ChunkTemplate*> fallbackCapCandidates;
        for (const ChunkTemplate* chunk : ChunkRegistry::GetAll())
        {
            if (!chunk)
                continue;

            if (!IsRuntimeChunkId(chunk->id))
                continue;

            if (allowedBiomes.find(chunk->biomeId) == allowedBiomes.end())
                continue;

            if (!TilesetRegistry::Has(chunk->tilesetId))
                continue;

            const bool hasRequiredEntrance =
                std::any_of(chunk->entrances.begin(),
                            chunk->entrances.end(),
                            [requiredEntranceDir](const TransitionMarker& m)
                            {
                                return WorldDirectionFromString(m.type) == requiredEntranceDir;
                            });

            if (!hasRequiredEntrance)
                continue;

            fallbackCapCandidates.push_back(chunk);

            if (capMode)
            {
                const bool taggedDeadEnd =
                    std::find(chunk->tags.begin(), chunk->tags.end(), "deadend") !=
                    chunk->tags.end();

                const bool singleForwardExit = chunk->exits.size() <= 1;

                if (!taggedDeadEnd && !singleForwardExit)
                    continue;
            }

            candidates.push_back(chunk);
        }

        if (capMode && candidates.empty())
        {
            candidates = fallbackCapCandidates;
        }

        if (candidates.empty())
            return false;

        std::mt19937 rng(std::random_device{}());
        std::shuffle(candidates.begin(), candidates.end(), rng);

        for (const ChunkTemplate* candidate : candidates)
        {
            const Tileset& t = TilesetRegistry::GetMetadata(candidate->tilesetId);
            if (!t.IsValid())
                continue;

            for (int entranceIndex = 0;
                 entranceIndex < static_cast<int>(candidate->entrances.size());
                 ++entranceIndex)
            {
                const auto& entrance = candidate->entrances[entranceIndex];
                if (WorldDirectionFromString(entrance.type) != requiredEntranceDir)
                    continue;

                int worldTileX = 0;
                int worldTileY = 0;
                int worldTileZ = activeNode.worldTileZ;

                switch (sourceExit.direction)
                {
                    case WorldDirection::Right:
                        worldTileX = activeNode.worldTileX + activeNode.widthTiles;
                        worldTileY = sourceExit.worldTileY - entrance.y;
                        break;

                    case WorldDirection::Left:
                        worldTileX = activeNode.worldTileX - candidate->width;
                        worldTileY = sourceExit.worldTileY - entrance.y;
                        break;

                    case WorldDirection::Down:
                        worldTileX = sourceExit.worldTileX - entrance.x;
                        worldTileY = activeNode.worldTileY + activeNode.heightTiles;
                        break;

                    case WorldDirection::Up:
                        worldTileX = sourceExit.worldTileX - entrance.x;
                        worldTileY = activeNode.worldTileY - candidate->height;
                        break;

                    case WorldDirection::Backwall:
                        worldTileX = sourceExit.worldTileX - entrance.x;
                        worldTileY = sourceExit.worldTileY - entrance.y + kZLayerStrideTiles;
                        worldTileZ = activeNode.worldTileZ + 1;
                        break;

                    default:
                        continue;
                }

                bool overlaps = false;
                for (const auto& existing : nodes)
                {
                    if (existing.worldTileZ != worldTileZ)
                        continue;

                    if (BoundsOverlap(worldTileX,
                                      worldTileY,
                                      candidate->width,
                                      candidate->height,
                                      existing.worldTileX,
                                      existing.worldTileY,
                                      existing.widthTiles,
                                      existing.heightTiles))
                    {
                        overlaps = true;
                        break;
                    }
                }

                if (overlaps)
                    continue;

                int nextNodeId = 1;
                for (const auto& n : nodes)
                    nextNodeId = std::max(nextNodeId, n.nodeId + 1);

                WorldNode node = WorldNode::FromChunkTemplate(
                    nextNodeId,
                    *candidate,
                    worldTileX,
                    worldTileY,
                    worldTileZ
                );

                if (capMode)
                {
                    // End-cap behavior: this final room accepts entry but cannot branch further.
                    node.exits.clear();
                }

                if (!m_roomGraph->AddNode(node))
                    continue;

                const int toEntranceIndex = entranceIndex;

                if (!m_roomGraph->AddConnection(activeNode.nodeId,
                                                node.nodeId,
                                                sourceExit.direction,
                                                exitIndex,
                                                toEntranceIndex))
                {
                    return false;
                }

                int reverseExitIndex = -1;
                for (int i = 0; i < static_cast<int>(node.exits.size()); ++i)
                {
                    if (node.exits[i].direction == requiredEntranceDir)
                    {
                        reverseExitIndex = i;
                        break;
                    }
                }

                int reverseEntranceIndex = -1;
                for (int i = 0; i < static_cast<int>(activeNode.entrances.size()); ++i)
                {
                    if (activeNode.entrances[i].direction == sourceExit.direction)
                    {
                        reverseEntranceIndex = i;
                        break;
                    }
                }

                if (reverseExitIndex >= 0 && reverseEntranceIndex >= 0)
                {
                    m_roomGraph->AddConnection(node.nodeId,
                                               activeNode.nodeId,
                                               requiredEntranceDir,
                                               reverseExitIndex,
                                               reverseEntranceIndex);
                }

                Tilemap map = candidate->BuildTilemap(t.tileWidth, t.tileHeight);
                map.tilesetId = candidate->tilesetId;

                if (capMode)
                {
                    map.exits.clear();
                }

                m_worldGrid->AddPlacedChunk(std::move(map),
                                            worldTileX * tileW,
                                            worldTileY * tileH);

                const auto resolvedEdges = m_roomGraph->GetConnectionsFrom(activeNode.nodeId);
                for (const auto& edge : resolvedEdges)
                {
                    if (edge.fromExitIndex == exitIndex)
                    {
                        outEdge = edge;
                        Log::Info("RoomTransitionSystem",
                                  "Expanded world at node %d exit %d to node %d using chunk %d%s",
                                  activeNode.nodeId,
                                  exitIndex,
                                  edge.toNodeId,
                                  candidate->id,
                                  capMode ? " [END-CAP]" : ".");
                        return true;
                    }
                }

                return false;
            }
        }

        return false;
    }

    bool RoomTransitionSystem::TryProactiveExpansion(const Game::WorldNode& activeNode,
                                                     int playerTileX,
                                                     int playerTileY)
    {
        if (static_cast<int>(m_roomGraph->GetNodes().size()) >= m_maxWorldNodes)
            return false;

        m_frontier.Rebuild(*m_roomGraph, activeNode.nodeId);

        if (m_frontier.IsEmpty())
            return false;

        if (m_frontier.NearestHops() > kProactiveMaxFrontierHops)
            return false;

        const auto batch = m_frontier.PopBatch(kProactiveFrontierBatchSize);
        int expansionsThisTick = 0;

        for (const auto& entry : batch)
        {
            if (entry.hopsFromActive > kProactiveMaxFrontierHops)
                continue;

            const Game::WorldNode* node = m_roomGraph->GetNode(entry.nodeId);
            if (!node)
                continue;

            if (entry.exitIndex < 0 ||
                entry.exitIndex >= static_cast<int>(node->exits.size()))
            {
                continue;
            }

            const auto& exit = node->exits[entry.exitIndex];

            // For the active room, require spatial proximity to avoid over-expanding.
            int distanceToExit = -1;
            if (entry.hopsFromActive == 0)
            {
                distanceToExit =
                    std::abs(playerTileX - exit.worldTileX) +
                    std::abs(playerTileY - exit.worldTileY);

                if (distanceToExit > kProactiveExpandDistanceTiles)
                    continue;
            }

            Game::RoomGraphEdge createdEdge{};
            if (TryExpandAtExit(*node, entry.exitIndex, createdEdge))
            {
                Log::Info("RoomTransitionSystem",
                          "Proactively expanded exit %d on node %d (hops=%d, tileDistance=%d).",
                          entry.exitIndex,
                          node->nodeId,
                          entry.hopsFromActive,
                          distanceToExit);

                ++expansionsThisTick;
                if (expansionsThisTick >= kProactiveExpandPerTickBudget)
                    return true;
            }
        }

        return expansionsThisTick > 0;
    }

    bool RoomTransitionSystem::IsSpawnTileWalkable(int spawnTileX,
                                                   int spawnTileY) const
    {
        if (!m_collision || !m_tilemap)
            return true;

        const int tileW = m_tilemap->GetTileWidth();
        const int tileH = m_tilemap->GetTileHeight();

        if (tileW <= 0 || tileH <= 0)
            return false;

        const int centerX = spawnTileX * tileW + tileW / 2;
        const int centerY = spawnTileY * tileH + tileH / 2;

        const int floorX = centerX;
        const int floorY = (spawnTileY + 1) * tileH + tileH / 2;

        const bool spawnBlocked =
        m_collision->IsSolidAtWorld(1, centerX, centerY);

        const bool hasFloorBelow =
        m_collision->IsSolidAtWorld(1, floorX, floorY);

        return !spawnBlocked && hasFloorBelow;
    }

    void RoomTransitionSystem::MovePlayerToEntrance(ECS::Entity player,
                                                    ECS::ComponentManager& components,
                                                    const Game::RoomGraphEdge& edge)
    {
        Game::WorldNode* targetNode = m_roomGraph->GetNode(edge.toNodeId);
        if (!targetNode)
            return;

        if (edge.toEntranceIndex < 0 ||
            edge.toEntranceIndex >= static_cast<int>(targetNode->entrances.size()))
        {
            Log::Error("RoomTransitionSystem",
                       "Invalid toEntranceIndex %d for nodeId %d.",
                       edge.toEntranceIndex,
                       edge.toNodeId);
            return;
        }

        const auto& entrance = targetNode->entrances[edge.toEntranceIndex];

        auto& transform = components.Get<ECS::TransformComponent>(player);

        const int tileW = m_tilemap->GetTileWidth();
        const int tileH = m_tilemap->GetTileHeight();

        int spawnTileX = entrance.worldTileX;
        int spawnTileY = entrance.worldTileY;
        
        // Move the player one tile inside the target room.
        // Entrance direction describes the side of the target room.
        switch (entrance.direction)
        {
            case Game::WorldDirection::Left:
                spawnTileX += 1;
                break;
        
            case Game::WorldDirection::Right:
                spawnTileX -= 1;
                break;
        
            case Game::WorldDirection::Up:
                spawnTileY += 1;
                break;
        
            case Game::WorldDirection::Down:
                spawnTileY -= 1;
                break;

            case Game::WorldDirection::Backwall:
                // Backwall connector lands exactly at the authored marker.
                break;
        
            default:
                break;
        }

        if (!IsSpawnTileWalkable(spawnTileX, spawnTileY))
        {
            Log::Error("RoomTransitionSystem",
                    "Rejected transition from room %d to room %d: spawn tile (%d, %d) is not walkable.",
                    edge.fromNodeId,
                    edge.toNodeId,
                    spawnTileX,
                    spawnTileY);
            return;
        }
        
        transform.x = static_cast<float>(spawnTileX * tileW + tileW / 2);
        transform.y = static_cast<float>(spawnTileY * tileH + tileH / 2);

        if (components.Has<ECS::PhysicsComponent>(player))
        {
            auto& physics = components.Get<ECS::PhysicsComponent>(player);
            physics.vx = 0.0f;
            physics.vy = 0.0f;
            physics.ax = 0.0f;
            physics.ay = 0.0f;
        }

        m_roomGraph->SetActiveNode(targetNode->nodeId);

        Log::Info("RoomTransitionSystem",
            "Transitioned player from room %d to room %d at entrance tile (%d, %d), spawn tile (%d, %d).",
            edge.fromNodeId,
            edge.toNodeId,
            entrance.worldTileX,
            entrance.worldTileY,
            spawnTileX,
            spawnTileY);
    }
}