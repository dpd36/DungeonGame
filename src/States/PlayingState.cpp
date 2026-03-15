#include "PlayingState.h"
#include <iostream>

PlayingState::PlayingState() 
    : nextState(GameState::NO_CHANGE)
{
    // Initialize game-specific members here (e.g., player, enemies, level data)
}

void PlayingState::Update(float deltaTime)
{
    // Update game logic here (e.g., move player, check collisions, update enemies)
}

void PlayingState::Render(SDL_Renderer* renderer)
{
    // Render the game scene here (e.g., draw player, enemies, level)
}

void PlayingState::HandleEvents(const Uint8* keys)
{
    // Handle input for controlling the player and other game actions
}

void PlayingState::OnEnter()
{
    std::cout << "Entering Playing State" << std::endl;
}

void PlayingState::OnExit()
{
    std::cout << "Exiting Playing State" << std::endl;
    nextState = GameState::NO_CHANGE;
}

GameState PlayingState::GetNextState() const
{
    return nextState;
}