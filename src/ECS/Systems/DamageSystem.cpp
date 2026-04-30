/**
 * @file DamageSystem.cpp
 * @brief Applies damage events: knockback, Hurt state, invulnerability.
 *
 * Responsibilities (industry-standard ECS):
 *   - Apply incoming damage
 *   - Apply knockback
 *   - Apply invulnerability timers
 *   - Trigger Hurt state (if applicable)
 *   - Mark entity as Dead (health.alive = false)
 *
 * NOT RESPONSIBLE FOR:
 *   - Choosing death animations
 *   - Freezing frames
 *   - Spawning corpse entities
 *   - Destroying entities
 *   - Sprite manipulation of any kind
 *
 * These responsibilities are handled by:
 *   - AnimationSelectionSystem (chooses death animation)
 *   - AnimationSystem (detects animation completion)
 *   - CorpseSystem (spawns corpse + destroys entity)
 */

#include "DamageSystem.h"

#include "ECS/Components/DamageEventComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/SoundComponent.h"

#include "Engine/Rendering/Direction.h"
#include "Engine/Core/Logging/Log.h"

#include "Game/Debug/DebugContext.h"

static bool IsHitFromFront(ECS::Entity target,
                           ECS::Entity source,
                           ECS::ComponentManager& components)
{
    if (!components.Has<ECS::TransformComponent>(target) ||
        !components.Has<ECS::TransformComponent>(source) ||
        !components.Has<ECS::FacingComponent>(target))
    {
        return false;
    }

    const auto& targetTr = components.Get<ECS::TransformComponent>(target);
    const auto& sourceTr = components.Get<ECS::TransformComponent>(source);
    const auto& facing   = components.Get<ECS::FacingComponent>(target);

    float dx = sourceTr.x - targetTr.x;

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

namespace ECS
{
    void DamageSystem::Update(EntityRegistry& registry,
                              ComponentManager& components,
                              float dt)
    {
        // ------------------------------------------------------------
// DEBUG: Global no-damage override
// ------------------------------------------------------------
// nodamage
if (DebugContext::debugEnabled && DebugContext::noDamage)
{
    components.ForEach<DamageEventComponent>(
        [&](Entity e, DamageEventComponent&)
        {
            components.Remove<DamageEventComponent>(e);
        }
    );
    return;
}

   components.ForEach<DamageEventComponent>(
            [&](Entity e, DamageEventComponent& evt)
            {
                // Must have these components to process damage
                if (!components.Has<HealthComponent>(e) ||
                    !components.Has<CombatStatsComponent>(e) ||
                    !components.Has<PhysicsComponent>(e))
                {
                    components.Remove<DamageEventComponent>(e);
                    return;
                }

                auto& health = components.Get<HealthComponent>(e);
                auto& stats  = components.Get<CombatStatsComponent>(e);
                auto& phys   = components.Get<PhysicsComponent>(e);

                // -----------------------------------------------------------------
                // INVINCIBILITY CHECK
                // -----------------------------------------------------------------
                if (stats.invincibilityTimer > 0.0f)
                {
                    components.Remove<DamageEventComponent>(e);
                    return;
                }

                // -----------------------------------------------------------------
                // BLOCK CHECK
                // -----------------------------------------------------------------
                if (components.Has<AIBlockComponent>(e) &&
                    components.Has<AIStateComponent>(e))
                {
                    auto& block = components.Get<AIBlockComponent>(e);
                    auto& ai    = components.Get<AIStateComponent>(e);

                    const bool shieldVisiblyUp =
                        block.canBlock &&
                        ai.state == AIState::Block &&
                        !block.inWindup;

                    if (shieldVisiblyUp)
                    {
                        if (IsHitFromFront(e, evt.source, components))
                        {
                            if (m_requestHitstop)
                            {
                                m_requestHitstop(0.2f);
                            }

                            if (components.Has<HitboxComponent>(evt.source))
                            {
                                auto& sourceHitbox = components.Get<HitboxComponent>(evt.source);
                                sourceHitbox.active = false;
                                sourceHitbox.blockedThisSwing = true;
                            }

                            components.Remove<DamageEventComponent>(e);
                            return;
                        }
                    }
                }


                // -----------------------------------------------------------------
                // DEBUG: godmode protects only the player.
                // This keeps enemy damage normal while testing player safety.
                // -----------------------------------------------------------------
                if (DebugContext::debugEnabled &&
                    DebugContext::godmode &&
                    components.Has<PlayerTag>(e))
                {
                     if (components.Has<HitboxComponent>(evt.source))
                {
                    auto& sourceHitbox = components.Get<HitboxComponent>(evt.source);
                    sourceHitbox.active = false;
                     sourceHitbox.blockedThisSwing = true;
                 }
                    components.Remove<DamageEventComponent>(e);
                    return;
                }

                                // -----------------------------------------------------------------
                // DEBUG: godmode protects only the player.
                // This consumes the damage event without changing combat hitbox state.
                // -----------------------------------------------------------------
                if (DebugContext::debugEnabled &&
                    DebugContext::godmode &&
                    components.Has<PlayerTag>(e))
                {
                    components.Remove<DamageEventComponent>(e);
                    return;
                }
                // -----------------------------------------------------------------
                // APPLY DAMAGE
                // -----------------------------------------------------------------
                health.current -= evt.damage;

                
                if (health.current > 0)
                {
                    Log::Info("damage", "Entity %d took %.1f damage (HP: %d/%d)",
                              e.id, evt.damage, health.current, health.maxHP);
                }
                else
                {
                    Log::Info("damage", "Entity %d took %.1f damage and died",
                              e.id, evt.damage);
                }
                
                if (components.Has<SoundComponent>(e))
                    components.Get<SoundComponent>(e).requestHit = true;
                
               

               
                // -----------------------------------------------------------------
                // DEATH CHECK (DamageSystem does NOT destroy or animate)
                // -----------------------------------------------------------------
                if (health.current <= 0)
                {
                    health.current = 0;
                
                    if (health.alive)
                    {
                        health.alive = false;
                        health.justDied = true;

                        if (components.Has<SoundComponent>(e))
                            components.Get<SoundComponent>(e).requestDeath = true;
                
                        if (components.Has<PlayerTag>(e) &&
                            components.Has<PlayerStateComponent>(e))
                        {
                            auto& state = components.Get<PlayerStateComponent>(e);
                            state.previousState = state.state;
                            state.state = PlayerState::Dead;
                            state.stateTimer = 0.0f;

                            if (components.Has<FacingComponent>(e))
                            {
                                auto& face = components.Get<FacingComponent>(e);

                                using D = Game::Direction::Type;
                                switch (face.dir)
                                {
                                    case D::NorthEast:
                                    case D::East:
                                    case D::SouthEast:
                                        face.dir = D::East;
                                        break;

                                    case D::NorthWest:
                                    case D::West:
                                    case D::SouthWest:
                                        face.dir = D::West;
                                        break;

                                    default:
                                        face.dir = D::East;
                                        break;
                                }

                                face.previousDir = face.dir;
                                face.justChangedDirection = false;
                                face.turnTimer = 0.0f;

                                state.deathFacing = face.dir;
                            }
                            else
                            {
                                state.deathFacing = Game::Direction::East;
                            }
                        }

                        if (components.Has<HurtboxComponent>(e))
                        {
                            components.Remove<HurtboxComponent>(e);
                        }

                        if (components.Has<HitboxComponent>(e))
                        {
                            components.Remove<HitboxComponent>(e);
                        }

                        if (components.Has<CollisionComponent>(e))
                        {
                            auto& collision = components.Get<CollisionComponent>(e);
                            collision.isSolid = false;
                        }

                        if (components.Has<PhysicsComponent>(e))
                        {
                            auto& phys = components.Get<PhysicsComponent>(e);

                            bool shouldFallOnDeath = false;

                            if (components.Has<EnemyTag>(e))
                            {
                                shouldFallOnDeath = !phys.isGrounded;

                                if (components.Has<MovementModeComponent>(e))
                                {
                                    auto& mode = components.Get<MovementModeComponent>(e);

                                    if (mode.mode == MovementMode::Flying ||
                                        mode.mode == MovementMode::Hovering)
                                    {
                                        mode.mode = MovementMode::Grounded;
                                        shouldFallOnDeath = true;
                                    }
                                }
                            }

                            phys.vx = 0.0f;
                            phys.ax = 0.0f;
                            phys.ay = 0.0f;

                            if (shouldFallOnDeath)
                            {
                                // Let airborne enemies drop to the nearest platform/ground
                                // before the corpse finalizes.
                                if (phys.vy < 0.0f)
                                    phys.vy = 0.0f;

                                phys.gravityEnabled = true;
                                phys.isGrounded = false;
                            }
                            else
                            {
                                phys.vy = 0.0f;
                                phys.gravityEnabled = false;
                                phys.isGrounded = true;
                            }
                        }
                    }
                
                    components.Remove<DamageEventComponent>(e);
                    return;
                }

                // -----------------------------------------------------------------
                // APPLY KNOCKBACK
                // -----------------------------------------------------------------
                phys.vx = evt.knockbackX;
                phys.vy = evt.knockbackY;

                // Prevent weird launches from combat knockback
                if (phys.vy < -80.0f)
                    phys.vy = -80.0f;

                // -----------------------------------------------------------------
                // APPLY COMBAT INVINCIBILITY + HURT COOLDOWN
                // -----------------------------------------------------------------
                stats.invincibilityTimer = stats.invincibilityDuration;
                stats.hurtCooldown       = stats.hurtCooldownDuration;

                // -----------------------------------------------------------------
                // DISABLE HURTBOX DURING INVULNERABILITY
                // -----------------------------------------------------------------
                if (components.Has<HurtboxComponent>(e))
                {
                    auto& hurtbox = components.Get<HurtboxComponent>(e);
                    hurtbox.active = false;
                    hurtbox.disableTimer = stats.hurtCooldownDuration;                }

                // -----------------------------------------------------------------
                // PLAYERSTATE HURT LOGIC
                // -----------------------------------------------------------------
                if (components.Has<PlayerTag>(e) &&
                    components.Has<PlayerStateComponent>(e) &&
                    components.Has<FacingComponent>(e))
                {
                    auto& state = components.Get<PlayerStateComponent>(e);

                    state.previousState = state.state;
                    state.state         = PlayerState::Knockback;
                    state.stateTimer    = 0.0f;
                    state.invulnTimer   = stats.combatIFrames;
                }

                // -----------------------------------------------------------------
                // CONSUME EVENT
                // -----------------------------------------------------------------
                components.Remove<DamageEventComponent>(e);
            }
        );
    }
}