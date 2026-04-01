#ifndef PLAYINGSTATE_H
#define PLAYINGSTATE_H

#include "IGameState.h"
#include <cstddef>
#include <vector>
#include <memory>

// Forward declarations
class Player;
class Enemy;
class Tilemap;
class ItemDropSystem;
class Renderer;

class PlayingState : public IGameState {
public:
    PlayingState(Player* player, std::vector<Enemy>* enemies, Tilemap* tilemap, 
                 ItemDropSystem* dropSystem, Renderer* renderer);
    ~PlayingState() = default;

    void Update(float deltaTime) override;
    void Render(SDL_Renderer* renderer) override;
    void HandleEvents(const Uint8* keys) override;

    void OnEnter() override;
    void OnExit() override;

    GameState GetNextState() const override;
    StateAction GetRequestedAction() const override;
    
private:
    GameState nextState;
    StateAction requestedAction;
    bool prevPausePressed;

    // Game systems (borrowed references)
    Player* player;
    std::vector<Enemy>* enemies;
    Tilemap* tilemap;
    ItemDropSystem* dropSystem;
    Renderer* renderer;
};

#endif // PLAYINGSTATE_H