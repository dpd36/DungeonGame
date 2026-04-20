/**
 * @file AISystem.cpp
 * @brief Implementation of entity‑driven AI behavior (Idle, Patrol, Chase, Attack, Flee).
 */

#include "AISystem.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/PlayerTag.h"

#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/PlayerStateComponent.h"

#include "Game/AI/SkeletonBehaviorTree.h"

#include "Engine/Rendering/Direction.h"

#include <cmath>

namespace ECS
{
    // ------------------------------------------------------------
    // Helper: Normalize vector (dx, dy)
    // ------------------------------------------------------------
    static inline void Normalize(float& dx, float& dy)
    {
        float len = std::sqrt(dx * dx + dy * dy);
        if (len > 0.0001f)
        {
            dx /= len;
            dy /= len;
        }
        else
        {
            dx = 0.0f;
            dy = 0.0f;
        }
    }

    void AISystem::Update(EntityRegistry& registry,
                          ComponentManager& components,
                          float dt)
    {
        using namespace ECS;

        // ------------------------------------------------------------
        // Locate the player (assumes one player entity)
        // ------------------------------------------------------------
        ECS::Entity player{ ECS::INVALID_ENTITY };

        components.ForEach<PlayerTag>(
            [&](ECS::Entity e, PlayerTag&)
            {
                player = e;   // e is already an Entity, not an ID
            }
        );

        // If no player found, abort AI update
        if (player.id == ECS::INVALID_ENTITY)
            return;

        // If the player exists but is dead, do not allow enemies to chase/attack them.
        if (components.Has<HealthComponent>(player))
        {
            const auto& playerHealth = components.Get<HealthComponent>(player);
            if (!playerHealth.alive)
                return;
        }

        // Safe: player is a valid living Entity
        auto& playerTr = components.Get<TransformComponent>(player);

        // ------------------------------------------------------------
        // Process all AI entities
        // ------------------------------------------------------------
        components.ForEach<AIStateComponent>(
            [&](Entity e, AIStateComponent& ai)
            {
                // Required components
                if (!components.Has<TransformComponent>(e) ||
                    !components.Has<PhysicsComponent>(e) ||
                    !components.Has<FacingComponent>(e))
                {
                    return;
                }

                auto& tr   = components.Get<TransformComponent>(e);
                auto& phys = components.Get<PhysicsComponent>(e);
                auto& face = components.Get<FacingComponent>(e);

                ai.stateTimer += dt;

                // -----------------------------------------------------------------------------
                // MEMORY TIMERS (global, not BT-specific)
                // -----------------------------------------------------------------------------
                if (components.Has<AIMemoryComponent>(e))
                {
                    auto& memory = components.Get<AIMemoryComponent>(e);

                    if (memory.alerted && memory.timeSinceLastSeen > memory.maxMemoryTime)
                    {
                        memory.alerted = false;
                    }
                }

                // -----------------------------------------------------------------------------
                // BLOCK TIMERS (global, not BT-specific)
                // -----------------------------------------------------------------------------
                if (components.Has<AIBlockComponent>(e))
                {
                    auto& block = components.Get<AIBlockComponent>(e);

                    if (block.cooldownTimer > 0.0f)
                        block.cooldownTimer = std::max(0.0f, block.cooldownTimer - dt);

                    if (block.activeTimer > 0.0f)
                        block.activeTimer = std::max(0.0f, block.activeTimer - dt);

                    if (block.impactAnimTimer > 0.0f)
                        block.impactAnimTimer = std::max(0.0f, block.impactAnimTimer - dt);
                }

                // Optional components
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

                // ------------------------------------------------------------
                // PLAYER DETECTION + MEMORY
                // ------------------------------------------------------------
                bool seesPlayer = false;

                if (vision)
                {
                    float dx = playerTr.x - tr.x;
                    float dy = playerTr.y - tr.y;
                    float dist2 = dx * dx + dy * dy;

                    constexpr float VISION_VERTICAL_TOLERANCE = 48.0f;

                    if (dist2 <= vision->radius * vision->radius &&
                        std::abs(dy) <= VISION_VERTICAL_TOLERANCE)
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

                if (components.Has<PlayerStateComponent>(e))
                {
                    auto& state = components.Get<PlayerStateComponent>(e);

                    if (state.state == PlayerState::Knockback)
                    {
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

                        if (hitbox)
                            hitbox->active = false;

                        return;
                    }
                }

                // If the enemy is in hurt cooldown / invulnerability, do not let AI
                // overwrite knockback movement this frame.
                if (combat && (combat->hurtCooldown > 0.0f || combat->invincibilityTimer > 0.0f))
                {
                    phys.ax = 0.0f;
                    phys.ay = 0.0f;

                    if (hitbox)
                        hitbox->active = false;

                    return;
                }

                if (ai.behaviorTree == "Skeleton")
                {
                    Game::SkeletonBehaviorTree::Tick(
                        e, player, registry, components, dt
                    );
                    return;
                }

                // ------------------------------------------------------------
                // STATE MACHINE
                // ------------------------------------------------------------
                switch (ai.state)
                {
                    // --------------------------------------------------------
                    // IDLE
                    // --------------------------------------------------------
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

                    // --------------------------------------------------------
                    // PATROL
                    // --------------------------------------------------------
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

                        if (patrol && !patrol->waypoints.empty())
                        {
                            auto [localX, localY] = patrol->waypoints[patrol->current];

                            float tx = patrol->originX + localX;
                            float ty = patrol->originY + localY;

                            float dx = tx - tr.x;
                            constexpr float X_TOLERANCE = 6.0f;
                            constexpr float PATROL_ACCEL = 60.0f;

                            constexpr float PATROL_SPEED = 80.0f;

                            if (dx > X_TOLERANCE)
                            {
                                phys.vx = PATROL_SPEED;
                                face.dir = Game::Direction::East;
                                patrol->waitTimer = 0.0f;
                            }
                            else if (dx < -X_TOLERANCE)
                            {
                                phys.vx = -PATROL_SPEED;
                                face.dir = Game::Direction::West;
                                patrol->waitTimer = 0.0f;
                            }
                            else
                            {
                                phys.vx = 0.0f;

                                patrol->waitTimer += dt;
                                if (patrol->waitTimer > 1.0f)
                                {
                                    patrol->current = (patrol->current + 1) % patrol->waypoints.size();
                                    patrol->waitTimer = 0.0f;
                                }
                            }

                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }
                        break;
                    }

                    // --------------------------------------------------------
                    // ALERTED
                    // --------------------------------------------------------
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
                        constexpr float X_TOLERANCE = 10.0f;
                        constexpr float ALERTED_SPEED = 110.0f;

                        if (dx > X_TOLERANCE)
                        {
                            phys.vx = ALERTED_SPEED;
                            face.dir = Game::Direction::East;
                        }
                        else if (dx < -X_TOLERANCE)
                        {
                            phys.vx = -ALERTED_SPEED;
                            face.dir = Game::Direction::West;
                        }
                        else
                        {
                            phys.vx = 0.0f;
                        }

                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

                        if (std::abs(dx) <= X_TOLERANCE)
                        {
                            memory->alerted = false;
                            ai.state = AIState::Idle;
                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }

                    // --------------------------------------------------------
                    // CHASE
                    // --------------------------------------------------------
                    case AIState::Chase:
                    {
                        float dx = playerTr.x - tr.x;
                        float dy = playerTr.y - tr.y;
                        float dist = std::hypot(dx, dy);

                        constexpr float X_TOLERANCE = 10.0f;
                        constexpr float CHASE_SPEED = 110.0f;

                        // Compute a stop distance based on the monster's hitbox reach
                        // plus the player's hurtbox half-width.
                        float playerHalfWidth = 10.0f;
                        if (components.Has<HurtboxComponent>(player))
                        {
                            const auto& playerHurt = components.Get<HurtboxComponent>(player);
                            playerHalfWidth = playerHurt.width * 0.5f;
                        }

                        float attackReach = 40.0f; // safe fallback
                        if (hitbox)
                        {
                            attackReach = std::max(std::abs(hitbox->offsetX),
                                                std::abs(hitbox->offsetX + hitbox->width));
                        }

                        const float stopDistance = attackReach + playerHalfWidth + 1.0f;
                        const float absDx = std::abs(dx);

                        // Stop before colliding with the player.
                        // Only enter Attack if the attack cooldown has finished.
                        if (absDx <= stopDistance)
                        {
                            phys.vx = 0.0f;
                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        
                            if (!combat || combat->attackTimer <= 0.0f)
                            {
                                ai.state = AIState::Attack;
                                ai.stateTimer = 0.0f;
                            }
                        
                            break;
                        }

                        if (dx > X_TOLERANCE)
                        {
                            phys.vx = CHASE_SPEED;
                            face.dir = Game::Direction::East;
                        }
                        else if (dx < -X_TOLERANCE)
                        {
                            phys.vx = -CHASE_SPEED;
                            face.dir = Game::Direction::West;
                        }
                        else
                        {
                            phys.vx = 0.0f;
                        }

                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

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

                    // --------------------------------------------------------
                    // ATTACK
                    // --------------------------------------------------------
                    case AIState::Attack:
                    {
                        float dx = playerTr.x - tr.x;
                        float absDx = std::abs(dx);
                    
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
                    
                        const float stopDistance = attackReach + playerHalfWidth + 1.0f;
                    
                        // Allow a small forward drift during attack so the goblin can still connect
                        if (absDx > stopDistance - 2.0f)
                        {
                            phys.vx = (dx > 0 ? 1.0f : -1.0f) * 40.0f;
                        }
                        else
                        {
                            phys.vx = 0.0f;
                        }
                    
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;
                    
                        // If player moved back out of range, resume chase
                        if (absDx > stopDistance + 4.0f)
                        {
                            if (hitbox)
                                hitbox->active = false;
                    
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            break;
                        }
                    
                        break;
                    }

                    // --------------------------------------------------------
                    // BLOCK
                    // --------------------------------------------------------
                    case AIState::Block:
                    {
                        phys.vx = 0.0f;
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;
                        break;
                    }

                    // --------------------------------------------------------
                    // FLEE
                    // --------------------------------------------------------
                    case AIState::Flee:
                    {
                        float dx = tr.x - playerTr.x;
                        float dy = tr.y - playerTr.y;
                        Normalize(dx, dy);

                        phys.ax += dx * 120.0f;
                        phys.ay += dy * 120.0f;

                        face.dir = Game::Direction::FromVector(dx, dy);

                        float dist = std::hypot(playerTr.x - tr.x, playerTr.y - tr.y);
                        if (dist > 200.0f)
                        {
                            ai.state = AIState::Idle;
                            ai.stateTimer = 0.0f;
                        }

                        break;
                    }
                }
            }
        );
    }
}