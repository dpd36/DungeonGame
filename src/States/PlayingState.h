#ifndef PLAYINGSTATE_H
#define PLAYINGSTATE_H

#include "IGameState.h"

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

private:
    GameState nextState;
    // TODO: Add Player, Tilemap, etc. later
};

#endif // PLAYINGSTATE_H