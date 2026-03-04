#pragma once

class Player;     // forward declare
class PlayerFSM;  // forward declare


/**
 * Base class for all player states.
 * Provides a consistent interface for Enter, Exit, and Update behavior.
 */
class PlayerState {
public:
    PlayerState(Player& player, PlayerFSM& fsm)
        : player(player), fsm(fsm) {}

    virtual ~PlayerState() = default;

    /** Called immediately when the state becomes active. */
    virtual void Enter() {}

    /** Called immediately before transitioning out of the state. */
    virtual void Exit() {}

    /** Called every frame while the state is active. */
    virtual void Update(float dt) = 0;

protected:
    Player& player;
    PlayerFSM& fsm;
};
