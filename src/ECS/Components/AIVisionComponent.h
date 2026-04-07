#pragma once

namespace ECS
{
    struct AIVisionComponent
    {
        float radius = 200.0f;   // detection radius
        float loseSightTime = 1.0f;
        float loseSightTimer = 0.0f;
    };
}
