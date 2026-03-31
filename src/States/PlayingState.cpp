#include "PlayingState.h"
#include <iostream>

PlayingState::PlayingState() 
    : nextState(GameState::NO_CHANGE),
    requestedAction(StateAction::NONE),
    prevPausePressed(false)
{
    // Initialize game-specific members here (e.g., player, enemies, level data)
}

void PlayingState::Update(float deltaTime)
{
     (void)deltaTime;
    // Update game logic here (e.g., move player, check collisions, update enemies)
}

void PlayingState::Render(SDL_Renderer* renderer)
{
      (void)renderer;
    // Render the game scene here (e.g., draw player, enemies, level)
}

void PlayingState::HandleEvents(const Uint8* keys)
{
        bool pausePressed = keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_P];
    // Handle input for controlling the player and other game actions
    if (pausePressed && !prevPausePressed)
    {
        nextState = GameState::PAUSED;
        requestedAction = StateAction::NONE;
        // Requests transition into PauseState on a key press edge,
        // which prevents repeated triggering while the key is held down.
    }

    prevPausePressed = pausePressed;
    // Stores the previous key state to support responsive one-shot pause input.
}

void PlayingState::OnEnter()
{
    std::cout << "Entering Playing State" << std::endl;
    nextState = GameState::NO_CHANGE;
    requestedAction = StateAction::NONE;
    prevPausePressed = false;
    // Resets transient state on enter so this state always starts from a clean transition baseline.
}

void PlayingState::OnExit()
{
    std::cout << "Exiting Playing State" << std::endl;
    nextState = GameState::NO_CHANGE;
     requestedAction = StateAction::NONE;
    prevPausePressed = false;
    // Clears transition flags on exit so old input does not leak into the next active state.
}

GameState PlayingState::GetNextState() const
{
    return nextState;
}

StateAction PlayingState::GetRequestedAction() const
{
    return requestedAction;
    // Returns the current action request in a generic form,
    // which keeps PlayingState independent from the controller implementation.
}