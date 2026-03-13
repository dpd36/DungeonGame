#pragma once
#include "Game/Player/PlayerFSM/PlayerState.h"


/**
 * Handles grounded movement, sprinting, friction, and jump initiation.
 */
class PlayerGroundedState : public PlayerState {
public:
    using PlayerState::PlayerState;

    void Enter() override;
    void Update(float dt) override;
};

