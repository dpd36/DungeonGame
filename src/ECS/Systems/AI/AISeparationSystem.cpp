/**
 * ============================================================================
 * @file AISeparationSystem.cpp
 * @brief Implementation of soft AI crowd separation.
 *
 * OVERVIEW
 * --------
 * This system prevents nearby ground-based AI enemies from pushing, stacking,
 * or jittering against each other.
 *
 * DESIGN
 * ------
 * • Uses deterministic yielding, not hard collision resolution.
 * • Does not push enemies apart with extra velocity.
 * • Allows one enemy to continue while the other yields.
 * • Only applies to valid AI movement states.
 * • Ignores dead, hurt, attacking, blocking, and airborne entities.
 * • Only checks enemies that are close horizontally and on roughly the same
 *   vertical level.
 *
 * ============================================================================
 */

#include "AISeparationSystem.h"

#include "ECS/Components/AISeparationComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/TransformComponent.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ECS
{
    namespace
    {
        struct SeparationCandidate
        {
            Entity entity;
            float x = 0.0f;
            float y = 0.0f;
            float radius = 28.0f;
            float verticalTolerance = 24.0f;
        };

        constexpr float DEFAULT_RADIUS = 36.0f;
        constexpr float DEFAULT_STRENGTH = 120.0f;
        constexpr float DEFAULT_VERTICAL_TOLERANCE = 16.0f;
    }

    void AISeparationSystem::Update(EntityRegistry& registry,
                                    ComponentManager& components,
                                    float /*dt*/)
    {
        std::vector<SeparationCandidate> candidates;

        // ---------------------------------------------------------------------
        // First pass: collect valid AI entities.
        // ---------------------------------------------------------------------
        components.ForEach<AIStateComponent>(
            [&](Entity e, AIStateComponent&)
            {
                if (!registry.IsAlive(e))
                    return;

                if (!ShouldApplySeparation(e, components))
                    return;

                const auto& tr = components.Get<TransformComponent>(e);

                candidates.push_back(
                    SeparationCandidate{
                        e,
                        tr.x,
                        tr.y,
                        GetRadius(e, components),
                        GetVerticalTolerance(e, components)
                    }
                );
            }
        );

        if (candidates.size() < 2)
            return;

        // ---------------------------------------------------------------------
        // Second pass: deterministic crowd yielding.
        //
        // If an AI is moving toward another nearby AI, only one yields.
        // Lower entity id gets priority and keeps moving.
        // Higher entity id yields by stopping horizontal movement for this frame.
        //
        // This avoids:
        //   • physical pushing
        //   • velocity shove effects
        //   • symmetric deadlocks where both enemies stop forever
        // ---------------------------------------------------------------------
        for (const auto& self : candidates)
        {
            if (!components.Has<PhysicsComponent>(self.entity))
                continue;

            auto& selfPhys = components.Get<PhysicsComponent>(self.entity);

            // If this enemy is already not moving horizontally, there is nothing
            // to limit this frame.
            if (std::abs(selfPhys.vx) <= 0.001f)
                continue;

            for (const auto& other : candidates)
            {
                if (self.entity.id == other.entity.id)
                    continue;

                const float dy = std::abs(self.y - other.y);
                const float verticalLimit =
                    std::min(self.verticalTolerance, other.verticalTolerance);

                // Avoid enemies on different platforms influencing each other.
                if (dy > verticalLimit)
                    continue;

                const float dx = other.x - self.x;
                const float absDx = std::abs(dx);
                const float radius = std::min(self.radius, other.radius);

                if (absDx <= 0.001f || absDx >= radius)
                    continue;

                // -------------------------------------------------------------
                // Determine whether this enemy is moving into the other enemy.
                // -------------------------------------------------------------
                const bool otherIsToRight = other.x > self.x;
                const bool otherIsToLeft  = other.x < self.x;

                const bool movingRight = selfPhys.vx > 0.0f;
                const bool movingLeft  = selfPhys.vx < 0.0f;

                const bool movingTowardOther =
                    (otherIsToRight && movingRight) ||
                    (otherIsToLeft && movingLeft);

                if (!movingTowardOther)
                    continue;

                // -------------------------------------------------------------
                // Deterministic priority:
                // Lower entity id keeps moving.
                // Higher entity id yields.
                // -------------------------------------------------------------
                const bool selfShouldYield = self.entity.id > other.entity.id;

                if (selfShouldYield)
                {
                    selfPhys.vx = 0.0f;
                    break;
                }
            }
        }
    }

    bool AISeparationSystem::ShouldApplySeparation(Entity e,
                                                   ComponentManager& components) const
    {
        if (!components.Has<AIStateComponent>(e) ||
            !components.Has<TransformComponent>(e) ||
            !components.Has<PhysicsComponent>(e))
        {
            return false;
        }

        const auto& ai = components.Get<AIStateComponent>(e);
        const auto& phys = components.Get<PhysicsComponent>(e);

        // First pass: solve ground enemy crowding only.
        // This avoids weird behavior for airborne/flying enemies.
        if (!phys.isGrounded)
            return false;

        if (components.Has<HealthComponent>(e))
        {
            const auto& health = components.Get<HealthComponent>(e);
            if (!health.alive)
                return false;
        }

        if (components.Has<CombatStatsComponent>(e))
        {
            const auto& combat = components.Get<CombatStatsComponent>(e);
            if (combat.hurtCooldown > 0.0f || combat.invincibilityTimer > 0.0f)
                return false;
        }

        if (components.Has<PlayerStateComponent>(e))
        {
            const auto& state = components.Get<PlayerStateComponent>(e);
            if (state.state == PlayerState::Hurt ||
                state.state == PlayerState::Knockback ||
                state.state == PlayerState::Dead ||
                state.state == PlayerState::DeadFinished)
            {
                return false;
            }
        }

        switch (ai.state)
        {
            case AIState::Idle:
            case AIState::Patrol:
            case AIState::Alerted:
            case AIState::Chase:
            case AIState::Flee:
                return true;

            case AIState::Attack:
            case AIState::RangedAttack:
            case AIState::Block:
            default:
                return false;
        }
    }

    float AISeparationSystem::GetRadius(Entity e,
                                        ComponentManager& components) const
    {
        if (components.Has<AISeparationComponent>(e))
            return components.Get<AISeparationComponent>(e).radius;

        return DEFAULT_RADIUS;
    }

    float AISeparationSystem::GetStrength(Entity e,
                                          ComponentManager& components) const
    {
        if (components.Has<AISeparationComponent>(e))
            return components.Get<AISeparationComponent>(e).strength;

        return DEFAULT_STRENGTH;
    }

    float AISeparationSystem::GetVerticalTolerance(Entity e,
                                                   ComponentManager& components) const
    {
        if (components.Has<AISeparationComponent>(e))
            return components.Get<AISeparationComponent>(e).verticalTolerance;

        return DEFAULT_VERTICAL_TOLERANCE;
    }
}