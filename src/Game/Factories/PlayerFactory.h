#pragma once

#include "ECS/Entity.h"
#include <nlohmann/json.hpp>

namespace ECS
{
    class EntityRegistry;
    class ComponentManager;
}

namespace Game
{
    struct EntityDataEntry;
    class EntityLoader;

    /**
     * @brief Constructs Player-category entities.
     *
     * Responsibilities:
     *   • Use EntityLoader for JSON → ECS construction
     *   • Add Player-specific components (PlayerTag, Inventory, Stats, etc.)
     *   • Perform Player-specific initialization
     *
     * No file I/O. All data must come from SystemLoader.
     */
    class PlayerFactory
    {
    public:
        static ECS::Entity Create(ECS::EntityRegistry& registry,
                                  ECS::ComponentManager& components,
                                  Game::EntityLoader& loader,
                                  const EntityDataEntry& def,
                                  const nlohmann::json& json,
                                  int level);
    };
}
