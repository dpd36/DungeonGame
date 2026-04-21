// PhysicsPostSystem.cpp
#include "PhysicsPostSystem.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "Engine/DebugSystem/DebugOverlay.h"

/**
 * ============================================================================
 * @file PhysicsPostSystem.cpp
 * @brief Applies friction and slope‑aligned physics after collision resolution.
 *
 * PhysicsPostSystem runs AFTER CollisionSystem has updated grounded state.
 * It applies friction and slope adjustments but does NOT integrate velocity.
 *
 * ============================================================================
 */

namespace ECS
{
    void PhysicsPostSystem::Update(EntityRegistry& registry,
                                   ComponentManager& components,
                                   float dt)
    {
        if (!m_collision)
            return;

        ApplyFriction(registry, components, dt);
        ApplySlopePhysics(registry, components, dt);
    }

    // -------------------------------------------------------------------------
    // Ground Friction (tile friction × phys.friction × phys.damping)
    // -------------------------------------------------------------------------
    void PhysicsPostSystem::ApplyFriction(EntityRegistry&,
                                        ComponentManager& components,
                                        float dt)
    {
        components.ForEach<PhysicsComponent>(
            [&](Entity e, PhysicsComponent& phys)
            {
                if (!phys.isGrounded)
                    return;

                if (components.Has<MovementModeComponent>(e))
                {
                    const auto& mode = components.Get<MovementModeComponent>(e);
                    if (mode.mode != MovementMode::Grounded)
                        return;
                }

                if (!components.Has<TransformComponent>(e))
                    return;

                auto& transform = components.Get<TransformComponent>(e);

                // Tile friction at the FEET
                float feetX = transform.x + phys.feetOffsetX;
                float feetY = transform.y;

                const float tileFriction =
                    m_collision->GetFrictionAtWorld(
                        0,
                        static_cast<int>(feetX),
                        static_cast<int>(feetY));

                // Additive friction model
                const float combined = tileFriction + phys.damping;

                // Entity friction scales the combined friction
                const float finalFriction = phys.friction * combined;

                // Apply linear friction
                phys.vx -= phys.vx * finalFriction * dt;

                Game::DebugOverlay::Get().LogInfo(
                    "physics",
                    "[Friction] e=" + std::to_string(e.id) +
                    " tile=" + std::to_string(tileFriction) +
                    " damping=" + std::to_string(phys.damping) +
                    " entity=" + std::to_string(phys.friction) +
                    " final=" + std::to_string(finalFriction)
                );
            }
        );
    }

    // -------------------------------------------------------------------------
    // Slope Physics (slopeNormalX/Y × slopeStrength)
    // -------------------------------------------------------------------------
    void PhysicsPostSystem::ApplySlopePhysics(EntityRegistry&,
                                              ComponentManager& components,
                                              float dt)
    {
        components.ForEach<PhysicsComponent>(
            [&](Entity e, PhysicsComponent& phys)
            {
                if (!phys.isGrounded)
                    return;

                if (components.Has<MovementModeComponent>(e))
                {
                    const auto& mode = components.Get<MovementModeComponent>(e);
                    if (mode.mode != MovementMode::Grounded)
                        return;
                }

                if (!components.Has<TransformComponent>(e))
                    return;

                auto& transform = components.Get<TransformComponent>(e);

                float feetX = transform.x + phys.feetOffsetX;
                float feetY = transform.y;

                const Game::TileMetadata meta =
                    m_collision->GetMetadataAtWorld(
                        0,
                        static_cast<int>(feetX),
                        static_cast<int>(feetY));

                if (!meta.slope)
                    return;

                phys.vx += meta.slopeNormalX * meta.slopeStrength * dt;
                phys.vy += meta.slopeNormalY * meta.slopeStrength * dt;

                Game::DebugOverlay::Get().LogInfo(
                    "physics",
                    "[Slope] e=" + std::to_string(e.id) +
                    " nx=" + std::to_string(meta.slopeNormalX) +
                    " ny=" + std::to_string(meta.slopeNormalY) +
                    " strength=" + std::to_string(meta.slopeStrength)
                );
            }
        );
    }
}
