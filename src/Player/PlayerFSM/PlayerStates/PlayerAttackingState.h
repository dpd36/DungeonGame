#pragma once
#include "PlayerState.h"

/**
 * Handles attack timing, movement lock, and transition back to movement states.
 */
class PlayerAttackingState : public PlayerState {
public:
    using PlayerState::PlayerState;

    void Enter() override;
    void Update(float dt) override;
};
