#include "PlayerFSM.h"

// Include all concrete state classes
#include "PlayerStates/PlayerGroundedState.h"
#include "PlayerStates/PlayerJumpingState.h"
#include "PlayerStates/PlayerFallingState.h"
#include "PlayerStates/PlayerDashingState.h"
#include "PlayerStates/PlayerAttackingState.h"

/**
 * Initializes the FSM by creating the Grounded state and calling Enter().
 */
PlayerFSM::PlayerFSM(Player& player)
    : player(player)
{
    currentID = PlayerStateID::Grounded;
    currentState = CreateState(currentID);
    currentState->Enter();
}

/**
 * Delegates per-frame behavior to the active state.
 */
void PlayerFSM::Update(float dt) {
    currentState->Update(dt);
}

/**
 * Handles transitions between states.
 * Ensures proper Exit() and Enter() calls.
 */
void PlayerFSM::ChangeState(PlayerStateID newID) {
    if (newID == currentID)
        return; // No transition needed

    // Exit old state
    currentState->Exit();

    // Create and enter new state
    currentID = newID;
    currentState = CreateState(newID);
    currentState->Enter();
}

/**
 * Factory method that constructs the correct state object.
 * Each state receives references to the Player and FSM.
 */
std::unique_ptr<PlayerState> PlayerFSM::CreateState(PlayerStateID id) {
    switch (id) {
        case PlayerStateID::Grounded:
            return std::make_unique<PlayerGroundedState>(player, *this);

        case PlayerStateID::Jumping:
            return std::make_unique<PlayerJumpingState>(player, *this);

        case PlayerStateID::Falling:
            return std::make_unique<PlayerFallingState>(player, *this);

        case PlayerStateID::Dashing:
            return std::make_unique<PlayerDashingState>(player, *this);

        case PlayerStateID::Attacking:
            return std::make_unique<PlayerAttackingState>(player, *this);
    }

    // Should never happen
    return nullptr;
}

