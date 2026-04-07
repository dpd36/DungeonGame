#include "ECS/Systems/MovementSystem.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "Engine/Rendering/Direction.h"

namespace ECS
{
    /**
     * ============================================================================
     * @file MovementSystem.cpp
     * @brief Implementation of facing logic + non‑physics fallback movement.
     *
     * MovementSystem updates facing direction, applies variable jump height,
     * and moves entities directly when no PhysicsComponent exists. All
     * authoritative movement is handled by PhysicsSystem.
     *
     * ============================================================================
     */
    void MovementSystem::Update(EntityRegistry& registry,
                                ComponentManager& components,
                                float dt)
    {
        components.ForEach<InputComponent>(
            [&](Entity e, InputComponent& input)
            {
                if (!components.Has<TransformComponent>(e))
                    return;

                auto& transform = components.Get<TransformComponent>(e);

                // -----------------------------------------------------------------
                // 1. Facing direction (diagonal‑aware)
                // -----------------------------------------------------------------
                if (components.Has<FacingComponent>(e))
                {
                    auto& facing = components.Get<FacingComponent>(e);

                    Game::Direction::Type newDir = facing.dir;

                    // Compute direction from input vector
                    if (input.moveX != 0.0f || input.moveY != 0.0f)
                    {
                        newDir = Game::Direction::FromVector(input.moveX, input.moveY);
                    }

                    // Ladder climbing forces North
                    if (components.Has<PlayerStateComponent>(e))
                    {
                        auto& state = components.Get<PlayerStateComponent>(e);
                        if (state.state == PlayerState::Climb)
                            newDir = Game::Direction::North;
                    }

                    // Detect direction change
                    if (newDir != facing.dir)
                    {
                        facing.previousDir = facing.dir;
                        facing.dir = newDir;
                        facing.justChangedDirection = true; // triggers turn animation
                    }
                }

                // -----------------------------------------------------------------
                // 2. Movement intent (NO SPEED HANDLING HERE)
                // -----------------------------------------------------------------

                if (components.Has<PhysicsComponent>(e))
                {
                    // -------------------------------------------------------------
                    // Physics‑driven entity:
                    // DO NOT apply horizontal acceleration here.
                    // PhysicsSystem owns all movement and speed.
                    // -------------------------------------------------------------
                    auto& phys = components.Get<PhysicsComponent>(e);

                    // Variable Jump Height (short hop)
                    if (components.Has<PlayerStateComponent>(e))
                    {
                        auto& state = components.Get<PlayerStateComponent>(e);

                        if ((state.state == PlayerState::Jump ||
                             state.state == PlayerState::Fall) &&
                            !input.jumpHeld && phys.vy < 0.0f)
                        {
                            phys.vy *= 0.5f;
                        }
                    }
                }
                else
                {
                    // -------------------------------------------------------------
                    // No PhysicsComponent → direct transform movement
                    // -------------------------------------------------------------
                    float moveSpeed = 0.0f;

                    if (components.Has<MovementStatsComponent>(e))
                    {
                        auto& move = components.Get<MovementStatsComponent>(e);
                        moveSpeed  = move.walkSpeed; // data‑driven fallback
                    }
                    else
                    {
                        // Last‑resort fallback for non‑player entities
                        moveSpeed = 120.0f;
                    }

                    transform.x += input.moveX * moveSpeed * dt;
                    transform.y += input.moveY * moveSpeed * dt;
                }
            }
        );
    }
}
