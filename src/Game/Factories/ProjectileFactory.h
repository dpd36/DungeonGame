#pragma once

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "Game/System/EntityDataEntry.h"

#include <nlohmann/json.hpp>

namespace Game
{
    class EntityLoader;

    class ProjectileFactory
    {
    public:
        static void CreateInto(ECS::Entity e,
                               ECS::EntityRegistry& registry,
                               ECS::ComponentManager& components,
                               EntityLoader& loader,
                               const EntityDataEntry& def,
                               const nlohmann::json& templateJson,
                               int level,
                               float worldX,
                               float worldY,
                               float velocityX,
                               float velocityY);
    };
}