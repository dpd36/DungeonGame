#include "ProjectileFactory.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/SpriteComponent.h"

#include "Game/World/EntityLoader.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    void ProjectileFactory::CreateInto(ECS::Entity e,
                                       ECS::EntityRegistry& registry,
                                       ECS::ComponentManager& components,
                                       EntityLoader& loader,
                                       const EntityDataEntry& def,
                                       const nlohmann::json& templateJson,
                                       int level,
                                       float worldX,
                                       float worldY,
                                       float velocityX,
                                       float velocityY)
    {
        using namespace ECS;
        (void)registry;
        (void)level;

        loader.SetCurrentEntityDef(def);
        loader.LoadInto(e, templateJson);

        if (!components.Has<TransformComponent>(e))
        {
            TransformComponent tr{};
            tr.x = worldX;
            tr.y = worldY;
            components.Add<TransformComponent>(e, tr);
        }
        else
        {
            auto& tr = components.Get<TransformComponent>(e);
            tr.x = worldX;
            tr.y = worldY;
        }

        if (!components.Has<PhysicsComponent>(e))
        {
            PhysicsComponent phys{};
            phys.vx = velocityX;
            phys.vy = velocityY;
            phys.gravityEnabled = false;
            components.Add<PhysicsComponent>(e, phys);
        }
        else
        {
            auto& phys = components.Get<PhysicsComponent>(e);
            phys.vx = velocityX;
            phys.vy = velocityY;
            phys.gravityEnabled = false;
        }

        if (components.Has<CollisionComponent>(e))
        {
            auto& col = components.Get<CollisionComponent>(e);
            col.isSolid = false;
            col.isTrigger = true;
            col.knockbackEnabled = false;
            col.knockbackStrength = 0.0f;
        }

        Log::Info("ProjectileFactory",
                  "Configured Projectile entity %d (%s)",
                  def.id, def.name.c_str());
    }
}