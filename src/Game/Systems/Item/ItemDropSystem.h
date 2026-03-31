#pragma once
/**
 * @file ItemDropSystem.h
 * @brief Manages all world items: spawning, ownership, collision, and removal.
 *
 * This subsystem owns all Item instances currently active in the world.
 * It provides:
 *   - Safe item creation and ownership via std::unique_ptr
 *   - Float-based collision checks with the Player
 *   - Removal of consumed items
 *   - A temporary rendering hook (to be replaced by SpriteRenderer)
 *
 * @note 2026-03-13 (Rewrite)
 *       - Removed SDL_Rect usage
 *       - Removed item->Render() virtual calls
 *       - Added float-based collision
 *       - Added GetItems() accessor for Game::Render
 *       - Modernized to match new Engine/Game architecture
 */

#include <vector>
#include <memory>

class Item;
class Player;
struct SDL_Renderer;

class ItemDropSystem
{
public:
    ItemDropSystem();
    ~ItemDropSystem();

    /**
     * @brief Adds a new item to the world.
     * Ownership is transferred into the system.
     */
    void AddItem(std::unique_ptr<Item> item);

    /**
     * @brief Checks for collisions between the player and all items.
     * If an item is consumed, it is removed from the world.
     */
    void CheckPlayerCollisions(Player& player);

    /**
     * @brief Temporary rendering function.
     * Draws simple colored boxes until SpriteRenderer is integrated.
     */
    void Render(SDL_Renderer* renderer) const;

    /**
     * @brief Provides read-only access to all active items.
     * Used by Game::Render for temporary rendering.
     */
    const std::vector<std::unique_ptr<Item>>& GetItems() const { return items; }

    void Clear();
// Clears all dropped items from the system,
// which gives GameControlLoop a clean reset hook without exposing internal storage details.

private:
    std::vector<std::unique_ptr<Item>> items;
};
