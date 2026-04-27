#pragma once

#include "ECS/ComponentNamespaceGuard.h"
#include <string>

namespace ECS
{
    struct SoundComponent
    {
        int onHit     = 0;
        int onDeath   = 0;
        int onSpawn   = 0;
        int onPickup  = 0;
        int footstep  = 0;
    };
}

ECS_REQUIRE_NAMESPACE(SoundComponent);
