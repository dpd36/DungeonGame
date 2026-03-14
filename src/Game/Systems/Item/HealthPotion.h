#pragma once
/**
 * @file HealthPotion.h
 * @brief A simple consumable item that restores player health.
 *
 * @note Updated 2026-03-13 to match new Item architecture.
 */

#include "Game/Systems/Item/Item.h"

class Player;

class HealthPotion : public Item
{
public:
    HealthPotion(float x, float y, int healAmount, int spriteId = -1);

    /**
     * @brief Applies the potion effect to the player.
     * @return true (potion is always consumed)
     */
    bool Apply(Player& player) override;

private:
    int healAmount = 25;
};
