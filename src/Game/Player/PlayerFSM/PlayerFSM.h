#pragma once
#include <memory>

// Forward declarations
class Player;
class PlayerState;

#include "Game/Player/PlayerFSM/PlayerState.h"


/**
 * Enumeration of all possible player states.
 * Each value corresponds to a concrete PlayerState subclass.
 */
enum class PlayerStateID {
    Grounded,
    Jumping,
    Falling,
    Dashing,
    Attacking
};

/**
 * Finite State Machine responsible for:
 *   • Managing the active PlayerState instance
 *   • Handling transitions between states
 *   • Creating new state objects on demand
 *   • Delegating per-frame updates to the active state
 *
 * The FSM owns exactly one PlayerState at a time.
 */
class PlayerFSM {
public:
    /**
     * Constructs the FSM and initializes the player in the Grounded state.
     */
    PlayerFSM(Player& player);

    /**
     * Called once per frame by Player::UpdatePhysics.
     * Delegates behavior to the active state's Update() method.
     */
    void Update(float dt);

    /**
     * Transitions to a new state.
     * Handles Exit() on the old state and Enter() on the new one.
     */
    void ChangeState(PlayerStateID newState);

    // REQUIRED by Player.cpp
    PlayerStateID GetStateID() const { return currentID; }


private:
    Player& player;                     // Reference to the owning Player
    PlayerStateID currentID;            // Identifier of the current state
    std::unique_ptr<PlayerState> currentState; // Active state object

    /**
     * Factory method that constructs the appropriate PlayerState subclass
     * based on the provided PlayerStateID.
     */
    std::unique_ptr<PlayerState> CreateState(PlayerStateID id);
};
