#pragma once

#include "ECS/System.h"
#include "ECS/Entity.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "Game/World/RoomGraph.h"
#include "Game/World/Tilemap.h"

namespace Game
{
    class RoomTransitionSystem : public ECS::System
    {
    public:
        RoomTransitionSystem(Game::RoomGraph* roomGraph,
                             Game::Tilemap* tilemap);

        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float deltaTime) override;

    private:
        bool TryTransition(ECS::Entity player,
                           ECS::ComponentManager& components);

        bool FindTransitionEdge(const Game::WorldNode& activeNode,
                                int playerTileX,
                                int playerTileY,
                                Game::RoomGraphEdge& outEdge) const;

        void MovePlayerToEntrance(ECS::Entity player,
                                  ECS::ComponentManager& components,
                                  const Game::RoomGraphEdge& edge);

    private:
        Game::RoomGraph* m_roomGraph = nullptr;
        Game::Tilemap*   m_tilemap   = nullptr;
    };
}