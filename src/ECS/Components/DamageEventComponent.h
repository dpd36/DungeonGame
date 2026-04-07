#pragma once

#include "ECS/ComponentNamespaceGuard.h"
#include "ECS/Entity.h"

/**
 * @file DamageEventComponent.h
 * @brief One‑frame damage + knockback payload applied to an entity.
 *
 * Overview:
 *   DamageEventComponent is the core of the event‑driven combat pipeline.
 *   It is created by CombatSystem when a hitbox overlaps a hurtbox, and
 *   consumed by DamageSystem in the same frame.
 *
 * Lifecycle:
 *   1. CombatSystem detects hitbox → hurtbox collision.
 *   2. CombatSystem computes knockback direction + magnitude.
 *   3. CombatSystem adds DamageEventComponent to the target entity.
 *   4. DamageSystem reads the event and applies:
 *        • Health damage
 *        • Knockback (PhysicsComponent)
 *        • Hurt state (PlayerStateComponent)
 *        • Invulnerability timers (CombatStats + PlayerState)
 *   5. DamageSystem removes the event (one‑shot).
 *
 * Fields:
 *   - source:      Entity that caused the damage (attacker, trap, projectile).
 *   - damage:      Hit point damage to apply.
 *   - knockbackX:  Horizontal knockback impulse.
 *   - knockbackY:  Vertical knockback impulse.
 *
 * Notes:
 *   - This component MUST be removed by DamageSystem after processing.
 *   - Multiple hits in the same frame may accumulate into a single event.
 *   - This component contains NO logic — it is pure data.
 */

namespace ECS
{
    struct DamageEventComponent
    {
        Entity source{};     ///< Entity that caused the damage
        float damage     = 0.0f; ///< Damage amount
        float knockbackX = 0.0f; ///< Horizontal knockback impulse
        float knockbackY = 0.0f; ///< Vertical knockback impulse
    };
}

ECS_REQUIRE_NAMESPACE(DamageEventComponent);