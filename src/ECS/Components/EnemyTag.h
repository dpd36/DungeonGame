/**
 * -----------------------------------------------------------------------------
 * EnemyTag.h
 * -----------------------------------------------------------------------------
 *
 * PURPOSE
 *   Identifies an entity as an enemy/monster within the ECS. This tag allows
 *   systems such as AISystem, CombatSystem, and DebugOverlay to quickly filter
 *   and operate on enemy entities without relying on JSON-only metadata.
 *
 * RESPONSIBILITIES
 *   - Stores the monster's base type (e.g., "Goblin", "Skeleton").
 *   - Stores the final display name after MonsterFactory applies prefixes
 *     (e.g., "Frenzied Goblin").
 *   - Provides a stable tag for team-based combat logic.
 *
 * USED BY
 *   - MonsterFactory (prefix modifiers, naming)
 *   - AISystem (enemy behavior)
 *   - CombatSystem (team filtering)
 *   - DebugOverlay (entity inspection)
 *
 * JSON MAPPING
 *   In monster JSON files:
 *
 *     "EnemyTag": {
 *         "enemyType": "Goblin"
 *     }
 *
 *   EntityLoader will populate this component automatically.
 *
 * -----------------------------------------------------------------------------
 */

#pragma once

#include <string>

namespace ECS
{
    struct EnemyTag
    {
        /**
         * Base monster type as defined in JSON.
         * Example: "Goblin", "Skeleton", "Slime".
         */
        std::string baseType;

        /**
         * Final display name after MonsterFactory applies prefixes.
         * Example: "Frenzied Goblin", "Armored Skeleton".
         *
         * If no prefix is applied, this will match baseType.
         */
        std::string displayName;

        EnemyTag() = default;

        EnemyTag(const std::string& type)
            : baseType(type), displayName(type)
        {}
    };
}