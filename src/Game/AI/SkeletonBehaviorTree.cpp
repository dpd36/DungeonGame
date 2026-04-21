#include "SkeletonBehaviorTree.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/PlayerStateComponent.h"

#include "Game/World/Random.h"

#include "Engine/Rendering/Direction.h"

#include <cmath>
#include <algorithm>

namespace Game
{
    namespace SkeletonBehaviorTree
    {
        static void ApplyShieldContactBox(ECS::Entity self, ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::AIBlockComponent>(self) ||
                !c.Has<ECS::HurtboxComponent>(self) ||
                !c.Has<ECS::FacingComponent>(self))
            {
                return;
            }

            auto& block   = c.Get<ECS::AIBlockComponent>(self);
            auto& hurtbox = c.Get<ECS::HurtboxComponent>(self);
            const auto& facing = c.Get<ECS::FacingComponent>(self);

            if (!block.shieldContactAdjusted)
            {
                block.originalHurtboxOffsetX = hurtbox.offsetX;
                block.originalHurtboxOffsetY = hurtbox.offsetY;
                block.originalHurtboxWidth   = hurtbox.width;
                block.originalHurtboxHeight  = hurtbox.height;
                block.shieldContactAdjusted  = true;
            }

            // Tiny vertical shield strip during ACTIVE block only.
            hurtbox.width  = 8.0f;
            hurtbox.height = 18.0f;
            hurtbox.offsetY = -12.0f;

            const bool facingRight =
                facing.dir == Game::Direction::East ||
                facing.dir == Game::Direction::NorthEast ||
                facing.dir == Game::Direction::SouthEast;

            if (facingRight)
            {
                // Small strip near the shield face on east-facing block
                hurtbox.offsetX = 6.0f;
            }
            else
            {
                // Mirrored strip for west-facing block
                hurtbox.offsetX = -14.0f;
            }
        }

        static void RestoreShieldContactBox(ECS::Entity self, ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::AIBlockComponent>(self) ||
                !c.Has<ECS::HurtboxComponent>(self))
            {
                return;
            }

            auto& block   = c.Get<ECS::AIBlockComponent>(self);
            auto& hurtbox = c.Get<ECS::HurtboxComponent>(self);

            if (!block.shieldContactAdjusted)
                return;

            hurtbox.offsetX = block.originalHurtboxOffsetX;
            hurtbox.offsetY = block.originalHurtboxOffsetY;
            hurtbox.width   = block.originalHurtboxWidth;
            hurtbox.height  = block.originalHurtboxHeight;

