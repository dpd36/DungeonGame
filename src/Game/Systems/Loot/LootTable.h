#ifndef LOOT_TABLE_H
#define LOOT_TABLE_H

#include <vector>
#include <memory>

class Item;

class LootTable
{
public:
    virtual ~LootTable() = default;

    virtual std::vector<std::unique_ptr<Item>> GenerateLoot(float dropX, float dropY) const = 0;
};

class BasicEnemyLootTable : public LootTable
{
public:
    BasicEnemyLootTable() = default;
    
    // Override the GenerateLoot method
    std::vector<std::unique_ptr<Item>> GenerateLoot(float dropX, float dropY) const override;
};

#endif // LOOT_TABLE_Hs