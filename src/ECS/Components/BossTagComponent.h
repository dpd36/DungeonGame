#pragma once

#include "ECS/ComponentNamespaceGuard.h"

#include <string>

/**
 * @file BossTagComponent.h
 * @brief Marks an enemy as a boss for HUD/UI presentation.
 */

namespace ECS
{
    struct BossTagComponent
    {
        std::string displayName = "Boss";

        bool showHealthBar = true;

        float barWidth = 320.0f;
        float barHeight = 18.0f;

        float offsetY = -24.0f;
    };
}

ECS_REQUIRE_NAMESPACE(BossTagComponent);