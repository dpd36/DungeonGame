#pragma once

/**
 * ============================================================================
 * @file EntityClassification.h
 * @brief Typed classification + routing for PMMMXX entity IDs.
 *
 * OVERVIEW
 * --------
 * EntityClassification determines the entity type from the PMMMXX ID prefix:
 *
 *   P = primary type digit
 *       0 = Monster
 *       2 = Treasure
 *       3 = NPC
 *       (future: 4 = Trap, 5 = Projectile, etc.)
 *
 * It then dispatches the spawn request to the correct creation pipeline.
 *
 * ============================================================================
 */

#include <functional>
#include <unordered_map>

namespace Game
{
    // High-level entity categories
    enum class Type
    {
        Monster,
        Treasure,
        NPC,
        Generic
    };

    // Extract entity type from PMMMXX ID
    Type Classify(int entityId);

    // Handler signature: (entityId, level)
    using RouteFn = std::function<void(int entityId, int level)>;

    // Register a handler for a specific type
    void RegisterRoute(Type type, RouteFn fn);

    // Route a spawn request by ID
    void Route(int entityId, int level);
} // namespace Game
