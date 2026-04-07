#pragma once
#include "ECS/EntityRegistry.h"

/**
 * @file AITargetComponent.h
 * @brief Stores the entity ID the AI is currently focused on.
 *
 * Responsibilities:
 *   - Holds the target entity ID for AI behaviors:
 *        • Chase
 *        • Attack
 *        • Flee
 *        • Investigate
 *
 * Notes:
 *   - INVALID_ENTITY means “no target assigned.”
 *   - Storing Entity::ID avoids implicit conversions and keeps ECS clean.
 */

namespace ECS
{
    struct AITargetComponent
    {
        Entity::ID target = INVALID_ENTITY;
    };
}
