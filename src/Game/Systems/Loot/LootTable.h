#pragma once
/**
 * @file LootTable.h
 * @brief Temporary minimal loot generation interface.
 *
 * Provides a simple method for generating a single item drop at a given
 * world position. This implementation is intentionally minimal and will
 * be replaced by a full Item Factory + Registry system in a future story.
 *
 * @note 2026-03-13 (Hotfix)
 *       Updated to restore compatibility with the modernized Item and
 *       ItemDropSystem architecture (SCRUM-119/120). Constructor
 *       calls and type usage were updated. This file is a temporary placeholder.
 */

#include <memory>

class Item;

class LootTable
{
public:
    /**
     * @brief Generates a single item drop at the given world position.
     * @param x World X coordinate.
     * @param y World Y coordinate.
     * @return A newly created Item instance, or nullptr if no drop occurs.
     *
     * @note Minimal implementation — will be replaced by a data-driven
     *       loot system using an Item Factory + Registry.
     */
    static std::unique_ptr<Item> GenerateLoot(float x, float y);
};
