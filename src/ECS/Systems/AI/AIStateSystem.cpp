/**
 * ============================================================================
 * @file AIStateSystem.cpp
 * @brief Determines AI state transitions (behavior selection).
 *
 * OVERVIEW
 * --------
 * AIStateSystem evaluates perception and internal state to determine what
 * behavior an AI entity should perform.
 *
 * It transitions between:
 *   Idle → Patrol → Alerted → Chase → Attack → RangedAttack → Block → Flee
 *
 * PIPELINE ROLE
 * -------------
 * Runs AFTER AISenseSystem and BEFORE execution systems:
 *
 *   AISense → AIState → AICombat → AIMovement
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Evaluates:
 *        • Player visibility
 *        • Memory (last known position)
 *        • Distance to target
 *        • Attack and ranged conditions
 *
 *   - Updates:
 *        • AIStateComponent.state
 *        • AIStateComponent.stateTimer (on transitions)
 *
 * DESIGN
 * ------
 * • Pure decision layer (no execution)
 * • Deterministic transitions
 * • No physics or movement logic
 *
 * NOTES
 * -----
 * • This system does NOT:
 *      - Move entities
 *      - Apply damage or spawn attacks
 *
 * • Execution is handled by:
 *      - AICombatSystem
 *      - AIMovementSystem
 *
 * ============================================================================
 */

#include "AIStateSystem.h"

#include "ECS/Systems/AI/AICommon.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/HurtboxComponent.h"

#include <cmath>
#include <algorithm>

namespace ECS
{
    void AIStateSystem::Update(EntityRegistry& registry,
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

                AIVisionComponent* vision = components.Has<AIVisionComponent>(e)
                                            ? &components.Get<AIVisionComponent>(e)
                                            : nullptr;

                AIMemoryComponent* memory = components.Has<AIMemoryComponent>(e)
                                            ? &components.Get<AIMemoryComponent>(e)
                                            : nullptr;

                AIPatrolComponent* patrol = components.Has<AIPatrolComponent>(e)
                                            ? &components.Get<AIPatrolComponent>(e)
                                            : nullptr;

                CombatStatsComponent* combat = components.Has<CombatStatsComponent>(e)
                                               ? &components.Get<CombatStatsComponent>(e)
                                               : nullptr;

                HitboxComponent* hitbox = components.Has<HitboxComponent>(e)
                                          ? &components.Get<HitboxComponent>(e)
                                          : nullptr;

                AIRangedComponent* ranged = components.Has<AIRangedComponent>(e)
                                            ? &components.Get<AIRangedComponent>(e)
                                            : nullptr;

                bool seesPlayer = false;

                if (vision)
                {
                    float dx = playerTr.x - tr.x;
                    float dy = playerTr.y - tr.y;
                    float dist2 = dx * dx + dy * dy;

                    if (dist2 <= vision->radius * vision->radius)
                        seesPlayer = true;
                }

                if (components.Has<HealthComponent>(e))
                {
                    const auto& health = components.Get<HealthComponent>(e);
                    if (!health.alive)
                    {
                        if (hitbox)
                            hitbox->active = false;
                        return;
                    }
                }

                if (combat && (combat->hurtCooldown > 0.0f || combat->invincibilityTimer > 0.0f))
                {
                    if (hitbox)
                        hitbox->active = false;
                    return;
                }

                switch (ai.state)
                {
                    case AIState::Idle:
                    {
                        if (seesPlayer)
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                        }
                        else if (memory && memory->alerted)
                        {
                            ai.state = AIState::Alerted;
                            ai.stateTimer = 0.0f;
                        }
                        else if (patrol && !patrol->waypoints.empty())
                        {
                            ai.state = AIState::Patrol;
                            ai.stateTimer = 0.0f;
                        }
                        break;
                    }

                    case AIState::Patrol:
                    {
                        if (seesPlayer)
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            break;
                        }

                        if (memory && memory->alerted)
                        {
                            ai.state = AIState::Alerted;
                            ai.stateTimer = 0.0f;
                            break;
                        }

                        break;
                    }

                    case AIState::Alerted:
                    {
                        if (seesPlayer)
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            break;
                        }

                        if (!memory || !memory->alerted)
                        {
                            ai.state = AIState::Idle;
                            ai.stateTimer = 0.0f;
                            break;
                        }

                        float dx = memory->lastKnownX - tr.x;
                        float dy = memory->lastKnownY - tr.y;

