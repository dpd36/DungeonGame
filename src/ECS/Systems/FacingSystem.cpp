/**
 * @file FacingSystem.cpp
 * @brief Handles player facing direction changes and triggers turn animations.
 *
 * Responsibilities:
 *   - Detect horizontal direction changes (East ↔ West)
 *   - Update FacingComponent.dir and previousDir
 *   - Start turnTimer to lock animation selection for turn animations
 *   - Does NOT choose animations (AnimationSelectionSystem handles that)
 *
 * Turn Animation Timing:
 *   - Each turn animation has 5 frames
 *   - Recommended speed: 0.05s per frame
 *   - Total duration ≈ 0.25 seconds
 *
 * Notes:
 *   - This system is purely visual. It does not affect movement or gameplay.
 *   - AnimationSelectionSystem will read turnTimer and select:
 *         • turn_west_to_east_01
 *         • turn_east_to_west_01
 *
 * Facing Priority (Hybrid Model):
 *   1. Input direction (highest priority — works even in mid‑air)
 *   2. Velocity direction (fallback — sliding, knockback, dash)
 *   3. Preserve previous direction (idle)
 */

#include "FacingSystem.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "Engine/Rendering/Direction.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/PlayerStateComponent.h"

namespace ECS
{
    void FacingSystem::Update(EntityRegistry& registry,
                              ComponentManager& components,
                              float dt)
    {
        components.ForEach<FacingComponent>(
            [&](Entity e, FacingComponent& facing)
            {
                // Dead / dead-finished entities must keep the facing they died with
                if (components.Has<PlayerStateComponent>(e))
                {
                    const auto& state = components.Get<PlayerStateComponent>(e);
                    if (state.state == PlayerState::Dead ||
                        state.state == PlayerState::DeadFinished)
                    {
                        return;
                    }
                }
                
                // AI entities set facing in AISystem; do not override here
                if (components.Has<AIStateComponent>(e))
                    return;
        
                Game::Direction::Type newDir = facing.dir;
        
                const bool hasInput = components.Has<InputComponent>(e);
                const bool hasPhys  = components.Has<PhysicsComponent>(e);

                auto* input = hasInput ? &components.Get<InputComponent>(e) : nullptr;
                auto* phys  = hasPhys  ? &components.Get<PhysicsComponent>(e) : nullptr;

                // ------------------------------------------------------------
                // 1. INPUT ALWAYS OVERRIDES FACING — EVEN IN MID‑AIR
                // ------------------------------------------------------------
                if (input)
                {
                    if (input->moveX > 0.1f)
                        newDir = Game::Direction::East;
                    else if (input->moveX < -0.1f)
                        newDir = Game::Direction::West;
                }

                // ------------------------------------------------------------
                // 2. IF NO INPUT, USE VELOCITY (sliding, knockback, dash)
                // ------------------------------------------------------------
                const bool isPlayer = components.Has<PlayerTag>(e);

                if (!isPlayer && phys && input && std::abs(input->moveX) < 0.1f)
                {
                    if (phys->vx > 0.1f)
                        newDir = Game::Direction::East;
                    else if (phys->vx < -0.1f)
                        newDir = Game::Direction::West;
                }

                // ------------------------------------------------------------
                // 3. IF STILL NO CHANGE, KEEP LAST FACING (idle)
                // ------------------------------------------------------------
                if (newDir == facing.dir)
                {
                    if (facing.turnTimer > 0.0f)
                        facing.turnTimer -= dt;

                    return;
                }

                // ------------------------------------------------------------
                // Direction changed → trigger turn animation
                // ------------------------------------------------------------
                facing.previousDir = facing.dir;
                facing.dir = newDir;

                // 5 frames × 0.05s = 0.25s turn animation
                facing.turnTimer = 0.25f;
            }
        );
    }
}