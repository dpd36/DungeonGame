#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file AIDropDownComponent.h
 * @brief Stores drop-down behavior data for AI-controlled grounded entities.
 *
 * Purpose:
 *   - Allows specific monsters to intentionally walk off a ledge
 *     when pursuing a target below them.
 *   - Keeps downward traversal deterministic and ECS-driven.
 */
namespace ECS
{
    struct AIDropDownComponent
    {
        bool canDropDown = false;

        // Minimum vertical separation required before the AI considers
        // intentionally dropping to a lower platform.
        float minDropDownHeight = 16.0f;
    };
}

ECS_REQUIRE_NAMESPACE(AIDropDownComponent);