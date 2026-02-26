#pragma once
#include "PlayerState.h"

/**
 * Handles upward movement, air control, and transition to falling.
 */
class PlayerJumpingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    void Enter() override {}
    void Update(float dt) override;
};