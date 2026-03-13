#include "Game/Player/PlayerFSM/PlayerFSM.h"
#include "Game/Player/PlayerFSM/StateNames.h"
#include "Engine/DebugSystem/FSMLog.h"
#include "Engine/DebugSystem/DebugOverlay.h"

// Concrete states
#include "Game/Player/PlayerFSM/PlayerGroundedState.h"
#include "Game/Player/PlayerFSM/PlayerJumpingState.h"
#include "Game/Player/PlayerFSM/PlayerFallingState.h"
#include "Game/Player/PlayerFSM/PlayerDashingState.h"
#include "Game/Player/PlayerFSM/PlayerAttackingState.h"

#include <iostream>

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

    // Global FSM transition log
    FSM_LOG("FSM: " + StateName(currentID) + " → " + StateName(newID));

    DebugOverlay::Get().SetCurrentStateName(StateName(newID));

    // Exit old state
    currentState->Exit();

    // Create the new state and validate it
    auto newState = CreateState(newID);
    if (!newState) {
        std::cerr << "PlayerFSM::ChangeState: CreateState returned nullptr for id "
                  << static_cast<int>(newID) << std::endl;
        return;
    }

    // Enter the new state
    currentID = newID;
    currentState = std::move(newState);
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

