#pragma once

#include "ECS/ComponentNamespaceGuard.h"

#include <string>

namespace ECS
{
    struct StaticModelComponent
    {
        std::string modelPath;
        bool visible = true;
    };
}

ECS_REQUIRE_NAMESPACE(StaticModelComponent);