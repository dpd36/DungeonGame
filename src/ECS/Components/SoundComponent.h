#pragma once

#include "ECS/ComponentNamespaceGuard.h"
#include <string>

namespace ECS
{
    struct SoundComponent
    {
        std::string onHit;
        std::string onDeath;
        std::string onSpawn;
        std::string onPickup;
        std::string footstep;
    };
}

ECS_REQUIRE_NAMESPACE(SoundComponent);
