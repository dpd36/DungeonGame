#pragma once

/**
 * @file CombatSystem.h
 * @brief Detects hitbox → hurtbox overlap and produces DamageEventComponent.
 *
 * CHANGE LOG (SCRUM‑170):
 *  - Converted CombatSystem to an event producer (DamageEventComponent).
 *  - Removed direct damage, knockback, and Hurt state application.
 *  - CombatSystem now ONLY detects collisions and emits damage events.
 *  - DamageSystem is now responsible for:
 *        • Applying damage to HealthComponent
 *        • Applying knockback to PhysicsComponent
 *        • Triggering Hurt state in PlayerStateComponent
 *        • Starting invulnerability timers
 *
 * Responsibilities:
 *   - Detect hitbox → hurtbox overlap using AABB tests.
 *   - Perform team filtering (player vs enemy).
 *   - Compute knockback direction:
 *         • Preferred: FacingComponent.dir (8‑direction)
 *         • Fallback: vector from attacker → target
 *   - Spawn DamageEventComponent on the target entity.
 *   - Support single‑hit and multi‑hit hitboxes.
 *
 * Notes:
 *   - HitboxComponent.offsetX/Y define local‑space hitbox origin.
 *   - CollisionComponent defines hurtbox metadata.
 *   - Knockback is NOT applied here — only computed and stored in the event.
 *   - DamageSystem consumes DamageEventComponent and applies all effects.
 */

#include <functional>

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/PlayerTag.h"

namespace ECS
{
    class CombatSystem : public System
    {
    public:
        CombatSystem() : ECS::System(ECS::SystemPhase::Logic) {}
        ~CombatSystem() = default;

        void SetHitstopCallback(std::function<void(float)> callback)
        {
            m_requestHitstop = std::move(callback);
        }

        /**
         * @brief Detects hitbox/hurtbox collisions and emits DamageEventComponent.
         *
         * @param registry   Entity registry
         * @param components Component manager
         * @param dt         Delta time (seconds)
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        // Combat logic is frame‑based, not fixed‑step
        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        /**
         * @brief Compute world‑space AABB for a hitbox.
         */
        void ComputeHitboxAABB(const TransformComponent& ownerTransform,
                               const HitboxComponent& hitbox,
                               const FacingComponent* facing,
                               float& left, float& top,
                               float& right, float& bottom) const;

        /**
         * @brief Compute world‑space AABB for a hurtbox.
         */
        void ComputeHurtboxAABB(const TransformComponent& transform,
                                const HurtboxComponent& hurtbox,
                                float& left, float& top,
                                float& right, float& bottom) const;
        
        std::function<void(float)> m_requestHitstop;
    };
}