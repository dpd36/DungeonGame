#pragma once

#include "ECS/ComponentNamespaceGuard.h"

namespace ECS
{
    struct CheckpointComponent
    {
        bool isActivated = false;
    };
}

ECS_REQUIRE_NAMESPACE(CheckpointComponent);
