#pragma once
#include "ECS/ComponentNamespaceGuard.h"

namespace ECS
{
    struct SoundComponent
    {
        int onHit    = 0;
        int onDeath  = 0;
        int onSpawn  = 0;
        int onPickup = 0;
        int footstep = 0;

        float footstepInterval = 0.35f;
        float footstepTimer    = 0.0f;
        bool  requestFootstep  = false;
        bool  requestHit       = false;
        bool  requestDeath     = false;
    };
}
ECS_REQUIRE_NAMESPACE(SoundComponent);