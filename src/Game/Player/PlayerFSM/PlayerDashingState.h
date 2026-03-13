#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"


/**
 * Handles high-speed horizontal movement with fixed duration.
 */
class PlayerDashingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    void Enter() override;
    void Update(float dt) override;
};