            block.shieldContactAdjusted = false;
        }

        static bool DeadNode(ECS::Entity self, ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::HealthComponent>(self))
                return false;

            auto& health = c.Get<ECS::HealthComponent>(self);
            if (health.alive)
                return false;

            RestoreShieldContactBox(self, c);

            auto& phys = c.Get<ECS::PhysicsComponent>(self);
            phys.vx = 0.0f;
            phys.ax = 0.0f;
            phys.ay = 0.0f;

            if (c.Has<ECS::HitboxComponent>(self))
                c.Get<ECS::HitboxComponent>(self).active = false;

            return true;
        }

        static bool KnockbackNode(ECS::Entity self, ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::CombatStatsComponent>(self))
                return false;

            auto& combat = c.Get<ECS::CombatStatsComponent>(self);
            if (combat.hurtCooldown <= 0.0f && combat.invincibilityTimer <= 0.0f)
                return false;

            RestoreShieldContactBox(self, c);

            auto& phys = c.Get<ECS::PhysicsComponent>(self);
            phys.ax = 0.0f;
            phys.ay = 0.0f;

            if (c.Has<ECS::HitboxComponent>(self))
                c.Get<ECS::HitboxComponent>(self).active = false;

            return true;
        }

        static bool CanSeePlayer(ECS::Entity self,
                                 ECS::Entity player,
                                 ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::AIVisionComponent>(self))
                return false;

            auto& selfTr   = c.Get<ECS::TransformComponent>(self);
            auto& playerTr = c.Get<ECS::TransformComponent>(player);
            auto& vision   = c.Get<ECS::AIVisionComponent>(self);

            float dx = playerTr.x - selfTr.x;
            float dy = playerTr.y - selfTr.y;
            float dist2 = dx * dx + dy * dy;

            constexpr float VISION_VERTICAL_TOLERANCE = 48.0f;

            if (dist2 <= vision.radius * vision.radius &&
                std::abs(dy) <= VISION_VERTICAL_TOLERANCE)
            {
                vision.loseSightTimer = 0.0f;

                if (c.Has<ECS::AITargetComponent>(self))
                    c.Get<ECS::AITargetComponent>(self).target = player.id;

                if (c.Has<ECS::AIMemoryComponent>(self))
                {
                    auto& memory = c.Get<ECS::AIMemoryComponent>(self);
                    memory.alerted = true;
                    memory.lastKnownX = playerTr.x;
                    memory.lastKnownY = playerTr.y;
                    memory.timeSinceLastSeen = 0.0f;
                }

                return true;
            }

            return false;
        }

        static float ComputeStopDistance(ECS::Entity self,
                                         ECS::Entity player,
                                         ECS::ComponentManager& c)
        {
            float playerHalfWidth = 10.0f;
            if (c.Has<ECS::HurtboxComponent>(player))
            {
                const auto& playerHurt = c.Get<ECS::HurtboxComponent>(player);
                playerHalfWidth = playerHurt.width * 0.5f;
            }

            float attackReach = 40.0f;
            if (c.Has<ECS::HitboxComponent>(self))
            {
                const auto& hitbox = c.Get<ECS::HitboxComponent>(self);
                attackReach = std::max(std::abs(hitbox.offsetX),
                                       std::abs(hitbox.offsetX + hitbox.width));
            }

            return attackReach + playerHalfWidth - 6.0f;
        }

        static bool IsPlayerAttackIncoming(ECS::Entity player,
                                           ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::PlayerStateComponent>(player))
                return false;

            const auto& state = c.Get<ECS::PlayerStateComponent>(player);

            // React to the player's attack state itself, not only the narrow
            // hitbox-active window, so Skeleton can raise its shield during
            // attack startup while already in melee range.
            return state.state == ECS::PlayerState::Attack;
        }

        static bool IsFacingIncomingAttack(ECS::Entity self,
                                           ECS::Entity player,
                                           ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::TransformComponent>(self) ||
                !c.Has<ECS::TransformComponent>(player) ||
                !c.Has<ECS::FacingComponent>(self))
            {
                return false;
            }

            const auto& selfTr = c.Get<ECS::TransformComponent>(self);
            const auto& playerTr = c.Get<ECS::TransformComponent>(player);
            const auto& facing = c.Get<ECS::FacingComponent>(self);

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

        static bool BlockNode(ECS::Entity self,
                              ECS::Entity player,
                              ECS::ComponentManager& c)
        {
            if (!c.Has<ECS::AIBlockComponent>(self))
                return false;

            auto& ai = c.Get<ECS::AIStateComponent>(self);
            auto& phys = c.Get<ECS::PhysicsComponent>(self);
            auto& block = c.Get<ECS::AIBlockComponent>(self);

            if (!block.canBlock)
                return false;

            if (ai.state == ECS::AIState::Block)
            {
                phys.vx = 0.0f;
                phys.ax = 0.0f;
                phys.ay = 0.0f;

                if (block.inWindup || block.inRecovery)
                {
                    RestoreShieldContactBox(self, c);
                }

                if (c.Has<ECS::HitboxComponent>(self))
                    c.Get<ECS::HitboxComponent>(self).active = false;

                if (block.inWindup && block.windupTimer <= 0.0f)
                {
                    block.inWindup = false;
                    block.activeTimer = block.blockDuration;
                    block.justStartedBlock = false;

                    ApplyShieldContactBox(self, c);
                    return true;
                }

                    ApplyShieldContactBox(self, c);
                    return true;
                }

                if (!block.inWindup &&
                    !block.inRecovery &&
                    block.activeTimer <= 0.0f)
                {
                    RestoreShieldContactBox(self, c);

                    block.inRecovery = true;
                    block.recoveryTimer = block.blockRecovery;
                    return true;
                }

                // Recovery finished -> choose next state.
                if (block.inRecovery && block.recoveryTimer <= 0.0f)
                {
                    block.inRecovery = false;
                    block.justStartedBlock = false;
                    RestoreShieldContactBox(self, c);

                    const float dx = c.Get<ECS::TransformComponent>(player).x - c.Get<ECS::TransformComponent>(self).x;
                    const float absDx = std::abs(dx);
                    const float stopDistance = ComputeStopDistance(self, player, c);

                    ECS::CombatStatsComponent* combat =
                        c.Has<ECS::CombatStatsComponent>(self)
                        ? &c.Get<ECS::CombatStatsComponent>(self)
                        : nullptr;

                    if (absDx <= stopDistance && (!combat || combat->attackTimer <= 0.0f))
                    {
                        ai.state = ECS::AIState::Attack;
                    }
                    else
                    {
                        ai.state = ECS::AIState::Chase;
                    }

                    ai.stateTimer = 0.0f;
                }

                return true;
            }

            if (block.cooldownTimer > 0.0f)
                return false;

            if (!IsPlayerAttackIncoming(player, c))
                return false;

            if (!IsFacingIncomingAttack(self, player, c))
                return false;

            const float dx = c.Get<ECS::TransformComponent>(player).x - c.Get<ECS::TransformComponent>(self).x;
            const float absDx = std::abs(dx);
            const float stopDistance = ComputeStopDistance(self, player, c);

            // Only allow shield raise if the Skeleton is already within its own
            // melee attack range of the player.
            if (absDx > stopDistance)
                return false;

            if (!Random::Chance(block.blockChance))
                return false;

            phys.vx = 0.0f;
            phys.ax = 0.0f;
            phys.ay = 0.0f;

            if (c.Has<ECS::HitboxComponent>(self))
                c.Get<ECS::HitboxComponent>(self).active = false;

            RestoreShieldContactBox(self, c);

            ai.state = ECS::AIState::Block;
            ai.stateTimer = 0.0f;

            block.cooldownTimer = block.blockCooldown;
            block.windupTimer = block.blockWindup;
            block.activeTimer = 0.0f;
            block.recoveryTimer = 0.0f;

            block.inWindup = true;
            block.inRecovery = false;
            block.justStartedBlock = true;

            return true;
        }

        static bool AttackNode(ECS::Entity self,
                               ECS::Entity player,
                               ECS::ComponentManager& c)
        {
            auto& ai     = c.Get<ECS::AIStateComponent>(self);
            auto& tr     = c.Get<ECS::TransformComponent>(self);
            auto& phys   = c.Get<ECS::PhysicsComponent>(self);
            auto& facing = c.Get<ECS::FacingComponent>(self);

            ECS::CombatStatsComponent* combat =
                c.Has<ECS::CombatStatsComponent>(self) ? &c.Get<ECS::CombatStatsComponent>(self) : nullptr;

            float dx = c.Get<ECS::TransformComponent>(player).x - tr.x;
            float dy = c.Get<ECS::TransformComponent>(player).y - tr.y;
            float absDx = std::abs(dx);
            float absDy = std::abs(dy);
            const float stopDistance = ComputeStopDistance(self, player, c);

            constexpr float ATTACK_VERTICAL_TOLERANCE = 48.0f;

            // If already attacking, keep attack behavior authoritative only while
            // the player remains in valid melee range on both axes.
            if (ai.state == ECS::AIState::Attack)
            {
                if (absDx > stopDistance + 4.0f ||
                    absDy > ATTACK_VERTICAL_TOLERANCE)
                {
                    if (c.Has<ECS::HitboxComponent>(self))
                        c.Get<ECS::HitboxComponent>(self).active = false;

                    ai.state = ECS::AIState::Chase;
                    ai.stateTimer = 0.0f;
                    return false;
                }

                if (absDx > stopDistance - 2.0f)
                    phys.vx = (dx > 0 ? 1.0f : -1.0f) * 12.0f;
                else
                    phys.vx = 0.0f;

                phys.ax = 0.0f;
                phys.ay = 0.0f;
                return true;
            }

            // Enter attack only if in range on both X and Y axes and cooldown is ready.
            if (absDx <= stopDistance &&
                absDy <= ATTACK_VERTICAL_TOLERANCE &&
                (!combat || combat->attackTimer <= 0.0f))
            {
                phys.vx = 0.0f;
                phys.ax = 0.0f;
                phys.ay = 0.0f;

                facing.dir = (dx >= 0.0f) ? Game::Direction::East : Game::Direction::West;

                ai.state = ECS::AIState::Attack;
                ai.stateTimer = 0.0f;
                return true;
            }

            return false;
        }

        static bool ChaseNode(ECS::Entity self,
                              ECS::Entity player,
                              ECS::ComponentManager& c)
        {
            const bool seesPlayer = CanSeePlayer(self, player, c);

            ECS::AIMemoryComponent* memory =
                c.Has<ECS::AIMemoryComponent>(self) ? &c.Get<ECS::AIMemoryComponent>(self) : nullptr;

            if (!seesPlayer && (!memory || !memory->alerted))
                return false;

            auto& ai     = c.Get<ECS::AIStateComponent>(self);
            auto& tr     = c.Get<ECS::TransformComponent>(self);
            auto& phys   = c.Get<ECS::PhysicsComponent>(self);
            auto& facing = c.Get<ECS::FacingComponent>(self);

            float targetX = c.Get<ECS::TransformComponent>(player).x;
            float targetY = c.Get<ECS::TransformComponent>(player).y;

            if (!seesPlayer && memory && memory->alerted)
            {
                targetX = memory->lastKnownX;
                targetY = memory->lastKnownY;
            }

            float dx = targetX - tr.x;
            float dy = targetY - tr.y;
            float absDx = std::abs(dx);
            float absDy = std::abs(dy);
            const float stopDistance = ComputeStopDistance(self, player, c);

            constexpr float X_TOLERANCE = 10.0f;
            constexpr float Y_TOLERANCE = 24.0f;
            constexpr float CHASE_SPEED = 95.0f;

            if (absDx <= stopDistance)
            {
                phys.vx = 0.0f;
                phys.ax = 0.0f;
                phys.ay = 0.0f;

                if (!seesPlayer && memory)
                {
                    // Only clear memory once the Skeleton has actually reached
                    // the last known position on both axes.
                    if (absDy <= Y_TOLERANCE)
                    {
                        memory->alerted = false;
                        ai.state = ECS::AIState::Idle;
                    }
                    else
                    {
                        ai.state = ECS::AIState::Chase;
                    }
                }
                else
                {
                    ai.state = ECS::AIState::Chase;
                }

                return true;
            }

            bool isAirborneMover = false;
            if (c.Has<ECS::MovementModeComponent>(self))
            {
                const auto& mode = c.Get<ECS::MovementModeComponent>(self);
                isAirborneMover =
                    mode.mode == ECS::MovementMode::Flying ||
                    mode.mode == ECS::MovementMode::Hovering;
            }

            if (isAirborneMover)
            {
                float mx = dx;
                float my = dy;

                float len = std::sqrt(mx * mx + my * my);
                if (len > 0.001f)
                {
                    mx /= len;
                    my /= len;
                }
                else
                {
                    mx = 0.0f;
                    my = 0.0f;
                }

                if (absDx <= X_TOLERANCE && absDy <= Y_TOLERANCE)
                {
                    phys.vx = 0.0f;
                    phys.vy = 0.0f;
                }
                else
                {
                    phys.vx = mx * CHASE_SPEED;
                    phys.vy = my * CHASE_SPEED;
                    facing.dir = Game::Direction::FromVector(mx, my);
                }
            }
            else
            {
                if (dx > X_TOLERANCE)
                {
                    phys.vx = CHASE_SPEED;
                    facing.dir = Game::Direction::East;
                }
                else if (dx < -X_TOLERANCE)
                {
                    phys.vx = -CHASE_SPEED;
                    facing.dir = Game::Direction::West;
                }
                else
                {
                    phys.vx = 0.0f;
                }
            }

            phys.ax = 0.0f;
            phys.ay = 0.0f;
            ai.state = ECS::AIState::Chase;
            return true;
        }

        static bool PatrolOrIdleNode(ECS::Entity self,
                                     ECS::ComponentManager& c,
                                     float dt)
        {
            auto& ai     = c.Get<ECS::AIStateComponent>(self);
            auto& tr     = c.Get<ECS::TransformComponent>(self);
            auto& phys   = c.Get<ECS::PhysicsComponent>(self);
            auto& facing = c.Get<ECS::FacingComponent>(self);

            if (c.Has<ECS::AIMemoryComponent>(self))
            {
                const auto& memory = c.Get<ECS::AIMemoryComponent>(self);
                if (memory.alerted)
                {
                    ai.state = ECS::AIState::Chase;
                    return false;
                }
            }

            if (!c.Has<ECS::AIPatrolComponent>(self))
            {
                ai.state = ECS::AIState::Idle;
                phys.vx = 0.0f;
                phys.ax = 0.0f;
                phys.ay = 0.0f;
                return true;
            }

            auto& patrol = c.Get<ECS::AIPatrolComponent>(self);

            if (!patrol.originInitialized)
            {
                patrol.originX = tr.x;
                patrol.originY = tr.y;
                patrol.originInitialized = true;
            }

            if (patrol.waypoints.empty())
            {
                ai.state = ECS::AIState::Idle;
                phys.vx = 0.0f;
                phys.ax = 0.0f;
                phys.ay = 0.0f;
                return true;
            }

            auto [localX, localY] = patrol.waypoints[patrol.current];
            const float tx = patrol.originX + localX;
            const float dx = tx - tr.x;

            constexpr float X_TOLERANCE = 6.0f;
            constexpr float PATROL_SPEED = 80.0f;

            if (dx > X_TOLERANCE)
            {
                phys.vx = PATROL_SPEED;
                facing.dir = Game::Direction::East;
            }
            else if (dx < -X_TOLERANCE)
            {
                phys.vx = -PATROL_SPEED;
                facing.dir = Game::Direction::West;
            }
            else
            {
                phys.vx = 0.0f;
                patrol.waitTimer += dt;
                if (patrol.waitTimer > 2.0f)
                {
                    patrol.current = (patrol.current + 1) % patrol.waypoints.size();
                    patrol.waitTimer = 0.0f;
                }
            }

            phys.ax = 0.0f;
            phys.ay = 0.0f;
            ai.state = ECS::AIState::Patrol;
            return true;
        }

        bool Tick(ECS::Entity self,
                  ECS::Entity player,
                  ECS::EntityRegistry&,
                  ECS::ComponentManager& c,
                  float dt)
        {
            // Root selector:
            // Dead -> Knockback -> Block -> Attack -> Chase -> Patrol/Idle
            if (DeadNode(self, c))                 return true;
            if (KnockbackNode(self, c))            return true;
            if (BlockNode(self, player, c))    return true;
            if (AttackNode(self, player, c))       return true;
            if (ChaseNode(self, player, c))        return true;
            if (PatrolOrIdleNode(self, c, dt))     return true;
            return true;
        }
    }
}