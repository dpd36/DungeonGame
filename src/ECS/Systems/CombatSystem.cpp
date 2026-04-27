#include "CombatSystem.h"
#include <cmath>

#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/DamageEventComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "Engine/Rendering/Direction.h"
#include "Game/Debug/DebugContext.h"

namespace ECS
{
    void CombatSystem::Update(EntityRegistry& registry,
                              ComponentManager& components,
                              float dt)
    {
        (void)registry;

        // ------------------------------------------------------------
        // Tick down invincibility / hurt cooldown timers
        // ------------------------------------------------------------
        components.ForEach<CombatStatsComponent>(
            [&](Entity e, CombatStatsComponent& stats)
            {
                if (stats.invincibilityTimer > 0.0f)
                    stats.invincibilityTimer -= dt;

                if (stats.hurtCooldown > 0.0f)
                    stats.hurtCooldown -= dt;
            }
        );

        // ------------------------------------------------------------
        // Tick hurtbox disable timers
        // ------------------------------------------------------------
        components.ForEach<HurtboxComponent>(
            [&](Entity, HurtboxComponent& hurtbox)
            {
                if (hurtbox.disableTimer > 0.0f)
                {
                    hurtbox.disableTimer -= dt;
                    if (hurtbox.disableTimer <= 0.0f)
                    {
                        hurtbox.disableTimer = 0.0f;
                        hurtbox.active = true;
                    }
                }
            }
        );

        // ------------------------------------------------------------
        // Sync player attack hitboxes with PlayerStateComponent
        // ------------------------------------------------------------
        components.ForEach<PlayerTag>(
            [&](Entity e, PlayerTag&)
            {
                if (!components.Has<HitboxComponent>(e))
                    return;
        
                if (!components.Has<PlayerStateComponent>(e))
                    return;
        
                if (!components.Has<SpriteComponent>(e))
                    return;
        
                auto& hitbox = components.Get<HitboxComponent>(e);
                auto& state  = components.Get<PlayerStateComponent>(e);
                auto& sprite = components.Get<SpriteComponent>(e);
        
                const bool inAttack = (state.state == PlayerState::Attack);
        
                if (!inAttack)
                {
                    hitbox.active = false;
                    hitbox.hitCooldown = 0.0f;
                    hitbox.blockedThisSwing = false;
                }
                else if (hitbox.activeStartFrame >= 0 && hitbox.activeEndFrame >= 0)
                {
                    const bool inActiveWindow =
                        sprite.currentFrame >= hitbox.activeStartFrame &&
                        sprite.currentFrame <= hitbox.activeEndFrame;

                    if (inActiveWindow)
                    {
                        if (hitbox.blockedThisSwing)
                        {
                            hitbox.active = false;
                        }
                        else
                        {
                            if (!hitbox.active)
                                hitbox.hitCooldown = 0.0f;

                            hitbox.active = true;
                        }
                    }
                    else
                    {
                        hitbox.active = false;
                    }
                }
                else
                {
                    // No authored frame window -> default to inactive
                    hitbox.active = false;
                }
            }
        );

        // ------------------------------------------------------------
        // Sync enemy attack hitboxes with AI attack animations
        // ------------------------------------------------------------
        components.ForEach<AIStateComponent>(
            [&](Entity e, AIStateComponent& ai)
            {
                if (!components.Has<HitboxComponent>(e))
                    return;

                if (!components.Has<SpriteComponent>(e))
                    return;

                auto& hitbox = components.Get<HitboxComponent>(e);
                auto& sprite = components.Get<SpriteComponent>(e);

                const bool inAttack = (ai.state == AIState::Attack);

                if (!inAttack)
                {
                    hitbox.active = false;
                    hitbox.hitCooldown = 0.0f;
                }
                else if (hitbox.activeStartFrame >= 0 && hitbox.activeEndFrame >= 0)
                {
                    const bool inActiveWindow =
                        sprite.currentFrame >= hitbox.activeStartFrame &&
                        sprite.currentFrame <= hitbox.activeEndFrame;

                    if (inActiveWindow)
                    {
                        if (!hitbox.active)
                            hitbox.hitCooldown = 0.0f;

                        hitbox.active = true;
                    }
                    else
                    {
                        hitbox.active = false;
                    }
                }
                else
                {
                    // No authored frame window -> default to inactive
                    hitbox.active = false;
                }
            }
        );

        // ------------------------------------------------------------
        // Collect active hitboxes
        // ------------------------------------------------------------
        std::vector<Entity> hitboxEntities;
        components.ForEach<HitboxComponent>(
            [&](Entity e, HitboxComponent& hb)
            {
                if (!hb.active)
                    return;
        
                if (!components.Has<TransformComponent>(e))
                    return;
        
                if (components.Has<HealthComponent>(e))
                {
                    auto& health = components.Get<HealthComponent>(e);
                    if (!health.alive)
                    {
                        hb.active = false;
                        return;
                    }
                }
                    
                // Lifetime countdown
                if (hb.lifetime > 0.0f)
                {
                    hb.lifetime -= dt;
                    if (hb.lifetime <= 0.0f)
                    {
                        hb.lifetime = 0.0f;
                        hb.active = false;
                        return;
                    }
                }
        
                // Multi-hit cooldown countdown
                if (hb.hitCooldown > 0.0f)
                {
                    hb.hitCooldown -= dt;
                    if (hb.hitCooldown < 0.0f)
                        hb.hitCooldown = 0.0f;
                }
        
                hitboxEntities.push_back(e);
            }
        );

        // ------------------------------------------------------------
        // Collect hurtboxes (damageable entities)
        // ------------------------------------------------------------
        std::vector<Entity> hurtboxEntities;
        components.ForEach<HurtboxComponent>(
            [&](Entity e, HurtboxComponent& hurtbox)
            {
                (void)hurtbox;

                if (!components.Has<TransformComponent>(e))
                    return;

                if (!components.Has<HealthComponent>(e))
                    return;

                if (!components.Has<CombatStatsComponent>(e))
                    return;

                hurtboxEntities.push_back(e);
            }
        );

        // ------------------------------------------------------------
        // Hitbox vs Hurtbox collision → spawn DamageEventComponent
        // ------------------------------------------------------------
        for (Entity attacker : hitboxEntities)
        {
            auto& hitbox     = components.Get<HitboxComponent>(attacker);
            auto& attackerTr = components.Get<TransformComponent>(attacker);

            FacingComponent* facing =
                components.Has<FacingComponent>(attacker)
                ? &components.Get<FacingComponent>(attacker)
                : nullptr;

            float hbLeft, hbTop, hbRight, hbBottom;
            ComputeHitboxAABB(attackerTr, hitbox, facing, hbLeft, hbTop, hbRight, hbBottom);

            for (Entity target : hurtboxEntities)
            {
                if (target == attacker)
                    continue;

                auto& health = components.Get<HealthComponent>(target);
                if (!health.alive)
                    continue;

                auto& stats = components.Get<CombatStatsComponent>(target);

                // ------------------------------------------------------------
                // INVINCIBILITY + HURT COOLDOWN GATE
                // ------------------------------------------------------------
                if (stats.invincibilityTimer > 0.0f)
                    continue;

                if (stats.hurtCooldown > 0.0f)
                    continue;

                auto& hurtbox = components.Get<HurtboxComponent>(target);
                auto& tr      = components.Get<TransformComponent>(target);

                if (!hurtbox.active)
                    continue;

                if (hurtbox.disableTimer > 0.0f)
                    continue;

                float htLeft, htTop, htRight, htBottom;
                ComputeHurtboxAABB(tr, hurtbox, htLeft, htTop, htRight, htBottom);

                // AABB overlap
                float overlapX = std::min(hbRight, htRight) - std::max(hbLeft, htLeft);
                float overlapY = std::min(hbBottom, htBottom) - std::max(hbTop, htTop);

                if (overlapX <= 0.0f || overlapY <= 0.0f)
                    continue;

                // ------------------------------------------------------------
                // TEAM FILTERING
                // ------------------------------------------------------------

                // Team filtering uses HurtboxComponent directly
                if (hitbox.team == hurtbox.team)
                    continue;

                // Prevent repeated frame-by-frame hits for multi-hit hitboxes
                if (!hitbox.singleHit && hitbox.hitCooldown > 0.0f)
                    continue;

                // ------------------------------------------------------------
                // COMPUTE KNOCKBACK VECTOR (8-direction aware)
                // ------------------------------------------------------------
                float knockbackX = 0.0f;
                float knockbackY = 0.0f;

                if (hitbox.knockbackStrength > 0.0f)
                {
                    if (components.Has<FacingComponent>(attacker))
                    {
                        auto& face = components.Get<FacingComponent>(attacker);

                        float dx, dy;
                        Game::Direction::ToVector(face.dir, dx, dy);

                        knockbackX = dx * hitbox.knockbackStrength;
                        knockbackY = dy * hitbox.knockbackStrength;
                    }
                    else
                    {
                        // Fallback: push away from attacker position
                        float dx = tr.x - attackerTr.x;
                        float dy = tr.y - attackerTr.y;

                        float len = std::sqrt(dx * dx + dy * dy);
                        if (len <= 0.0001f)
                        {
                            dx = 0.0f;
                            dy = -1.0f;
                            len = 1.0f;
                        }

                        dx /= len;
                        dy /= len;

                        knockbackX = dx * hitbox.knockbackStrength;
                        knockbackY = dy * hitbox.knockbackStrength;
                    }
                }

                // ------------------------------------------------------------
                // SPAWN DAMAGE EVENT (consumed by DamageSystem)
                // ------------------------------------------------------------
                int attackDamage = hitbox.damage;

                if (attackDamage <= 0 && components.Has<CombatStatsComponent>(attacker))
                {
                    attackDamage = components.Get<CombatStatsComponent>(attacker).attackDamage;
                }

                 if (DebugContext::debugEnabled && DebugContext::noDamage)
                {
                    continue;
                }

                if (!components.Has<DamageEventComponent>(target))
                {
                    DamageEventComponent evt;
                    evt.source     = attacker;
                    evt.damage     = attackDamage;
                    evt.knockbackX = knockbackX;
                    evt.knockbackY = knockbackY;
                
                    components.Add<DamageEventComponent>(target, evt);
                }
                else
                {
                    auto& evt = components.Get<DamageEventComponent>(target);
                    evt.damage     += attackDamage;
                    evt.knockbackX += knockbackX;
                    evt.knockbackY += knockbackY;
                }
                
                if (!hitbox.singleHit && hitbox.hitCooldown <= 0.0f)
                {
                    hitbox.hitCooldown = 0.10f;
                }


                if (!(DebugContext::debugEnabled && DebugContext::noDamage))    
            {
                if (m_requestHitstop && hitbox.hitstopOnHit > 0.0f)
                {
                    m_requestHitstop(hitbox.hitstopOnHit);
                }
            }

                // Single-hit behavior
                if (hitbox.singleHit)
                {
                    hitbox.active = false;
                    break;
                }
            }
        }
    }

