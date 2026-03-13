#ifndef IGAMESTATE_H
#define IGAMESTATE_H

#include "SDL2/SDL.h"

enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER,
    NO_CHANGE
};

class IGameState
{
public:
    virtual ~IGameState() = default;

    virtual void update(float deltaTime) = 0;
    virtual void render(SDL_Renderer* renderer) = 0;
    virtual void handleEvents(const Uint8 keys) = 0;

    virtual void onEnter() = 0;
    virtual void onExit() = 0;

    virtual GameState GetNextState() const = 0;
};

#endif // IGAMESTATE_H