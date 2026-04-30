#pragma once

#include "ECS/ComponentNamespaceGuard.h"

namespace ECS
{
    struct RespawnAnchorComponent
    {
        float x = 0.0f;
        float y = 0.0f;
    };
}

ECS_REQUIRE_NAMESPACE(RespawnAnchorComponent);
