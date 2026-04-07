/**
 * ============================================================================
 * @file EntityClassification.cpp
 * @brief Typed classification + routing for PMMMXX entity IDs.
 * ============================================================================
 */

#include "Game/World/EntityClassification.h"

namespace Game
{
    // ============================================================================
    // TYPE EXTRACTION FROM PMMMXX
    // ============================================================================

    static inline int ExtractPrefix(int entityId)
    {
        return entityId / 10000; // P digit
    }

    Type Classify(int entityId)
    {
        switch (ExtractPrefix(entityId))
        {
            case 0: return Type::Monster;
            case 2: return Type::Treasure;
            case 3: return Type::NPC;
            default: return Type::Generic;
        }
    }

    // ============================================================================
    // ROUTING TABLE
    // ============================================================================

    static std::unordered_map<Type, RouteFn> ROUTES;

    void RegisterRoute(Type type, RouteFn fn)
    {
        ROUTES[type] = fn;
    }

    void Route(int entityId, int level)
    {
        Type t = Classify(entityId);

        auto it = ROUTES.find(t);
        if (it != ROUTES.end())
        {
            it->second(entityId, level);
            return;
        }

        // Fallback: Generic handler
        auto fallback = ROUTES.find(Type::Generic);
        if (fallback != ROUTES.end())
            fallback->second(entityId, level);
    }

} // namespace Game
