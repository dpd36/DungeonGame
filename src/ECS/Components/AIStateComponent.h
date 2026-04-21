#pragma once
#include <string>

namespace ECS
{
    enum class AIState
    {
        Idle,
        Patrol,
        Alerted,
        Chase,
        Attack,
        RangedAttack,
        Block,
        Flee
    };

    struct AIStateComponent
    {
        AIState state = AIState::Idle;
        float stateTimer = 0.0f;

        // Empty = use legacy generic AI FSM
        std::string behaviorTree = "";
    };
}
