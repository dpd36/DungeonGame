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
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/FacingComponent.h"

#include "Engine/Rendering/Direction.h"
#include "Engine/Core/Logging/Log.h"

namespace ECS
{
    void DamageSystem::Update(EntityRegistry& registry,
                              ComponentManager& components,
                              float dt)
    {
        constexpr float INVULN_DURATION = 0.75f;
        constexpr float HURT_COOLDOWN   = 0.20f;
        constexpr float COMBAT_IFRAMES  = 0.60f;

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
                
               

               
                // -----------------------------------------------------------------
                // DEATH CHECK (DamageSystem does NOT destroy or animate)
                // -----------------------------------------------------------------
                if (health.current <= 0)
                {
                    health.current = 0;
                
                    if (health.alive)
                    {
                        health.alive = false;
                
                        if (components.Has<PlayerStateComponent>(e))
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

                                // Freeze death-facing exactly once
                                state.deathFacing = face.dir;
                            }
                            else
                            {
                                state.deathFacing = Game::Direction::East;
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

                // -----------------------------------------------------------------
                // APPLY COMBAT INVINCIBILITY + HURT COOLDOWN
                // -----------------------------------------------------------------
                stats.invincibilityTimer = COMBAT_IFRAMES;
                stats.hurtCooldown       = HURT_COOLDOWN;

                // -----------------------------------------------------------------
                // DISABLE HURTBOX DURING INVULNERABILITY
                // -----------------------------------------------------------------
                if (components.Has<HurtboxComponent>(e))
                {
                    auto& hurtbox = components.Get<HurtboxComponent>(e);
                    hurtbox.active = false;
                    hurtbox.disableTimer = COMBAT_IFRAMES;
                }

                // -----------------------------------------------------------------
                // PLAYERSTATE HURT LOGIC
                // -----------------------------------------------------------------
                if (components.Has<PlayerStateComponent>(e) &&
                    components.Has<FacingComponent>(e))
                {
                    auto& state = components.Get<PlayerStateComponent>(e);
                    auto& face  = components.Get<FacingComponent>(e);

                    state.previousState = state.state;
                    state.state         = PlayerState::Hurt;
                    state.stateTimer    = 0.0f;
                    state.invulnTimer   = INVULN_DURATION;
                }

                // -----------------------------------------------------------------
                // CONSUME EVENT
                // -----------------------------------------------------------------
                components.Remove<DamageEventComponent>(e);
            }
        );
    }
}