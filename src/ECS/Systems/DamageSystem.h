#pragma once

/**
 * @file DamageSystem.h
 * @brief Consumes DamageEventComponent and applies all combat effects.
 *
 * CHANGE LOG (SCRUM‑170 → SCRUM‑DeathPipeline):
 *  - DamageSystem is now *strictly* responsible for:
 *        • Applying damage to HealthComponent
 *        • Applying knockback (PhysicsComponent)
 *        • Triggering Hurt state (PlayerStateComponent)
 *        • Starting invulnerability timers
 *        • Starting hurt cooldown
 *        • Marking entity as Dead (health.alive = false)
 *        • Removing DamageEventComponent (one‑frame event)
 *
 *  - DamageSystem NO LONGER handles:
 *        ✗ Death animation selection
 *        ✗ Corpse spawning
 *        ✗ SpriteComponent manipulation
 *        ✗ Directional corpse animation
 *        ✗ Entity destruction
 *
 *    These responsibilities are now delegated to:
 *
 *      ✔ AnimationSelectionSystem
 *          - Chooses "death_<dir>" animation when state == Dead
 *
 *      ✔ AnimationSystem
 *          - Detects when death animation finishes
 *          - Marks entity as DeadFinished (new state)
 *
 *      ✔ CorpseSystem (NEW)
 *          - Spawns corpse entity using CorpseComponent
 *          - Copies TransformComponent
 *          - Assigns "dead_<dir>" animation
 *          - Destroys original entity
 *
 *  - This matches industry‑standard ECS architecture used in:
 *        Unity AnimatorController
 *        Godot AnimationTree
 *        Unreal Animation Blueprint
 *        Flecs / EnTT / Bevy ECS pipelines
 *
 *  - DamageSystem is now intentionally simple, deterministic, and
 *    strictly limited to combat‑related state changes.
 */

 #include <functional>

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace ECS
{
    class DamageSystem : public System
    {
    public:
        DamageSystem() : ECS::System(ECS::SystemPhase::Logic) {}
        ~DamageSystem() = default;

        void SetHitstopCallback(std::function<void(float)> callback)
        {
            m_requestHitstop = std::move(callback);
        }

        /**
         * @brief Applies damage, knockback, Hurt state, and invulnerability.
         *
         * Responsibilities:
         *   - Subtract health
         *   - Mark entity as Dead (health.alive = false)
         *   - Trigger Hurt state (if applicable)
         *   - Apply knockback
         *   - Apply invulnerability timers
         *   - Remove DamageEventComponent
         *
         * NOT RESPONSIBLE FOR:
         *   - Death animation selection
         *   - Corpse spawning
         *   - Sprite manipulation
         *   - Entity destruction
         *
         * These are handled by AnimationSelectionSystem,
         * AnimationSystem, and CorpseSystem.
         *
         * @param registry   Entity registry
         * @param components Component manager
         * @param dt         Delta time (seconds)
         */
        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        // Damage events are frame‑based, not fixed‑step
        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

        /**
         * @brief (DEPRECATED) Old death handler.
         *
         * TODO (SCRUM‑DeathPipeline):
         *   - Remove this entirely once CorpseSystem is implemented.
         *   - All death logic will be handled by:
         *        • AnimationSelectionSystem
         *        • AnimationSystem
         *        • CorpseSystem
         */
        void HandleDeath(ECS::Entity e,
                         ECS::ComponentManager& components,
                         ECS::EntityRegistry& registry);

    private:
        std::function<void(float)> m_requestHitstop;
    };
}