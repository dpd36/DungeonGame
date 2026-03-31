#ifndef PLAYINGSTATE_H
#define PLAYINGSTATE_H

#include "IGameState.h"
#include <cstddef>

class PlayingState : public IGameState {
public:
    PlayingState();
    ~PlayingState() = default;

    void Update(float deltaTime) override;
    void Render(SDL_Renderer* renderer) override;
    void HandleEvents(const Uint8* keys) override;

    void OnEnter() override;
    void OnExit() override;

    GameState GetNextState() const override;

    // Returns the current requested action so the loop can respond without hard-coded coupling.
    StateAction GetRequestedAction() const override;
    
private:
    GameState nextState;
    // TODO: Add Player, Tilemap, etc. later

// Stores pause request state and edge-detection flag,
StateAction requestedAction;
bool prevPausePressed;
};

#endif // PLAYINGSTATE_H