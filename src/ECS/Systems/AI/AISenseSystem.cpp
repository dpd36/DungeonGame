/**
 * ============================================================================
 * @file AISenseSystem.cpp
 * @brief Updates AI perception, awareness, and timers.
 *
 * OVERVIEW
 * --------
 * AISenseSystem is the first stage of the AI pipeline. It determines what
 * AI entities perceive about the world and updates all time-based AI data.
 *
 * This includes:
 *   • Player detection (vision radius checks)
 *   • Memory updates (last known position)
 *   • Alerted state maintenance
 *   • Timer updates (vision, memory, cooldowns)
 *
 * PIPELINE ROLE
 * -------------
 * This system runs BEFORE all other AI systems:
 *
 *   AISense → AIState → AICombat → AIMovement
 *
 * It ensures that all downstream systems operate on up-to-date perception data.
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Updates:
 *        • AIVisionComponent timers
 *        • AIMemoryComponent (alerted + last known position)
 *        • Patrol origin initialization
 *        • AI cooldown timers (block, ranged, jump)
 *
 *   - Determines:
 *        • Whether the player is currently visible
 *        • Whether the AI should remain alerted after losing sight
 *
 * NOTES
 * -----
 * • This system does NOT:
 *      - Move entities
 *      - Change AI states
 *      - Execute combat
 *
 * • It is strictly responsible for perception and time progression.
 *
 * ============================================================================
 */

#include "AISenseSystem.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIJumpComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"

#include "ECS/Systems/AI/AICommon.h"

#include <algorithm>
#include <cmath>

namespace ECS
{
    void AISenseSystem::Update(EntityRegistry& registry,
                               ComponentManager& components,
                               float dt)
    {
        using namespace ECS;

        Entity player{ INVALID_ENTITY };

        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag&)
            {
                player = e;
            }
        );

        if (player.id == INVALID_ENTITY)
            return;

        if (!components.Has<TransformComponent>(player))
            return;

        if (components.Has<HealthComponent>(player))
        {
            const auto& playerHealth = components.Get<HealthComponent>(player);
            if (!playerHealth.alive)
                return;
        }

        auto& playerTr = components.Get<TransformComponent>(player);

        components.ForEach<AIStateComponent>(
            [&](Entity e, AIStateComponent& ai)
            {
                if (!components.Has<TransformComponent>(e) ||
                    !components.Has<PhysicsComponent>(e) ||
                    !components.Has<FacingComponent>(e))
                {
                    return;
                }

                auto& tr   = components.Get<TransformComponent>(e);
                auto& phys = components.Get<PhysicsComponent>(e);

                ai.stateTimer += dt;

                if (components.Has<AIMemoryComponent>(e))
                {
                    auto& memory = components.Get<AIMemoryComponent>(e);

                    if (memory.alerted && memory.timeSinceLastSeen > memory.maxMemoryTime)
                    {
                        memory.alerted = false;
                    }
                }

                if (components.Has<AIRangedComponent>(e))
                {
                    auto& ranged = components.Get<AIRangedComponent>(e);

                    if (ranged.cooldownTimer > 0.0f)
                        ranged.cooldownTimer = std::max(0.0f, ranged.cooldownTimer - dt);
                }

                if (components.Has<AIJumpComponent>(e))
                {
                    auto& jump = components.Get<AIJumpComponent>(e);

                    if (jump.cooldownTimer > 0.0f)
                        jump.cooldownTimer = std::max(0.0f, jump.cooldownTimer - dt);
                }

                if (components.Has<AIBlockComponent>(e))
                {
                    auto& block = components.Get<AIBlockComponent>(e);

                    if (block.cooldownTimer > 0.0f)
                        block.cooldownTimer = std::max(0.0f, block.cooldownTimer - dt);

                    if (block.windupTimer > 0.0f)
                        block.windupTimer = std::max(0.0f, block.windupTimer - dt);

                    if (block.activeTimer > 0.0f)
                        block.activeTimer = std::max(0.0f, block.activeTimer - dt);

                    if (block.recoveryTimer > 0.0f)
                        block.recoveryTimer = std::max(0.0f, block.recoveryTimer - dt);
                }

                AIVisionComponent* vision = components.Has<AIVisionComponent>(e)
                                            ? &components.Get<AIVisionComponent>(e)
                                            : nullptr;

                AIMemoryComponent* memory = components.Has<AIMemoryComponent>(e)
                                            ? &components.Get<AIMemoryComponent>(e)
                                            : nullptr;

                AIPatrolComponent* patrol = components.Has<AIPatrolComponent>(e)
                                            ? &components.Get<AIPatrolComponent>(e)
                                            : nullptr;

                if (patrol && !patrol->originInitialized)
                {
                    patrol->originX = tr.x;
                    patrol->originY = tr.y;
                    patrol->originInitialized = true;
                }

                AITargetComponent* target = components.Has<AITargetComponent>(e)
                                            ? &components.Get<AITargetComponent>(e)
                                            : nullptr;

                CombatStatsComponent* combat = components.Has<CombatStatsComponent>(e)
                                               ? &components.Get<CombatStatsComponent>(e)
                                               : nullptr;

                HitboxComponent* hitbox = components.Has<HitboxComponent>(e)
                                          ? &components.Get<HitboxComponent>(e)
                                          : nullptr;

                if (combat && combat->attackTimer > 0.0f)
                {
                    combat->attackTimer -= dt;
                    if (combat->attackTimer < 0.0f)
                        combat->attackTimer = 0.0f;
                }

                bool seesPlayer = false;

                if (vision)
                {
                    float dx = playerTr.x - tr.x;
                    float dy = playerTr.y - tr.y;
                    float dist2 = dx * dx + dy * dy;

                    if (dist2 <= vision->radius * vision->radius)
                    {
                        seesPlayer = true;
                        vision->loseSightTimer = 0.0f;

                        if (target)
                            target->target = player.id;

                        if (memory)
                        {
                            memory->alerted = true;
                            memory->lastKnownX = playerTr.x;
                            memory->lastKnownY = playerTr.y;
                            memory->timeSinceLastSeen = 0.0f;
                        }
                    }
                    else
                    {
                        vision->loseSightTimer += dt;

                        if (memory && memory->alerted)
                        {
                            memory->timeSinceLastSeen += dt;

                            if (memory->timeSinceLastSeen > memory->maxMemoryTime)
                            {
                                memory->alerted = false;
                            }
                        }
                    }
                }

                if (components.Has<HealthComponent>(e))
                {
                    auto& health = components.Get<HealthComponent>(e);
                    if (!health.alive)
                    {
                        phys.vx = 0.0f;
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

                        if (hitbox)
                            hitbox->active = false;

                        return;
                    }
                }

                if (combat && (combat->hurtCooldown > 0.0f || combat->invincibilityTimer > 0.0f))
                {
                    phys.ax = 0.0f;
                    phys.ay = 0.0f;

                    if (hitbox)
                        hitbox->active = false;

                    return;
                }

                (void)seesPlayer;
                (void)registry;
            }
        );
    }
}