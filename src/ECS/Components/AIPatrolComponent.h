#pragma once

#include <vector>

namespace ECS
{
    struct AIPatrolComponent
    {
        std::vector<std::pair<float,float>> waypoints;
        int current = 0;
        float waitTimer = 0.0f;
        float originX = 0.0f;
        float originY = 0.0f;
        bool originInitialized = false;
    };
}
