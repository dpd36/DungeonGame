#pragma once

namespace ECS
{
    enum class AIState
    {
        Idle,
        Patrol,
        Chase,
        Attack,
        Flee
    };

    struct AIStateComponent
    {
        AIState state = AIState::Idle;
        float stateTimer = 0.0f;
    };
}
