#pragma once

#include <string>
#include "Engine/Physics/CollisionSystem.h"   // For AABB

class Player;

/**
 * Item
 * ----
 * Pure game-logic representation of a world pickup.
 *
 * Architectural Role:
 *   • Represents a static pickup object in the world.
 *   • Stores world position, metadata, and a fixed-size collision box.
 *   • Exposes a float-based AABB for collision with the player.
 *
 * Responsibilities:
 *   • Hold item metadata (name, spriteId).
 *   • Provide world-space position and bounding box.
 *   • Define pickup behavior via Apply(Player&).
 *
 * Non‑Responsibilities:
 *   • Rendering (handled by Renderer/TextureManager).
 *   • Physics or movement (items are static).
 *   • Inventory management (handled by higher-level systems).
 */
class Item
{
public:
    Item(float xPos, float yPos, const std::string& name, int spriteId = -1);
    virtual ~Item() = default;

    // ------------------------------------------------------------------------
    // Position
    // ------------------------------------------------------------------------
    void SetPosition(float newX, float newY);
    float GetX() const { return x; }
    float GetY() const { return y; }

    // ------------------------------------------------------------------------
    // Size (fixed per item type)
    // ------------------------------------------------------------------------
    float GetWidth()  const { return WIDTH; }
    float GetHeight() const { return HEIGHT; }

    /**
     * GetAABB
     * -------
     * Returns the item's world-space bounding box (float-based).
     *
     * Used by:
     *   • CollisionSystem (pickup detection)
     *   • Renderer (converted to SDL_Rect)
     */
    AABB GetAABB() const;

    // ------------------------------------------------------------------------
    // Metadata
    // ------------------------------------------------------------------------
    const std::string& GetName() const { return itemName; }

    int  GetSpriteId() const { return spriteId; }
    void SetSpriteId(int id) { spriteId = id; }

    /**
     * Apply
     * -----
     * Applies the item's effect to the player.
     *
     * Return:
     *   true  → item should be removed from the world
     *   false → item persists
     *
     * Default behavior: consumed immediately.
     * Subclasses override this for custom effects.
     */
    virtual bool Apply(Player& player);

private:
    // World position (centered)
    float x = 0.0f;
    float y = 0.0f;

    // Metadata
    std::string itemName;
    int spriteId = -1;  // -1 = no sprite assigned

    // Fixed item size (world units)
    static constexpr float WIDTH  = 32.0f;
    static constexpr float HEIGHT = 32.0f;
};

