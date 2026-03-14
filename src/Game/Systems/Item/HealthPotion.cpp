/**
 * @file HealthPotion.cpp
 * @brief Implementation of a simple health-restoring item.
 */

#include "Game/Systems/Item/HealthPotion.h"
#include "Game/Player/Player.h"

HealthPotion::HealthPotion(float x, float y, int healAmount, int spriteId)
    : Item(x, y, "HealthPotion", spriteId),
      healAmount(healAmount)
{
}

bool HealthPotion::Apply(Player& player)
{
    // TEMP: No health system implemented yet.
    // Potion is consumed but has no effect.

    //player.AddHealth(healAmount);   // or whatever your Player uses
    return true;                    
}
