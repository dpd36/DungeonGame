/**
 * ============================================================================
 * @file AIMovementSystem.cpp
 * @brief Executes AI movement and traversal behavior.
 *
 * OVERVIEW
 * --------
 * AIMovementSystem applies movement intent based on the current AI state.
 * It handles horizontal movement, jumping, drop-down navigation, and
 * airborne trajectory preservation.
 *
 * PIPELINE ROLE
 * -------------
 * Runs AFTER AICombatSystem:
 *
 *   AISense → AIState → AICombat → AIMovement
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Movement:
 *        • Patrol navigation
 *        • Chase movement
 *        • Alerted movement (toward last known position)
 *        • Flee behavior
 *
 *   - Traversal:
 *        • Gap jumping
 *        • Platform drop-down logic
 *        • Airborne trajectory preservation
 *
 * DESIGN
 * ------
 * • Applies movement intent only (ax/ay, vy)
 * • PhysicsMovementSystem performs integration
 * • CollisionSystem resolves final positions
 *
 * NOTES
 * -----
 * • This system does NOT:
 *      - Decide AI states (AIStateSystem)
 *      - Execute combat (AICombatSystem)
 *
 * • Movement must remain deterministic and frame-consistent.
 *
 * ============================================================================
 */

#include "AIMovementSystem.h"

#include "ECS/Systems/AI/AICommon.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AIJumpComponent.h"
#include "ECS/Components/AIDropDownComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/CollisionComponent.h"

#include "Engine/Rendering/Direction.h"

#include <cmath>
#include <algorithm>

