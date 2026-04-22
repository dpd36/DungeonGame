/**
 * ============================================================================
 * @file AICombatSystem.cpp
 * @brief Executes AI combat behavior (melee, ranged, block).
 *
 * OVERVIEW
 * --------
 * AICombatSystem performs all combat-related execution based on the current
 * AI state. It activates hitboxes, handles ranged attacks, and manages
 * block behavior including timing and recovery.
 *
 * PIPELINE ROLE
 * -------------
 * Runs AFTER AIStateSystem:
 *
 *   AISense → AIState → AICombat → AIMovement
 *
 * RESPONSIBILITIES
 * ----------------
 *   - Melee:
 *        • Activates/deactivates hitboxes
 *        • Handles attack timing windows
 *
 *   - Ranged:
 *        • Spawns projectiles
 *        • Manages cooldown timers
 *
 *   - Block:
 *        • Handles windup → active → recovery phases
 *        • Manages block timers and flags
 *
 * DESIGN
 * ------
 * • Executes actions, does not decide them
 * • Fully driven by AIStateComponent
 * • All timing handled deterministically
 *
 * NOTES
 * -----
 * • This system does NOT:
 *      - Decide when to attack (AIStateSystem does that)
 *      - Move entities (AIMovementSystem handles that)
 *
 * ============================================================================
 */

#include "AICombatSystem.h"

#include "ECS/Systems/AI/AICommon.h"

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HurtboxComponent.h"

#include "Game/World/SpawnRequest.h"

#include "Engine/Rendering/Direction.h"

#include <cmath>

namespace ECS
{
    void AICombatSystem::Update(EntityRegistry& registry,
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

                // ------------------------------------------------------------
                // UNIVERSAL BLOCK ENTRY
                // ------------------------------------------------------------
                if (components.Has<AIBlockComponent>(e))
                {
                    auto& block = components.Get<AIBlockComponent>(e);

                    const float dxToPlayer = playerTr.x - tr.x;
                    const float absDxToPlayer = std::abs(dxToPlayer);
                    const float stopDistance = AICommon::ComputeStopDistance(e, player, components);

                    const bool playerAttackIncoming =
                        AICommon::IsPlayerAttackIncoming(player, components);

                    if (block.canBlock &&
                        ai.state != AIState::Block &&
                        block.cooldownTimer <= 0.0f &&
                        playerAttackIncoming &&
                        AICommon::IsFacingIncomingAttack(e, player, components) &&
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

                switch (ai.state)
                {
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

                        // Out of valid attack range -> resume chase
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

                        if (ranged->cooldownTimer <= 0.0f)
                        {
                            if (TryFireProjectile(e, player, registry, components))
                            {
                                ranged->cooldownTimer = ranged->fireCooldown;
                            }
                        }

                        break;
                    }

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
                                const float stopDistance = AICommon::ComputeStopDistance(e, player, components);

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

                    default:
                        break;
                }

                (void)dt;
            }
        );
    }

    bool AICombatSystem::TryFireProjectile(Entity e,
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

        const auto& ranged   = components.Get<AIRangedComponent>(e);
        const auto& tr       = components.Get<TransformComponent>(e);
        const auto& targetTr = components.Get<TransformComponent>(target);
        const auto& enemyTag = components.Get<EnemyTag>(e);

        if (!ranged.canShoot || ranged.projectileType.empty())
            return false;

        int projectileEntityId = 0;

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
        constexpr float MUZZLE_OFFSET    = 18.0f;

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
}