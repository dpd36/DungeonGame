#pragma once

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace Game
{
    namespace SkeletonBehaviorTree
    {
        bool Tick(ECS::Entity self,
                  ECS::Entity player,
                  ECS::EntityRegistry& registry,
                  ECS::ComponentManager& components,
                  float dt);
    }
}