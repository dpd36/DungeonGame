#pragma once
#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file CombatStatsComponent.h
 * @brief Stores combat-related attributes for an entity.
 *
 * CombatStatsComponent contains all numerical values related to combat:
 *   - Health and maximum health
 *   - Attack damage
 *   - Attack cooldown timer
 *
 * This component does NOT:
 *   - Handle attack logic
 *   - Apply damage
 *   - Trigger animations
 *
 * Those responsibilities belong to:
 *   - CombatSystem (damage application)
 *   - PlayerFSM / EnemyAI (attack triggers)
 *   - AnimationSystem (attack animations)
 *
 * Keeping combat stats isolated ensures clean, reusable gameplay logic.
 */

namespace ECS
{
    struct CombatStatsComponent
    {
        /**
         * @brief Maximum health of the entity.
         */
        int maxHealth = 100;

        /**
         * @brief Current health of the entity.
         */
        int health = 100;

        /**
         * @brief Base attack damage dealt by this entity.
         */
        int attackDamage = 10;

        /**
         * @brief Minimum time (in seconds) between attacks.
         *
         * Example:
         *   attackCooldown = 0.4f → 2.5 attacks per second
         */
        float attackCooldown = 0.4f;

        /**
         * @brief Time remaining until the next attack is allowed.
         *
         * Updated by CombatSystem each frame:
         *   attackTimer = max(0, attackTimer - dt);
         */
        float attackTimer = 0.0f;

        /**
         * @brief Time remaining where player cannot be damaged
         */
        float invincibilityTimer = 0.0f;
        
        /**
         * @brief Prevents repeated hurt-state triggers
         */
        float hurtCooldown = 0.0f;

        float invincibilityDuration = 0.75f;
        float hurtCooldownDuration  = 0.20f;
        float combatIFrames         = 0.60f;

    };
}
ECS_REQUIRE_NAMESPACE(CombatStatsComponent);