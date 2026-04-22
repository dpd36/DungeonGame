/**
 * @file AISystem.cpp
 * @brief Implementation of universal entity-driven AI behavior
 *        (Dead, Knockback, Block, MeleeAttack, RangedAttack, Chase, Alerted, Patrol, Idle, Flee).
 */

#include "AISystem.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"

#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/AIJumpComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/CollisionComponent.h"

#include "Game/World/SpawnRequest.h"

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

    static bool IsSolidAtAnyLayer(const Game::TilemapCollision* collision,
                                  int worldX,
                                  int worldY)
    {
        if (!collision)
            return false;

        for (std::size_t layer = 0; layer < 3; ++layer)
        {
            if (collision->IsSolidAtWorld(layer, worldX, worldY))
            return true;
        }

        return false;
    }

    static float GetFrontFootX(const TransformComponent& tr,
                               const CollisionComponent* col,
                               Game::Direction::Type dir)
    {
        if (!col)
            return tr.x;

        const float leftEdge  = tr.x + col->offsetX;
        const float rightEdge = leftEdge + col->width;

        const bool facingRight =
        dir == Game::Direction::East ||
        dir == Game::Direction::NorthEast ||
        dir == Game::Direction::SouthEast;

        return facingRight ? rightEdge : leftEdge;
    }

    static bool IsAirMovementMode(const MovementModeComponent* movementMode)
    {
        if (!movementMode)
            return false;

        return movementMode->mode == MovementMode::Flying ||
               movementMode->mode == MovementMode::Hovering;
    }

    static bool IsPlayerAttackIncoming(Entity player,
                                       ComponentManager& components)
    {
        if (!components.Has<PlayerStateComponent>(player))
            return false;

            const auto& state = components.Get<PlayerStateComponent>(player);
            return state.state == PlayerState::Attack;
    }

    static bool IsFacingIncomingAttack(Entity self,
                                       Entity player,
                                       ComponentManager& components)
    {
        if (!components.Has<TransformComponent>(self) ||
            !components.Has<TransformComponent>(player) ||
            !components.Has<FacingComponent>(self))
        {
            return false;
        }

        const auto& selfTr   = components.Get<TransformComponent>(self);
        const auto& playerTr = components.Get<TransformComponent>(player);
        const auto& facing   = components.Get<FacingComponent>(self);

        const float dx = playerTr.x - selfTr.x;

        if (dx >= 0.0f)
        {
            return facing.dir == Game::Direction::East ||
            facing.dir == Game::Direction::NorthEast ||
            facing.dir == Game::Direction::SouthEast;
        }

        return facing.dir == Game::Direction::West ||
        facing.dir == Game::Direction::NorthWest ||
        facing.dir == Game::Direction::SouthWest;
    }

    static float ComputeStopDistance(Entity self,
                                        Entity player,
                                        ComponentManager& components)
    {
        float playerHalfWidth = 10.0f;
        if (components.Has<HurtboxComponent>(player))
        {
            const auto& playerHurt = components.Get<HurtboxComponent>(player);
            playerHalfWidth = playerHurt.width * 0.5f;
        }

        float attackReach = 40.0f;
        if (components.Has<HitboxComponent>(self))
        {
            const auto& hitbox = components.Get<HitboxComponent>(self);
            attackReach = std::max(std::abs(hitbox.offsetX),
                                   std::abs(hitbox.offsetX + hitbox.width));
        }

        return attackReach + playerHalfWidth - 6.0f;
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
                // RANGED TIMERS (global, not BT-specific)
                // -----------------------------------------------------------------------------
                if (components.Has<AIRangedComponent>(e))
                {
                    auto& ranged = components.Get<AIRangedComponent>(e);

                    if (ranged.cooldownTimer > 0.0f)
                        ranged.cooldownTimer = std::max(0.0f, ranged.cooldownTimer - dt);
                }

                // -----------------------------------------------------------------------------
                // JUMP TIMERS (global, not BT-specific)
                // -----------------------------------------------------------------------------
                if (components.Has<AIJumpComponent>(e))
                {
                    auto& jump = components.Get<AIJumpComponent>(e);

                    if (jump.cooldownTimer > 0.0f)
                        jump.cooldownTimer = std::max(0.0f, jump.cooldownTimer - dt);
                }

                // -----------------------------------------------------------------------------
                // BLOCK TIMERS (global, not BT-specific)
                // -----------------------------------------------------------------------------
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

                MovementModeComponent* movementMode =
                                            components.Has<MovementModeComponent>(e)
                                            ? &components.Get<MovementModeComponent>(e)
                                            : nullptr;
                        
                const bool isAirborneMover = IsAirMovementMode(movementMode);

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

                if (!isAirborneMover)
                {
                    TryTriggerAIJump(e, components);
                }

                // ------------------------------------------------------------
                // UNIVERSAL BLOCK ENTRY
                // ------------------------------------------------------------
                if (components.Has<AIBlockComponent>(e))
                {
                    auto& block = components.Get<AIBlockComponent>(e);

                    const float dxToPlayer = playerTr.x - tr.x;
                    const float absDxToPlayer = std::abs(dxToPlayer);
                    const float stopDistance = ComputeStopDistance(e, player, components);

                    const bool playerAttackIncoming = IsPlayerAttackIncoming(player, components);

                    if (block.canBlock &&
                        ai.state != AIState::Block &&
                        block.cooldownTimer <= 0.0f &&
                        playerAttackIncoming &&
                        IsFacingIncomingAttack(e, player, components) &&
                        absDxToPlayer <= stopDistance + 6.0f)
                    {
                        phys.vx = 0.0f;
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

                        if (hitbox)
                            hitbox->active = false;

                        ai.state = AIState::Block;
                        ai.stateTimer = 0.0f;

                        block.cooldownTimer = block.blockCooldown;
                        block.windupTimer = block.blockWindup;
                        block.activeTimer = 0.0f;
                        block.recoveryTimer = 0.0f;

                        block.inWindup = true;
                        block.inRecovery = false;
                        block.justStartedBlock = true;
                    }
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
                            float dy = ty - tr.y;
                            constexpr float X_TOLERANCE = 6.0f;
                            constexpr float Y_TOLERANCE = 6.0f;
                            constexpr float PATROL_SPEED = 80.0f;

                            if (isAirborneMover)
                            {
                                float mx = dx;
                                float my = dy;
                                Normalize(mx, my);

                                if (std::abs(dx) > X_TOLERANCE || std::abs(dy) > Y_TOLERANCE)
                                {
                                    phys.vx = mx * PATROL_SPEED;
                                    phys.vy = my * PATROL_SPEED;
                                    face.dir = Game::Direction::FromVector(mx, my);
                                    patrol->waitTimer = 0.0f;
                                }
                                else
                                {
                                    phys.vx = 0.0f;
                                    phys.vy = 0.0f;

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
                            else
                            {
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
                        float dy = memory->lastKnownY - tr.y;

                        constexpr float X_TOLERANCE = 10.0f;
                        constexpr float Y_TOLERANCE = 24.0f;
                        constexpr float ALERTED_SPEED = 110.0f;

                        if (isAirborneMover)
                        {
                            float mx = dx;
                            float my = dy;
                            Normalize(mx, my);

                            if (std::abs(dx) > X_TOLERANCE || std::abs(dy) > Y_TOLERANCE)
                            {
                                phys.vx = mx * ALERTED_SPEED;
                                phys.vy = my * ALERTED_SPEED;
                                face.dir = Game::Direction::FromVector(mx, my);
                            }
                            else
                            {
                                phys.vx = 0.0f;
                                phys.vy = 0.0f;
                            }

                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }
                        else
                        {
                            if (!phys.isGrounded)
                            {
                                // Preserve committed jump travel while airborne.
                                const bool facingRight =
                                    face.dir == Game::Direction::East ||
                                    face.dir == Game::Direction::NorthEast ||
                                    face.dir == Game::Direction::SouthEast;

                                phys.vx = facingRight ? ALERTED_SPEED : -ALERTED_SPEED;
                                phys.ax = 0.0f;
                                phys.ay = 0.0f;
                                break;
                            }

                            if (dx > X_TOLERANCE)
                            {
                                face.dir = Game::Direction::East;

                                if (CanDropFromCurrentLedge(e, components) ||
                                    !IsAtDropDownLedge(e, components) ||
                                    CanPerformForwardOrDownwardJump(e, components))
                                {
                                    phys.vx = ALERTED_SPEED;
                                }
                                else
                                {
                                    phys.vx = 0.0f;
                                }
                            }
                            else if (dx < -X_TOLERANCE)
                            {
                                face.dir = Game::Direction::West;

                                if (CanDropFromCurrentLedge(e, components) ||
                                    !IsAtDropDownLedge(e, components) ||
                                    CanPerformForwardOrDownwardJump(e, components))
                                {
                                    phys.vx = -ALERTED_SPEED;
                                }
                                else
                                {
                                    phys.vx = 0.0f;
                                }
                            }
                            else
                            {
                                phys.vx = 0.0f;
                            }

                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }

                        // Only disengage after reaching the last known position
                        // on both axes. If the target was above, keep memory active
                        // so jump logic can still fire.
                        if (std::abs(dx) <= X_TOLERANCE &&
                            std::abs(dy) <= Y_TOLERANCE)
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
                        constexpr float CHASE_SPEED = 95.0f;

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

                        const float stopDistance = attackReach + playerHalfWidth - 4.0f;
                        const float absDx = std::abs(dx);
                        const float absDy = std::abs(dy);

                        constexpr float ATTACK_VERTICAL_TOLERANCE = 48.0f;

                        AIRangedComponent* ranged =
                            components.Has<AIRangedComponent>(e)
                            ? &components.Get<AIRangedComponent>(e)
                            : nullptr;

                        const bool isRangedMonster =
                            ranged && ranged->canShoot && !ranged->projectileType.empty();

                        if (isRangedMonster)
                        {
                            if (absDx >= ranged->minRange &&
                                absDx <= ranged->maxRange &&
                                absDy <= ATTACK_VERTICAL_TOLERANCE)
                            {
                                phys.vx = 0.0f;
                                phys.ax = 0.0f;
                                phys.ay = 0.0f;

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
                            // Stop before colliding with the player.
                            // Only enter Attack if the target is close enough on both
                            // X and Y axes and the attack cooldown has finished.
                            if (absDx <= stopDistance && absDy <= ATTACK_VERTICAL_TOLERANCE)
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
                        }

                        if (isAirborneMover)
                        {
                            float mx = dx;
                            float my = dy;
                            Normalize(mx, my);

                            phys.vx = mx * CHASE_SPEED;
                            phys.vy = my * CHASE_SPEED;
                            face.dir = Game::Direction::FromVector(mx, my);

                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }
                        else
                        {
                            if (!phys.isGrounded)
                            {
                                // Preserve committed jump travel while airborne.
                                const bool facingRight =
                                    face.dir == Game::Direction::East ||
                                    face.dir == Game::Direction::NorthEast ||
                                    face.dir == Game::Direction::SouthEast;

                                phys.vx = facingRight ? CHASE_SPEED : -CHASE_SPEED;
                                phys.ax = 0.0f;
                                phys.ay = 0.0f;
                                break;
                            }

                            if (dx > X_TOLERANCE)
                            {
                                face.dir = Game::Direction::East;

                                if (CanDropFromCurrentLedge(e, components) ||
                                    !IsAtDropDownLedge(e, components) ||
                                    CanPerformForwardOrDownwardJump(e, components))
                                {
                                    phys.vx = CHASE_SPEED;
                                }
                                else
                                {
                                    phys.vx = 0.0f;
                                }
                            }
                            else if (dx < -X_TOLERANCE)
                            {
                                face.dir = Game::Direction::West;

                                if (CanDropFromCurrentLedge(e, components) ||
                                    !IsAtDropDownLedge(e, components) ||
                                    CanPerformForwardOrDownwardJump(e, components))
                                {
                                    phys.vx = -CHASE_SPEED;
                                }
                                else
                                {
                                    phys.vx = 0.0f;
                                }
                            }
                            else
                            {
                                phys.vx = 0.0f;
                            }

                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }

                        if (!seesPlayer)
                        {
                            if (memory && memory->alerted)
                            {
                                // Stay in pursuit mode while memory is active so
                                // jump logic still has a chance to advance toward
                                // the last known target position.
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
                    
                        if (isAirborneMover)
                        {
                            float mx = dx;
                            float my = dy;
                            Normalize(mx, my);

                            if (absDx > stopDistance - 2.0f || absDy > 6.0f)
                            {
                                phys.vx = mx * 40.0f;
                                phys.vy = my * 40.0f;
                                face.dir = Game::Direction::FromVector(mx, my);
                            }
                            else
                            {
                                phys.vx = 0.0f;
                                phys.vy = 0.0f;
                            }

                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }
                        else
                        {
                            // Allow a small forward drift during attack so grounded melee enemies can still connect
                            if (absDx > stopDistance - 2.0f)
                            {
                                phys.vx = (dx > 0 ? 1.0f : -1.0f) * 12.0f;
                            }
                            else
                            {
                                phys.vx = 0.0f;
                            }
                        
                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                        }
                    
                        // If player moved out of valid attack range on either axis,
                        // resume chase.
                        if (absDx > stopDistance + 4.0f ||
                            absDy > ATTACK_VERTICAL_TOLERANCE)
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
                    // RANGED ATTACK
                    // --------------------------------------------------------
                    case AIState::RangedAttack:
                    {
                        AIRangedComponent* ranged =
                            components.Has<AIRangedComponent>(e)
                            ? &components.Get<AIRangedComponent>(e)
                            : nullptr;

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

                        phys.vx = 0.0f;
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

                        face.dir = (dx >= 0.0f) ? Game::Direction::East : Game::Direction::West;

                        if (absDx < ranged->minRange ||
                            absDx > ranged->maxRange ||
                            absDy > ATTACK_VERTICAL_TOLERANCE)
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                            break;
                        }

                        // Fire once on entry to RangedAttack, then let AnimationSystem
                        // return the AI to Chase when the non-looping shoot animation ends.
                        if (ranged->cooldownTimer <= 0.0f)
                        {
                            if (TryFireProjectile(e, player, registry, components))
                            {
                                ranged->cooldownTimer = ranged->fireCooldown;
                            }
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

                        if (hitbox)
                            hitbox->active = false;

                        if (components.Has<AIBlockComponent>(e))
                        {
                            auto& block = components.Get<AIBlockComponent>(e);

                            if (block.inWindup && block.windupTimer <= 0.0f)
                            {
                                block.inWindup = false;
                                block.activeTimer = block.blockDuration;
                                block.justStartedBlock = false;
                            }
                            else if (!block.inWindup &&
                                     !block.inRecovery &&
                                     block.activeTimer <= 0.0f)
                            {
                                block.inRecovery = true;
                                block.recoveryTimer = block.blockRecovery;
                            }
                            else if (block.inRecovery &&
                                     block.recoveryTimer <= 0.0f)
                            {
                                block.inRecovery = false;
                                block.justStartedBlock = false;

                                const float dx = playerTr.x - tr.x;
                                const float absDx = std::abs(dx);
                                const float stopDistance = ComputeStopDistance(e, player, components);

                                if (absDx <= stopDistance &&
                                    (!combat || combat->attackTimer <= 0.0f))
                                {
                                    ai.state = AIState::Attack;
                                }
                                else
                                {
                                    ai.state = AIState::Chase;
                                }

                                ai.stateTimer = 0.0f;
                            }
                        }
                        else
                        {
                            ai.state = AIState::Chase;
                            ai.stateTimer = 0.0f;
                        }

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

    bool AISystem::TryFireProjectile(Entity e,
                                     Entity target,
                                     EntityRegistry& registry,
                                     ComponentManager& components)
    {
        if (!components.Has<AIRangedComponent>(e) ||
            !components.Has<TransformComponent>(e) ||
            !components.Has<FacingComponent>(e) ||
            !components.Has<EnemyTag>(e) ||
            !components.Has<TransformComponent>(target))
        {
            return false;
        }

        const auto& ranged = components.Get<AIRangedComponent>(e);
        const auto& tr = components.Get<TransformComponent>(e);
        const auto& targetTr = components.Get<TransformComponent>(target);
        const auto& enemyTag = components.Get<EnemyTag>(e);

        if (!ranged.canShoot || ranged.projectileType.empty())
            return false;

        int projectileEntityId = 0;

        // Map projectile type strings to projectile PMMMXX IDs.
        // These IDs must exist in ProjectileRegistry / entity data.
        if (ranged.projectileType == "Arrow")
            projectileEntityId = 300100;
        else if (ranged.projectileType == "Fireball")
            projectileEntityId = 300200;
        else if (ranged.projectileType == "Spit")
            projectileEntityId = 300300;
        else
            return false;

        float dx = targetTr.x - tr.x;
        float dy = targetTr.y - tr.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len <= 0.0001f)
            return false;

        dx /= len;
        dy /= len;

        constexpr float PROJECTILE_SPEED = 260.0f;
        constexpr float MUZZLE_OFFSET = 18.0f;

        if (!m_spawner)
            return false;

        Game::SpawnRequest request{};
        request.entityId = projectileEntityId;
        request.level = 0;
        request.source = Game::SpawnSource::Direct;
        request.useWorldPosition = true;
        request.worldX = tr.x + dx * MUZZLE_OFFSET;
        request.worldY = tr.y - 16.0f;
        request.velocityX = dx * PROJECTILE_SPEED;
        request.velocityY = dy * PROJECTILE_SPEED;
        request.gridX = 0;
        request.gridY = 0;

        m_spawner->QueueSpawn(request);

        (void)registry;
        (void)enemyTag;

        return true;
    }

    bool AISystem::TryTriggerAIJump(Entity e, ComponentManager& components)
    {
        if (!m_collision)
            return false;

        if (!components.Has<AIJumpComponent>(e) ||
            !components.Has<TransformComponent>(e) ||
            !components.Has<PhysicsComponent>(e) ||
            !components.Has<MovementStatsComponent>(e) ||
            !components.Has<FacingComponent>(e))
        {
            return false;
        }

        auto& jump  = components.Get<AIJumpComponent>(e);
        auto& tr    = components.Get<TransformComponent>(e);
        auto& phys  = components.Get<PhysicsComponent>(e);
        auto& move  = components.Get<MovementStatsComponent>(e);
        auto& face  = components.Get<FacingComponent>(e);

        const AIMemoryComponent* memory =
            components.Has<AIMemoryComponent>(e)
            ? &components.Get<AIMemoryComponent>(e)
            : nullptr;

        if (components.Has<MovementModeComponent>(e))
        {
            const auto& mode = components.Get<MovementModeComponent>(e);
            if (mode.mode == MovementMode::Flying ||
                mode.mode == MovementMode::Hovering)
            {
                return false;
            }
        }    

        if (!jump.canJump)
            return false;

        if (jump.cooldownTimer > 0.0f)
            return false;

        if (!phys.isGrounded)
            return false;

        if (components.Has<AIStateComponent>(e))
        {
            const auto& ai = components.Get<AIStateComponent>(e);

            if (ai.state == AIState::Attack ||
                ai.state == AIState::Block)
            {
                return false;
            }
        }

        if (components.Has<HealthComponent>(e))
        {
            const auto& health = components.Get<HealthComponent>(e);
            if (!health.alive)
                return false;
        }

        const CollisionComponent* col =
            components.Has<CollisionComponent>(e)
            ? &components.Get<CollisionComponent>(e)
            : nullptr;

        const bool facingRight =
            face.dir == Game::Direction::East ||
            face.dir == Game::Direction::NorthEast ||
            face.dir == Game::Direction::SouthEast;

        const float dirSign = facingRight ? 1.0f : -1.0f;

        const float frontFootX = GetFrontFootX(tr, col, face.dir);
        const float feetY = tr.y + 1.0f;

        // Determine whether the current target is meaningfully above us.
        float targetY = tr.y;
        if (memory && memory->alerted)
            targetY = memory->lastKnownY;

        const float targetAboveBy = tr.y - targetY;
        const bool targetIsAbove =
            targetAboveBy >= jump.minJumpUpHeight &&
            targetAboveBy <= jump.maxJumpUpHeight;

        // ---------------------------------------------------------------------
        // MODE 1: Jump up to a higher platform if the target is above.
        // ---------------------------------------------------------------------
        if (targetIsAbove)
        {
            bool foundUpwardLanding = false;

            for (int rise = static_cast<int>(jump.minJumpUpHeight);
                 rise <= static_cast<int>(jump.maxJumpUpHeight);
                 rise += 4)
            {
                for (int forward = static_cast<int>(jump.minGapWidth);
                     forward <= static_cast<int>(jump.maxGapWidth);
                     forward += 4)
                {
                    const int landingX = static_cast<int>(frontFootX + dirSign * forward);
                    const int landingY = static_cast<int>(feetY - rise);

                    // Need a solid landing surface at the higher position.
                    if (!IsSolidAtAnyLayer(m_collision, landingX, landingY))
                        continue;

                    // Need empty space in front of the monster so this is an actual
                    // upward jump opportunity, not just a wall immediately ahead.
                    const int clearanceX = static_cast<int>(frontFootX + dirSign * 4.0f);
                    if (IsSolidAtAnyLayer(m_collision, clearanceX, static_cast<int>(feetY)))
                        continue;

                    foundUpwardLanding = true;
                    break;
                }

                if (foundUpwardLanding)
                    break;
            }

            if (foundUpwardLanding)
            {
                phys.vy = -move.jumpImpulse * 0.35f;
                phys.isGrounded = false;
                jump.cooldownTimer = jump.jumpCooldown;
                return true;
            }
        }

        // ---------------------------------------------------------------------
        // MODE 2: Forward jump to a same-height or lower landing.
        // ---------------------------------------------------------------------
        const int ledgeProbeX = static_cast<int>(frontFootX + dirSign * 4.0f);
        if (IsSolidAtAnyLayer(m_collision, ledgeProbeX, static_cast<int>(feetY)))
            return false;

        bool foundForwardLanding = false;

        for (int gap = static_cast<int>(jump.minGapWidth);
             gap <= static_cast<int>(jump.maxGapWidth);
             gap += 4)
        {
            const int landingX = static_cast<int>(frontFootX + dirSign * gap);

            // Same-height landing
            if (IsSolidAtAnyLayer(m_collision, landingX, static_cast<int>(feetY)))
            {
                foundForwardLanding = true;
                break;
            }

            // Lower landing
            for (int drop = static_cast<int>(jump.minJumpDownHeight);
                 drop <= static_cast<int>(jump.maxJumpDownHeight);
                 drop += 4)
            {
                const int landingY = static_cast<int>(feetY + drop);

                if (IsSolidAtAnyLayer(m_collision, landingX, landingY))
                {
                    foundForwardLanding = true;
                    break;
                }
            }

            if (foundForwardLanding)
                break;
        }

        if (!foundForwardLanding)
            return false;

        phys.vy = -move.jumpImpulse * 0.35f;
        phys.isGrounded = false;
        jump.cooldownTimer = jump.jumpCooldown;
        return true;
    }

    bool AISystem::CanPerformForwardOrDownwardJump(Entity e, ComponentManager& components) const
    {
        if (!components.Has<AIJumpComponent>(e) ||
            !components.Has<TransformComponent>(e) ||
            !components.Has<PhysicsComponent>(e) ||
            !components.Has<FacingComponent>(e))
        {
            return false;
        }

        const auto& jump = components.Get<AIJumpComponent>(e);
        const auto& phys = components.Get<PhysicsComponent>(e);

        if (!jump.canJump || !phys.isGrounded || jump.cooldownTimer > 0.0f)
            return false;

        // IMPORTANT:
        // We DO NOT modify state here.
        // We only check if a jump WOULD be triggered.
        // So call the same detection logic WITHOUT committing the jump.

        // Easiest safe way:
        // duplicate only the detection portion (not the impulse part)

        const auto& tr   = components.Get<TransformComponent>(e);
        const auto& face = components.Get<FacingComponent>(e);

        const CollisionComponent* col =
            components.Has<CollisionComponent>(e)
            ? &components.Get<CollisionComponent>(e)
            : nullptr;

        const bool facingRight =
            face.dir == Game::Direction::East ||
            face.dir == Game::Direction::NorthEast ||
            face.dir == Game::Direction::SouthEast;

        const float dirSign = facingRight ? 1.0f : -1.0f;
        const float frontFootX = GetFrontFootX(tr, col, face.dir);
        const float feetY = tr.y + 1.0f;

        // Must be at a ledge
        const int ledgeProbeX = static_cast<int>(frontFootX + dirSign * 4.0f);
        if (IsSolidAtAnyLayer(m_collision, ledgeProbeX, static_cast<int>(feetY)))
            return false;

        // Same-height or lower landing
        for (int gap = static_cast<int>(jump.minGapWidth);
            gap <= static_cast<int>(jump.maxGapWidth);
            gap += 4)
        {
            const int landingX = static_cast<int>(frontFootX + dirSign * gap);

            // Same-height
            if (IsSolidAtAnyLayer(m_collision, landingX, static_cast<int>(feetY)))
                return true;

            // Lower landing
            for (int drop = static_cast<int>(jump.minJumpDownHeight);
                drop <= static_cast<int>(jump.maxJumpDownHeight);
                drop += 4)
            {
                const int landingY = static_cast<int>(feetY + drop);

                if (IsSolidAtAnyLayer(m_collision, landingX, landingY))
                    return true;
            }
        }

        return false;
    }

    bool AISystem::CanDropFromCurrentLedge(Entity e, ComponentManager& components) const
    {
        if (!components.Has<AIDropDownComponent>(e) ||
            !components.Has<TransformComponent>(e) ||
            !components.Has<PhysicsComponent>(e) ||
            !components.Has<FacingComponent>(e))
        {
            return false;
        }

        const auto& drop = components.Get<AIDropDownComponent>(e);
        const auto& tr   = components.Get<TransformComponent>(e);
        const auto& phys = components.Get<PhysicsComponent>(e);

        if (!drop.canDropDown)
            return false;

        if (!phys.isGrounded)
            return false;

        if (components.Has<MovementModeComponent>(e))
        {
            const auto& mode = components.Get<MovementModeComponent>(e);
            if (mode.mode == MovementMode::Flying ||
                mode.mode == MovementMode::Hovering)
            {
                return false;
            }
        }

        const AIMemoryComponent* memory =
            components.Has<AIMemoryComponent>(e)
            ? &components.Get<AIMemoryComponent>(e)
            : nullptr;

        if (!memory || !memory->alerted)
            return false;

        const float targetBelowBy = memory->lastKnownY - tr.y;
        if (targetBelowBy <= 0.0f)
            return false;

        if (!IsAtDropDownLedge(e, components))
            return false;

        // Dropdown is fallback-only: if jump traversal can solve it,
        // do NOT allow walk-off.
        if (CanPerformForwardOrDownwardJump(e, components))
            return false;

        return true;
    }

    bool AISystem::IsAtDropDownLedge(Entity e, ComponentManager& components) const
    {
        if (!m_collision)
            return false;

        if (!components.Has<TransformComponent>(e) ||
            !components.Has<FacingComponent>(e))
        {
            return false;
        }

        const auto& tr   = components.Get<TransformComponent>(e);
        const auto& face = components.Get<FacingComponent>(e);

        const CollisionComponent* col =
            components.Has<CollisionComponent>(e)
            ? &components.Get<CollisionComponent>(e)
            : nullptr;

        const float frontFootX = GetFrontFootX(tr, col, face.dir);

        const bool facingRight =
            face.dir == Game::Direction::East ||
            face.dir == Game::Direction::NorthEast ||
            face.dir == Game::Direction::SouthEast;

        const float dirSign = facingRight ? 1.0f : -1.0f;
        const float feetY = tr.y + 1.0f;

        const int ledgeProbeX = static_cast<int>(frontFootX + dirSign * 4.0f);
        return !IsSolidAtAnyLayer(m_collision, ledgeProbeX, static_cast<int>(feetY));
    }
}