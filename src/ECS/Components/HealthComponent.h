#pragma once

#include "ECS/ComponentNamespaceGuard.h"

/**
 * @file HealthComponent.h
 * @brief Stores hit points and alive state for an entity.
 */

#include <cstdint>

namespace ECS
{
    struct HealthComponent
    {
        int32_t maxHP   = 1;
        int32_t current = 1;

        bool alive = true;
        bool justDied = false;
    };
}
ECS_REQUIRE_NAMESPACE(HealthComponent);