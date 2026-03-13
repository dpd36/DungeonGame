#ifndef IGAMESTATE_H
#define IGAMESTATE_H

#include "SDL2/SDL.h"

enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

class IGameState
{
public:
    virtual ~IGameState() = default;

    virtual void update() = 0;
    virtual void render() = 0;
    virtual void handleEvents(SDL_Event& event) = 0;

    virtual void onEnter() = 0;
    virtual void onExit() = 0;

    virtual GameState GetNextState() const = 0;
};

#endif // IGAMESTATE_H