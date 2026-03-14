/**
 * @file LootTable.cpp
 * @brief Temporary minimal patch to restore compatibility with the new Item system.
 *
 * @note 2026-03-13 (Hotfix)
 *       This file was updated to ensure the game compiles and runs after the
 *       modernization of the Item and ItemDropSystem architecture (SCRUM-119/120).
 *       Constructor calls and type usage were updated. A full replacement with a 
 *       data-driven Item Factory + Registry system is planned in a future story.
 */

#include "Game/Systems/Loot/LootTable.h"
#include "Game/Systems/Item/HealthPotion.h"
#include <memory>
#include <random>

std::unique_ptr<Item> LootTable::GenerateLoot(float x, float y)
{
    // TEMPORARY: simple 50/50 drop
    int roll = rand() % 100;

    if (roll < 50)
    {
        // Updated constructor:
        // HealthPotion(float x, float y, int healAmount, int spriteId)
        return std::make_unique<HealthPotion>(x, y, 25, 12);
    }

    // No drop
    return nullptr;
}