    // =========================================================================
    // AABB HELPERS
    // =========================================================================

    void CombatSystem::ComputeHitboxAABB(const TransformComponent& ownerTransform,
                                         const HitboxComponent& hitbox,
                                         const FacingComponent* facing,
                                         float& left, float& top,
                                         float& right, float& bottom) const
    {
        const float feetX = ownerTransform.x;
        const float feetY = ownerTransform.y;

        // Default: use authored offset as-is (east/right-facing)
        float offsetX = hitbox.offsetX;

        // Mirror horizontally for west-facing directions.
        if (facing)
        {
            switch (facing->dir)
            {
                case Game::Direction::West:
                case Game::Direction::NorthWest:
                case Game::Direction::SouthWest:
                    offsetX = -(hitbox.offsetX + hitbox.width);
                    break;

                default:
                    break;
            }
        }

        const float boxLeft   = feetX + offsetX;
        const float boxBottom = feetY + hitbox.offsetY;

        left   = boxLeft;
        right  = boxLeft + hitbox.width;

        bottom = boxBottom;
        top    = boxBottom - hitbox.height;
    }

    void CombatSystem::ComputeHurtboxAABB(const TransformComponent& transform,
                                          const HurtboxComponent& hurtbox,
                                          float& left, float& top,
                                          float& right, float& bottom) const
    {
        const float feetX = transform.x;
        const float feetY = transform.y;

        const float boxLeft   = feetX + hurtbox.offsetX;
        const float boxBottom = feetY + hurtbox.offsetY;

        left   = boxLeft;
        right  = boxLeft + hurtbox.width;

        bottom = boxBottom;
        top    = boxBottom - hurtbox.height;
    }
}