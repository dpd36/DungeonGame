/**
 * @file PlayerFSM.h
 * @brief Finite State Machine responsible for managing all player locomotion
 *        and combat states.
 *
 * The PlayerFSM owns exactly one PlayerState at a time and is responsible for:
 *   - Constructing the correct PlayerState subclass via CreateState()
 *   - Delegating per-frame updates to the active state
 *   - Handling transitions with proper Exit() → Enter() sequencing
 *   - Maintaining the current PlayerStateID
 *
 * This FSM contains no gameplay logic itself; all behavior is delegated to
 * the individual PlayerState subclasses (Grounded, Jumping, Falling, Dashing,
 * Attacking).
 *
 * @note 2026-03-17 (SCRUM-138: Fix Player Attack Not Triggering)
 *       - Verified AttackingState is correctly constructed and reachable.
 *       - Ensured GroundedState → AttackingState transition is functional.
 *       - Updated documentation to match engine-wide style.
 *
 * @note Architectural Intent
 *       - PlayerFSM should contain *only* state management logic.
 *       - All physics, input, and combat logic belongs inside the states.
 *       - PlayerFSM must never contain movement or attack logic.
 *       - State creation is centralized to ensure consistency and maintainability.
 */

#pragma once
#include <memory>

// Forward declarations
class Player;
class PlayerState;

#include "Game/Player/PlayerFSM/PlayerState.h"

/**
 * @enum PlayerStateID
 * @brief Enumeration of all possible player states.
 *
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
 * @class PlayerFSM
 * @brief Finite State Machine that manages the player's active state.
 *
 * The FSM owns exactly one PlayerState instance at a time and is responsible
 * for constructing new states, transitioning between them, and delegating
 * per-frame updates.
 */
class PlayerFSM {
public:
    /**
     * @brief Constructs the FSM and initializes the player in the Grounded state.
     */
    PlayerFSM(Player& player);

    /**
     * @brief Called once per frame by Player::UpdatePhysics.
     *        Delegates behavior to the active state's Update() method.
     *
     * @param dt Delta time in seconds.
     */
    void Update(float dt);

    /**
     * @brief Transitions to a new state.
     *        Handles Exit() on the old state and Enter() on the new one.
     *
     * @param newState The PlayerStateID to transition into.
     */
    void ChangeState(PlayerStateID newState);

    /**
     * @brief Returns the identifier of the current state.
     */
    PlayerStateID GetStateID() const { return currentID; }

private:
    Player& player;                               ///< Reference to the owning Player
    PlayerStateID currentID;                      ///< Identifier of the current state
    std::unique_ptr<PlayerState> currentState;    ///< Active state object

    /**
     * @brief Factory method that constructs the appropriate PlayerState subclass
     *        based on the provided PlayerStateID.
     *
     * @param id The PlayerStateID to construct.
     * @return A unique_ptr to the newly created PlayerState.
     */
    std::unique_ptr<PlayerState> CreateState(PlayerStateID id);
};
