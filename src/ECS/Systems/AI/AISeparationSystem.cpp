/**
 * ============================================================================
 * @file AISeparationSystem.cpp
 * @brief Soft enemy-to-enemy body separation.
 *
 * OVERVIEW
 * --------
 * AISeparationSystem prevents AI enemies from stacking into the same body space
 * while chasing, attacking, patrolling, or being debug-spawned near each other.
 *
 * This is NOT hard collision. It does not make enemies solid against each other.
 * It applies small horizontal position corrections before PhysicsMovementSystem
 * and CollisionSystem run.
 *
 * DESIGN RULES
 * ------------
 *   - Enemy/enemy only.
 *   - Horizontal separation only.
 *   - Same-platform only.
 *   - Dead enemies/corpses do not participate.
 *   - Correction is capped per frame to avoid snapping.
 *   - Velocity pushing deeper into overlap is zeroed.
 *
 * WHY POSITION CORRECTION?
 * ------------------------
 * Velocity-only yielding cannot fix enemies that already overlap, especially
 * when multiple enemies enter attack range or are spawned at the same position.
 * A small capped positional correction is the stable ECS-friendly solution.
 *
 * ============================================================================
 */

#include "AISeparationSystem.h"

#include "ECS/Components/AISeparationComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/TransformComponent.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ECS
{
    namespace
    {
        struct SeparationBody
        {
            Entity entity;

            float left = 0.0f;
            float top = 0.0f;
            float right = 0.0f;
            float bottom = 0.0f;

            float centerX = 0.0f;
            float centerY = 0.0f;

            float verticalTolerance = 24.0f;
            float strength = 35.0f;
        };

        constexpr float DEFAULT_STRENGTH = 35.0f;
        constexpr float DEFAULT_VERTICAL_TOLERANCE = 24.0f;

        constexpr float MAX_CORRECTION_PER_FRAME = 4.0f;
        constexpr float MIN_OVERLAP_TO_CORRECT = 0.25f;

        void ComputeAABB(const TransformComponent& tr,
                         const CollisionComponent& col,
                         float& left,
                         float& top,
                         float& right,
                         float& bottom)
        {
            const float boxLeft = tr.x + col.offsetX;
            const float boxBottom = tr.y + col.offsetY;

            left = boxLeft;
            right = boxLeft + col.width;
            bottom = boxBottom;
            top = boxBottom - col.height;
        }

        void RefreshBody(SeparationBody& body,
                         ComponentManager& components)
        {
            const auto& tr = components.Get<TransformComponent>(body.entity);
            const auto& col = components.Get<CollisionComponent>(body.entity);

            ComputeAABB(tr, col, body.left, body.top, body.right, body.bottom);

            body.centerX = (body.left + body.right) * 0.5f;
            body.centerY = (body.top + body.bottom) * 0.5f;
        }
    }

    void AISeparationSystem::Update(EntityRegistry& registry,
                                    ComponentManager& components,
                                    float dt)
    {
        std::vector<SeparationBody> bodies;

        components.ForEach<AIStateComponent>(
            [&](Entity e, AIStateComponent&)
            {
                if (!registry.IsAlive(e))
                    return;

                if (!ShouldApplySeparation(e, components))
                    return;

                SeparationBody body{};
                body.entity = e;
                body.verticalTolerance = GetVerticalTolerance(e, components);
                body.strength = GetStrength(e, components);

                RefreshBody(body, components);
                bodies.push_back(body);
            }
        );

        if (bodies.size() < 2)
            return;

        for (std::size_t i = 0; i < bodies.size(); ++i)
        {
            for (std::size_t j = i + 1; j < bodies.size(); ++j)
            {
                auto& a = bodies[i];
                auto& b = bodies[j];

                const float verticalLimit =
                    std::min(a.verticalTolerance, b.verticalTolerance);

                if (std::abs(a.centerY - b.centerY) > verticalLimit)
                    continue;

                const float overlapX =
                    std::min(a.right, b.right) - std::max(a.left, b.left);

                const float overlapY =
                    std::min(a.bottom, b.bottom) - std::max(a.top, b.top);

                if (overlapX <= MIN_OVERLAP_TO_CORRECT || overlapY <= 0.0f)
                    continue;

                // Horizontal-only body separation. If vertical overlap is smaller,
                // this is probably a vertical/platform contact, not side crowding.
                if (overlapX >= overlapY)
                    continue;

                float dir = 0.0f;

                if (a.centerX < b.centerX)
                    dir = -1.0f;
                else if (a.centerX > b.centerX)
                    dir = 1.0f;
                else
                {
                    // Same exact center, common with debug-spawn stacking.
                    // Use entity id for deterministic split direction.
                    dir = (a.entity.id < b.entity.id) ? -1.0f : 1.0f;
                }

                const float strength =
                    std::max(a.strength, b.strength);

                const float correction =
                    std::min(overlapX * strength * dt,
                             MAX_CORRECTION_PER_FRAME);

                const float halfCorrection = correction * 0.5f;

                auto& trA = components.Get<TransformComponent>(a.entity);
                auto& trB = components.Get<TransformComponent>(b.entity);

                trA.x += dir * halfCorrection;
                trB.x -= dir * halfCorrection;

                if (components.Has<PhysicsComponent>(a.entity))
                {
                    auto& physA = components.Get<PhysicsComponent>(a.entity);

                    if ((dir < 0.0f && physA.vx > 0.0f) ||
                        (dir > 0.0f && physA.vx < 0.0f))
                    {
                        physA.vx = 0.0f;
                    }
                }

                if (components.Has<PhysicsComponent>(b.entity))
                {
                    auto& physB = components.Get<PhysicsComponent>(b.entity);

                    if ((dir < 0.0f && physB.vx < 0.0f) ||
                        (dir > 0.0f && physB.vx > 0.0f))
                    {
                        physB.vx = 0.0f;
                    }
                }

                RefreshBody(a, components);
                RefreshBody(b, components);
            }
        }
    }

    bool AISeparationSystem::ShouldApplySeparation(Entity e,
                                                   ComponentManager& components) const
    {
        if (!components.Has<AIStateComponent>(e) ||
            !components.Has<TransformComponent>(e) ||
            !components.Has<CollisionComponent>(e) ||
            !components.Has<PhysicsComponent>(e))
        {
            return false;
        }

        const auto& phys = components.Get<PhysicsComponent>(e);

        // First pass: only same-platform grounded enemies.
        if (!phys.isGrounded)
            return false;

        if (components.Has<HealthComponent>(e))
        {
            const auto& health = components.Get<HealthComponent>(e);
            if (!health.alive || health.current <= 0)
                return false;
        }

        if (components.Has<CombatStatsComponent>(e))
        {
            const auto& combat = components.Get<CombatStatsComponent>(e);

            // Hurt/knockback should remain combat-authored.
            if (combat.hurtCooldown > 0.0f)
                return false;
        }

        const auto& ai = components.Get<AIStateComponent>(e);

        switch (ai.state)
        {
            case AIState::Idle:
            case AIState::Patrol:
            case AIState::Alerted:
            case AIState::Chase:
            case AIState::Attack:
            case AIState::RangedAttack:
            case AIState::Block:
            case AIState::Flee:
                return true;

            default:
                return false;
        }
    }

    float AISeparationSystem::GetRadius(Entity e,
                                        ComponentManager& components) const
    {
        if (components.Has<AISeparationComponent>(e))
            return components.Get<AISeparationComponent>(e).radius;

        return 0.0f;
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