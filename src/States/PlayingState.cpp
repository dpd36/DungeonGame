#include "PlayingState.h"
#include "../Game/Player/Player.h"
#include "../Game/Systems/Enemy/Enemy.h"
#include "../Game/World/Tilemap.h"
#include "../Game/Systems/Item/ItemDropSystem.h"
#include "../Engine/Rendering/Renderer.h"
#include "../Game/World/SpawnSafetySystem.h"
#include "../Engine/Physics/CollisionSystem.h"
#include <iostream>
#include <SDL2/SDL.h>

PlayingState::PlayingState(Player* player, std::vector<Enemy>* enemies, Tilemap* tilemap,
                           ItemDropSystem* dropSystem, Renderer* renderer)
    : player(player),
      enemies(enemies),
      tilemap(tilemap),
      dropSystem(dropSystem),
      renderer(renderer),
      nextState(GameState::NO_CHANGE),
      requestedAction(StateAction::NONE),
      prevPausePressed(false)
{
}

void PlayingState::Update(float deltaTime)
{
    if (!player || !enemies || !tilemap)
        return;

    // Update player input
    player->UpdateInput();

    // Enemy AI runs in variable timestep (uses player position for decisions)
    for (auto& enemy : *enemies)
        enemy.Update(deltaTime, *player);
}

void PlayingState::Render(SDL_Renderer* sdlRenderer)
{
    if (!renderer || !player || !enemies || !tilemap)
        return;

    // TEMPORARY GROUND (until tilemap rendering is complete)
    SDL_Rect ground = {0, 560, 800, 40};
    SDL_SetRenderDrawColor(sdlRenderer, 0, 255, 0, 255);
    SDL_RenderFillRect(sdlRenderer, &ground);

    // Player
    if (player)
        renderer->RenderPlayer(*player);

    // Enemies
    renderer->RenderEnemies(*enemies);

    // Items
    if (dropSystem)
        renderer->RenderItems(dropSystem->GetItems());
}

void PlayingState::HandleEvents(const Uint8* keys)
{
    bool pausePressed = keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_P];
    
    if (pausePressed && !prevPausePressed)
    {
        nextState = GameState::PAUSED;
    }

    prevPausePressed = pausePressed;
}

void PlayingState::OnEnter()
{
    std::cout << "Entering Playing State" << std::endl;
    nextState = GameState::NO_CHANGE;
    requestedAction = StateAction::NONE;
    prevPausePressed = false;
}

void PlayingState::OnExit()
{
    std::cout << "Exiting Playing State" << std::endl;
    nextState = GameState::NO_CHANGE;
    requestedAction = StateAction::NONE;
    prevPausePressed = false;
}

GameState PlayingState::GetNextState() const
{
    return nextState;
}

StateAction PlayingState::GetRequestedAction() const
{
    return requestedAction;
}