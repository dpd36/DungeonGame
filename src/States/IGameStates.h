#ifndef IGAMESTATES_H
#define IGAMESTATES_H

#include "SDL2/SDL.h"

enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

class IGameStates
{
public:
    virtual ~IGameStates() = default;

    virtual void update() = 0;
    virtual void render() = 0;
    virtual void handleEvents(SDL_Event& event) = 0;

    virtual void onEnter() = 0;
    virtual void onExit() = 0;

    virtual GameState GetNextState() const = 0;
};

#endif // IGAMESTATES_H