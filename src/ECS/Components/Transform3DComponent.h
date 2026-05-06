#pragma once

#include "ECS/ComponentNamespaceGuard.h"
#include "Engine/Math/Vec3.h"

namespace ECS
{
    struct Transform3DComponent
    {
        Engine::Vec3 position { 0.0f, 0.0f, 0.0f };
        Engine::Vec3 rotationRadians { 0.0f, 0.0f, 0.0f };
        Engine::Vec3 scale { 1.0f, 1.0f, 1.0f };
    };
}

ECS_REQUIRE_NAMESPACE(Transform3DComponent);