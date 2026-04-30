#include "RoomTransitionSystem.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    RoomTransitionSystem::RoomTransitionSystem(Game::RoomGraph* roomGraph,
                                               Game::Tilemap* tilemap)
        : ECS::System(ECS::SystemPhase::Logic)
        , m_roomGraph(roomGraph)
        , m_tilemap(tilemap)
    {
    }

    void RoomTransitionSystem::SetCollisionOracle(const Game::TilemapCollision* collision)
    {
        m_collision = collision;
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

        Game::RoomGraphEdge edge{};
        if (!FindTransitionEdge(*activeNode, playerTileX, playerTileY, edge))
            return false;

        MovePlayerToEntrance(player, components, edge);
        return true;
    }

    bool RoomTransitionSystem::FindTransitionEdge(const Game::WorldNode& activeNode,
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

            if (playerTileX == exit.worldTileX &&
                playerTileY == exit.worldTileY)
            {
                outEdge = edge;
                return true;
            }
        }

        return false;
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