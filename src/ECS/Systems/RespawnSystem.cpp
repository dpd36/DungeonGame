#include "ECS/Systems/RespawnSystem.h"

#include "ECS/ComponentManager.h"
#include "ECS/EntityRegistry.h"

#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/RespawnAnchorComponent.h"
#include "ECS/Components/TransformComponent.h"

namespace ECS
{
    void RespawnSystem::RequestRespawn()
    {
        m_pendingRespawn = true;
    }

    void RespawnSystem::Update(EntityRegistry& registry,
                               ComponentManager& components,
                               float /*dt*/)
    {
        if (!m_pendingRespawn)
            return;

        Entity player{};
        for (auto id : registry.GetActiveIDs())
        {
            Entity e{id};
            if (!registry.IsAlive(e))
                continue;

            if (components.Has<PlayerTag>(e))
            {
                player = e;
                break;
            }
        }

        if (!player.IsValid())
        {
            m_pendingRespawn = false;
            return;
        }

        RespawnAnchorComponent* anchor = nullptr;
        for (auto id : registry.GetActiveIDs())
        {
            Entity e{id};
            if (!registry.IsAlive(e))
                continue;

            if (components.Has<RespawnAnchorComponent>(e))
            {
                anchor = &components.Get<RespawnAnchorComponent>(e);
                break;
            }
        }

        if (!anchor)
        {
            m_pendingRespawn = false;
            return;
        }

        if (components.Has<HealthComponent>(player))
        {
            auto& health = components.Get<HealthComponent>(player);
            health.current = health.maxHP;
            health.alive = true;
            health.justDied = false;
        }

        if (components.Has<PlayerStateComponent>(player))
        {
            auto& state = components.Get<PlayerStateComponent>(player);
            state.previousState = state.state;
            state.state = PlayerState::Idle;
            state.stateTimer = 0.0f;
            state.invulnTimer = 1.0f;
            state.jumpCutApplied = false;
            state.jumpBufferTimer = 0.0f;
            state.coyoteTimer = 0.0f;
            state.dashTimer = 0.0f;
        }

        if (components.Has<PhysicsComponent>(player))
        {
            auto& phys = components.Get<PhysicsComponent>(player);
            phys.vx = 0.0f;
            phys.vy = 0.0f;
            phys.ax = 0.0f;
            phys.ay = 0.0f;
            phys.gravityEnabled = true;
            phys.isGrounded = false;
        }

        if (components.Has<CollisionComponent>(player))
        {
            auto& collision = components.Get<CollisionComponent>(player);
            collision.isSolid = true;
        }

        if (components.Has<FacingComponent>(player))
        {
            auto& facing = components.Get<FacingComponent>(player);
            facing.previousDir = facing.dir;
            facing.justChangedDirection = false;
            facing.turnTimer = 0.0f;
        }

        if (components.Has<TransformComponent>(player))
        {
            auto& tr = components.Get<TransformComponent>(player);
            tr.x = anchor->x;
            tr.y = anchor->y;
        }

        m_pendingRespawn = false;
    }
}
