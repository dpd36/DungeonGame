#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file PotionUseRequestComponent.h
 * @brief One-frame request to consume a specific potion tier.
 */

namespace ECS
{
    enum class PotionTier
    {
        Lesser,
        Moderate,
        Greater
    };

    struct PotionUseRequestComponent
    {
        PotionTier tier = PotionTier::Lesser;
    };
}

ECS_REQUIRE_NAMESPACE(PotionUseRequestComponent);