                        constexpr float X_TOLERANCE = 10.0f;
                        constexpr float Y_TOLERANCE = 24.0f;

                        if (std::abs(dx) <= X_TOLERANCE &&
                            std::abs(dy) <= Y_TOLERANCE)
                        {
                            memory->alerted = false;
                            ai.state = AIState::Idle;
                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }

                    case AIState::Chase:
                    {
                        float dx = playerTr.x - tr.x;
                        float dy = playerTr.y - tr.y;

                        float playerHalfWidth = 10.0f;
                        if (components.Has<HurtboxComponent>(player))
                        {
                            const auto& playerHurt = components.Get<HurtboxComponent>(player);
                            playerHalfWidth = playerHurt.width * 0.5f;
                        }

                        float attackReach = 40.0f;
                        if (hitbox)
                        {
                            attackReach = std::max(std::abs(hitbox->offsetX),
                                                   std::abs(hitbox->offsetX + hitbox->width));
                        }

                        const float stopDistance = attackReach + playerHalfWidth - 4.0f;
                        const float absDx = std::abs(dx);
                        const float absDy = std::abs(dy);

                        constexpr float ATTACK_VERTICAL_TOLERANCE = 48.0f;

                        const bool isRangedMonster =
                            ranged && ranged->canShoot && !ranged->projectileType.empty();

                        if (isRangedMonster)
                        {
                            if (absDx >= ranged->minRange &&
                                absDx <= ranged->maxRange &&
                                absDy <= ATTACK_VERTICAL_TOLERANCE)
                            {
                                if (ranged->cooldownTimer <= 0.0f)
                                {
                                    ai.state = AIState::RangedAttack;
                                    ai.stateTimer = 0.0f;
                                }
                                break;
                            }
                        }
                        else
                        {
                            if (absDx <= stopDistance && absDy <= ATTACK_VERTICAL_TOLERANCE)
                            {
                                if (!combat || combat->attackTimer <= 0.0f)
                                {
                                    ai.state = AIState::Attack;
                                    ai.stateTimer = 0.0f;
                                }
                                break;
                            }
                        }

                        if (!seesPlayer)
                        {
                            if (memory && memory->alerted)
                            {
                                ai.state = AIState::Alerted;
                            }
                            else
                            {
                                ai.state = AIState::Idle;
                            }

                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }

                    case AIState::Attack:
                    {
                        float dx = playerTr.x - tr.x;
                        float dy = playerTr.y - tr.y;
                        float absDx = std::abs(dx);
                        float absDy = std::abs(dy);

                        float playerHalfWidth = 10.0f;
                        if (components.Has<HurtboxComponent>(player))
                        {
                            const auto& playerHurt = components.Get<HurtboxComponent>(player);
                            playerHalfWidth = playerHurt.width * 0.5f;
                        }

                        float attackReach = 40.0f;
                        if (hitbox)
                        {
                            attackReach = std::max(std::abs(hitbox->offsetX),
                                                   std::abs(hitbox->offsetX + hitbox->width));
                        }

                        const float stopDistance = attackReach + playerHalfWidth - 4.0f;
                        constexpr float ATTACK_VERTICAL_TOLERANCE = 48.0f;

                        if (absDx > stopDistance + 4.0f ||
                            absDy > ATTACK_VERTICAL_TOLERANCE)
                        {
                            if (hitbox)
                                hitbox->active = false;

                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }

                    case AIState::RangedAttack:
                    {
                        if (!ranged || !ranged->canShoot || ranged->projectileType.empty())
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            break;
                        }

                        float dx = playerTr.x - tr.x;
                        float dy = playerTr.y - tr.y;
                        float absDx = std::abs(dx);
                        float absDy = std::abs(dy);

                        constexpr float ATTACK_VERTICAL_TOLERANCE = 48.0f;

                        if (absDx < ranged->minRange ||
                            absDx > ranged->maxRange ||
                            absDy > ATTACK_VERTICAL_TOLERANCE)
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }

                    case AIState::Block:
                    {
                        if (!components.Has<AIBlockComponent>(e))
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }

                    case AIState::Flee:
                    {
                        float dist = std::hypot(playerTr.x - tr.x, playerTr.y - tr.y);
                        if (dist > 200.0f)
                        {
                            ai.state = AIState::Idle;
                            ai.stateTimer = 0.0f;
                        }
                        break;
                    }
                }

                (void)phys;
                (void)dt;
                (void)registry;
            }
        );
    }
}