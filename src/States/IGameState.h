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

// Defines high-level state outcomes without coupling states directly to game systems,
enum class StateAction {
    NONE,
    RESUME_GAME,
    RESTART_RUN,
    OPEN_MAIN_MENU,
    QUIT_APPLICATION
};

class IGameState
{
public:
    virtual ~IGameState() = default;

    virtual void Update(float deltaTime) = 0;
    virtual void Render(SDL_Renderer* renderer) = 0;
    virtual void HandleEvents(const Uint8* keys) = 0;

    virtual void OnEnter() = 0;
    virtual void OnExit() = 0;

    virtual GameState GetNextState() const = 0;
    // Exposes the state's requested outcome in a generic way,
    virtual StateAction GetRequestedAction() const = 0;
};

#endif // IGAMESTATE_H