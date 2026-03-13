#include "Game/Systems/Item/HealthPotion.h"
#include "Game/Player/Player.h"

#include <iostream>


HealthPotion::HealthPotion(float xPos, float yPos)
    : Item(xPos, yPos)
{
}

void HealthPotion::Render(SDL_Renderer* renderer) const
{
    // Draw as a red square
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_Rect rect = GetRect();
    SDL_RenderFillRect(renderer, &rect);
}

bool HealthPotion::Apply(Player& player)
{
    std::cout << "[HealthPotion] Player picked up health potion" << std::endl;
    return true;  // Item consumed
}