namespace ECS
{
    void AIMovementSystem::Update(EntityRegistry& registry,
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
                auto& face = components.Get<FacingComponent>(e);

                AIMemoryComponent* memory = components.Has<AIMemoryComponent>(e)
                                            ? &components.Get<AIMemoryComponent>(e)
                                            : nullptr;

                AIPatrolComponent* patrol = components.Has<AIPatrolComponent>(e)
                                            ? &components.Get<AIPatrolComponent>(e)
                                            : nullptr;

                MovementModeComponent* movementMode =
                    components.Has<MovementModeComponent>(e)
                    ? &components.Get<MovementModeComponent>(e)
                    : nullptr;

                const bool isAirborneMover = AICommon::IsAirMovementMode(movementMode);

                CombatStatsComponent* combat = components.Has<CombatStatsComponent>(e)
                                               ? &components.Get<CombatStatsComponent>(e)
                                               : nullptr;

                HitboxComponent* hitbox = components.Has<HitboxComponent>(e)
                                          ? &components.Get<HitboxComponent>(e)
                                          : nullptr;

                if (components.Has<HealthComponent>(e))
                {
                    const auto& health = components.Get<HealthComponent>(e);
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

                if (!isAirborneMover)
                {
                    TryTriggerAIJump(e, components);
                }

                switch (ai.state)
                {
                    case AIState::Patrol:
                    {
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
                                AICommon::Normalize(mx, my);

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

                    case AIState::Alerted:
                    {
                        if (!memory || !memory->alerted)
                            break;

                        float dx = memory->lastKnownX - tr.x;
                        float dy = memory->lastKnownY - tr.y;

                        constexpr float X_TOLERANCE = 10.0f;
                        constexpr float Y_TOLERANCE = 24.0f;
                        constexpr float ALERTED_SPEED = 110.0f;

                        if (isAirborneMover)
                        {
                            float mx = dx;
                            float my = dy;
                            AICommon::Normalize(mx, my);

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

                        break;
                    }

                    case AIState::Chase:
                    {
                        float dx = playerTr.x - tr.x;
                        float dy = playerTr.y - tr.y;

                        constexpr float X_TOLERANCE = 10.0f;
                        constexpr float CHASE_SPEED = 95.0f;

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

                        if (absDx <= stopDistance && absDy <= ATTACK_VERTICAL_TOLERANCE)
                        {
                            phys.vx = 0.0f;
                            phys.ax = 0.0f;
                            phys.ay = 0.0f;
                            break;
                        }

                        if (isAirborneMover)
                        {
                            float mx = dx;
                            float my = dy;
                            AICommon::Normalize(mx, my);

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

                        if (isAirborneMover)
                        {
                            float mx = dx;
                            float my = dy;
                            AICommon::Normalize(mx, my);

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

                        break;
                    }

                    case AIState::RangedAttack:
                    {
                        float dx = playerTr.x - tr.x;

                        phys.vx = 0.0f;
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;

                        face.dir = (dx >= 0.0f) ? Game::Direction::East : Game::Direction::West;
                        break;
                    }

                    case AIState::Block:
                    {
                        phys.vx = 0.0f;
                        phys.ax = 0.0f;
                        phys.ay = 0.0f;
                        break;
                    }

                    case AIState::Flee:
                    {
                        float dx = tr.x - playerTr.x;
                        float dy = tr.y - playerTr.y;
                        AICommon::Normalize(dx, dy);

                        phys.ax += dx * 120.0f;
                        phys.ay += dy * 120.0f;

                        face.dir = Game::Direction::FromVector(dx, dy);
                        break;
                    }

                    default:
                        break;
                }

                (void)registry;
            }
        );
    }

    bool AIMovementSystem::TryTriggerAIJump(Entity e, ComponentManager& components)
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

        const float frontFootX = AICommon::GetFrontFootX(tr, col, face.dir);
        const float feetY = tr.y + 1.0f;

        float targetY = tr.y;
        if (memory && memory->alerted)
            targetY = memory->lastKnownY;

        const float targetAboveBy = tr.y - targetY;
        const bool targetIsAbove =
            targetAboveBy >= jump.minJumpUpHeight &&
            targetAboveBy <= jump.maxJumpUpHeight;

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

                    if (!AICommon::IsSolidAtAnyLayer(m_collision, landingX, landingY))
                        continue;

                    const int clearanceX = static_cast<int>(frontFootX + dirSign * 4.0f);
                    if (AICommon::IsSolidAtAnyLayer(m_collision, clearanceX, static_cast<int>(feetY)))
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

        const int ledgeProbeX = static_cast<int>(frontFootX + dirSign * 4.0f);
        if (AICommon::IsSolidAtAnyLayer(m_collision, ledgeProbeX, static_cast<int>(feetY)))
            return false;

        bool foundForwardLanding = false;

        for (int gap = static_cast<int>(jump.minGapWidth);
             gap <= static_cast<int>(jump.maxGapWidth);
             gap += 4)
        {
            const int landingX = static_cast<int>(frontFootX + dirSign * gap);

            if (AICommon::IsSolidAtAnyLayer(m_collision, landingX, static_cast<int>(feetY)))
            {
                foundForwardLanding = true;
                break;
            }

            for (int drop = static_cast<int>(jump.minJumpDownHeight);
                 drop <= static_cast<int>(jump.maxJumpDownHeight);
                 drop += 4)
            {
                const int landingY = static_cast<int>(feetY + drop);

                if (AICommon::IsSolidAtAnyLayer(m_collision, landingX, landingY))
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

    bool AIMovementSystem::CanPerformForwardOrDownwardJump(Entity e, ComponentManager& components) const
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
        const float frontFootX = AICommon::GetFrontFootX(tr, col, face.dir);
        const float feetY = tr.y + 1.0f;

        const int ledgeProbeX = static_cast<int>(frontFootX + dirSign * 4.0f);
        if (AICommon::IsSolidAtAnyLayer(m_collision, ledgeProbeX, static_cast<int>(feetY)))
            return false;

        for (int gap = static_cast<int>(jump.minGapWidth);
             gap <= static_cast<int>(jump.maxGapWidth);
             gap += 4)
        {
            const int landingX = static_cast<int>(frontFootX + dirSign * gap);

            if (AICommon::IsSolidAtAnyLayer(m_collision, landingX, static_cast<int>(feetY)))
                return true;

            for (int drop = static_cast<int>(jump.minJumpDownHeight);
                 drop <= static_cast<int>(jump.maxJumpDownHeight);
                 drop += 4)
            {
                const int landingY = static_cast<int>(feetY + drop);

                if (AICommon::IsSolidAtAnyLayer(m_collision, landingX, landingY))
                    return true;
            }
        }

        return false;
    }

    bool AIMovementSystem::CanDropFromCurrentLedge(Entity e, ComponentManager& components) const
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

        if (CanPerformForwardOrDownwardJump(e, components))
            return false;

        return true;
    }

    bool AIMovementSystem::IsAtDropDownLedge(Entity e, ComponentManager& components) const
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

        const float frontFootX = AICommon::GetFrontFootX(tr, col, face.dir);

        const bool facingRight =
            face.dir == Game::Direction::East ||
            face.dir == Game::Direction::NorthEast ||
            face.dir == Game::Direction::SouthEast;

        const float dirSign = facingRight ? 1.0f : -1.0f;
        const float feetY = tr.y + 1.0f;

        const int ledgeProbeX = static_cast<int>(frontFootX + dirSign * 4.0f);
        return !AICommon::IsSolidAtAnyLayer(m_collision, ledgeProbeX, static_cast<int>(feetY));
    }
}