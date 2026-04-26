#include "PhysicsMovementSystem.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <cmath>
#include <algorithm>

/**
 * ============================================================================
 * @file PhysicsMovementSystem.cpp
 * @brief Implementation of fixed‑step physics movement.
 *
 * PhysicsMovementSystem applies acceleration, gravity, and velocity integration.
 * It does NOT resolve collisions or apply friction — those are handled by
 * CollisionSystem and PhysicsPostSystem respectively.
 *
 * ============================================================================
 */

namespace ECS
{
    void PhysicsMovementSystem::Update(EntityRegistry& registry,
                                       ComponentManager& components,
                                       float dt)
    {
        ApplyHorizontalMovement(registry, components, dt);
        ApplyGravity(registry, components, dt);
        IntegrateVelocity(registry, components, dt);
        ApplyMovement(registry, components, dt);
    }

    // -------------------------------------------------------------------------
    // Horizontal Acceleration
    // -------------------------------------------------------------------------
    void PhysicsMovementSystem::ApplyHorizontalMovement(EntityRegistry&,
                                                        ComponentManager& components,
                                                        float dt)
    {
        components.ForEach<PhysicsComponent>(
            [&](Entity e, PhysicsComponent& phys)
            {
                if (!components.Has<MovementStatsComponent>(e))
                    return;

                auto& move = components.Get<MovementStatsComponent>(e);

                InputComponent* input = nullptr;
                if (components.Has<InputComponent>(e))
                    input = &components.Get<InputComponent>(e);

                float inputDir = 0.0f;

                if (input)
                {
                    if (input->moveX > 0.0f)      inputDir = 1.0f;
                    else if (input->moveX < 0.0f) inputDir = -1.0f;
                }

                phys.vx += phys.ax * dt;
                phys.vy += phys.ay * dt;

                phys.ax = 0.0f;
                phys.ay = 0.0f;

                if (inputDir != 0.0f)
                {
                    // === ACCELERATION WHEN MOVING ===
                    const float targetVx = inputDir * move.runSpeed;

                    const bool reversing =
                        inputDir != 0.0f &&
                        phys.vx != 0.0f &&
                        ((inputDir > 0.0f && phys.vx < 0.0f) ||
                        (inputDir < 0.0f && phys.vx > 0.0f));
                    
                    float accel = phys.isGrounded
                                ? (reversing ? move.deceleration : move.acceleration)
                                : move.acceleration * move.airControl;

                    const float maxStep = accel * dt;
                    const float dv      = targetVx - phys.vx;

                    phys.vx += std::clamp(dv, -maxStep, maxStep);

                    float maxSpeed = move.runSpeed + phys.speedBoost;
                    phys.vx = std::clamp(phys.vx, -maxSpeed, maxSpeed);
                }
                else
                {
                    // === DECELERATION / FRICTION WHEN NO INPUT ===
                    if (phys.isGrounded)
                    {
                        // Strong ground friction when not pressing left/right
                        const float groundFriction = 8.0f;     // ← Tune this (higher = stops faster)

                        phys.vx -= phys.vx * groundFriction * dt;

                        // Kill tiny velocity so he stops completely
                        if (std::abs(phys.vx) < 15.0f)
                            phys.vx = 0.0f;
                    }
                    else
                    {
                        // Light air damping
                        phys.vx *= 0.98f;
                    }
                }

                // Optional debug for player (entity 1001000)
                if (e.id == 1001000)
                {
                    Game::DebugOverlay::Get().LogInfo(
                        "physics",
                        "[Movement] vx=" + std::to_string(phys.vx) +
                        " inputDir=" + std::to_string(inputDir) +
                        " grounded=" + std::to_string(phys.isGrounded)
                    );
                }
            }
        );
    }

    // -------------------------------------------------------------------------
    // Gravity
    // -------------------------------------------------------------------------
    void PhysicsMovementSystem::ApplyGravity(EntityRegistry&,
                                             ComponentManager& components,
                                             float dt)
    {
        components.ForEach<PhysicsComponent>(
            [&](Entity e, PhysicsComponent& phys)
            {
                if (components.Has<MovementModeComponent>(e))
                {
                    const auto& movementMode = components.Get<MovementModeComponent>(e);
                    if (movementMode.mode == MovementMode::Flying ||
                        movementMode.mode == MovementMode::Hovering)
                    {
                        return;
                    }
                }

                if (!phys.gravityEnabled)
                    return;

                constexpr float BASE_GRAVITY = 9.81f;
                phys.vy += BASE_GRAVITY * phys.gravityScale * dt;

                const float maxFall = 800.0f;
                if (phys.vy > maxFall)
                    phys.vy = maxFall;
            }
        );
    }

    // -------------------------------------------------------------------------
    // Velocity Integration (reserved for future forces)
    // -------------------------------------------------------------------------
    void PhysicsMovementSystem::IntegrateVelocity(EntityRegistry&,
                                                  ComponentManager&,
                                                  float /*dt*/)
    {
        // Future: drag, knockback decay, wind, water resistance, etc.
    }

    // -------------------------------------------------------------------------
    // Apply Velocity to Transform
    // -------------------------------------------------------------------------
    void PhysicsMovementSystem::ApplyMovement(EntityRegistry&,
                                              ComponentManager& components,
                                              float dt)
    {
        components.ForEach<PhysicsComponent>(
            [&](Entity e, PhysicsComponent& phys)
            {
                if (!components.Has<TransformComponent>(e))
                    return;

                auto& transform = components.Get<TransformComponent>(e);

                transform.x += phys.vx * dt;
                transform.y += phys.vy * dt;
            }
        );
    }
}
