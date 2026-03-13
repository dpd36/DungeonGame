#include "Game/Systems/Loot/LootTable.h"
#include "Game/Systems/Item/Item.h"
#include "Game/Systems/Item/HealthPotion.h"

#include <cstdlib>
#include <iostream>

std::vector<std::unique_ptr<Item>> BasicEnemyLootTable::GenerateLoot(float dropX, float dropY) const
{
    std::vector<std::unique_ptr<Item>> loot;  // Start with empty list
    
    // Generate random number 0-99
    int roll = rand() % 100;
    
    std::cout << "[BasicEnemyLootTable] Rolling for loot (roll=" << roll << ")" << std::endl;
    
    // 70% chance to drop health potion
    if (roll < 70) {
        loot.push_back(std::make_unique<HealthPotion>(dropX, dropY));
    }
    else {
        std::cout << "[BasicEnemyLootTable] No loot dropped" << std::endl;
    }
    
    return loot;  // Return the loot vector (could be empty or have items)
}
