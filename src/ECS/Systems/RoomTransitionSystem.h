#pragma once

#include "ECS/System.h"
#include "ECS/Entity.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "Game/World/RoomGraph.h"
#include "Game/World/Tilemap.h"
#include "Game/World/WorldGrid.h"
#include "Game/World/ExpansionFrontier.h"
#include "Engine/Physics/TilemapCollision.h"

namespace Game
{
    class RoomTransitionSystem : public ECS::System
    {
    public:
        RoomTransitionSystem(Game::RoomGraph* roomGraph,
                             Game::Tilemap* tilemap,
                             Game::WorldGrid* worldGrid);

        void SetCollisionOracle(const Game::TilemapCollision* collision);
        void SetWorldNodeCap(int maxNodes);

        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float deltaTime) override;

    private:
        bool TryTransition(ECS::Entity player,
                           ECS::ComponentManager& components);

        bool FindTransitionEdge(const Game::WorldNode& activeNode,
                                int previousTileX,
                                int previousTileY,
                                int playerTileX,
                                int playerTileY,
                                Game::RoomGraphEdge& outEdge) const;

        bool TryExpandAtExit(const Game::WorldNode& activeNode,
                    int exitIndex,
                    Game::RoomGraphEdge& outEdge);

        bool TryProactiveExpansion(const Game::WorldNode& activeNode,
                       int playerTileX,
                       int playerTileY);

        bool TryFindCrossedExitIndex(const Game::WorldNode& activeNode,
                         int previousTileX,
                         int previousTileY,
                         int playerTileX,
                         int playerTileY,
                         int& outExitIndex) const;

        void MovePlayerToEntrance(ECS::Entity player,
                                  ECS::ComponentManager& components,
                                  const Game::RoomGraphEdge& edge);

        bool IsSpawnTileWalkable(int spawnTileX, int spawnTileY) const;

    private:
        Game::RoomGraph* m_roomGraph = nullptr;
        Game::Tilemap*   m_tilemap   = nullptr;
        Game::WorldGrid* m_worldGrid = nullptr;
        const Game::TilemapCollision* m_collision = nullptr;
        Game::ExpansionFrontier m_frontier;
        int m_maxWorldNodes = 200;

        int m_lastPlayerTileX = 0;
        int m_lastPlayerTileY = 0;
        bool m_hasLastPlayerTile = false;
    };
}