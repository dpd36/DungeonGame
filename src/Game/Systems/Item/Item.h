#pragma once
/**
 * @file Item.h
 * @brief Represents a world item that can be picked up by the player.
 *
 * Items store:
 *   - World position (float-based)
 *   - Size (private constants)
 *   - Metadata (name, spriteId)
 *
 * @note 2026-03-13 (Rewrite)
 *       - Modernized to match Player/Enemy architecture
 *       - Added float-based GetWorldRect()
 *       - Added spriteId metadata
 *       - Added Apply(Player&) for pickup behavior
 */

#include <string>

class Player;

class Item
{
public:
    Item(float xPos, float yPos, const std::string& name, int spriteId = -1);

    // --- Position ---
    void SetPosition(float newX, float newY);
    float GetX() const { return x; }
    float GetY() const { return y; }

    // --- Size getters ---
    float GetWidth() const { return WIDTH; }
    float GetHeight() const { return HEIGHT; }

    // --- Float-based world rect ---
    void GetWorldRect(float& outX, float& outY, float& outW, float& outH) const;

    // --- Metadata ---
    const std::string& GetName() const { return itemName; }

    // --- Sprite ID ---
    int GetSpriteId() const { return spriteId; }
    void SetSpriteId(int id) { spriteId = id; }

    /**
     * @brief Applies the item's effect to the player.
     * @return true if the item should be removed from the world.
     *
     * Default behavior: item is consumed immediately.
     * Override in subclasses for custom behavior.
     */
    virtual bool Apply(Player& player);

    virtual ~Item() = default;

private:
    float x = 0.0f;
    float y = 0.0f;
    std::string itemName;

    int spriteId = -1;  // -1 = no sprite assigned yet

    // Private size constants
    static constexpr float WIDTH  = 32.0f;
    static constexpr float HEIGHT = 32.0f;
};
