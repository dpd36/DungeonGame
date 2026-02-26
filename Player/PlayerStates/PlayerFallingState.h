#pragma once
#include "PlayerState.h"

/**
 * Handles downward movement, air control, and landing detection.
 */
class PlayerFallingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    void Enter() override {}
    void Update(float dt) override;
};