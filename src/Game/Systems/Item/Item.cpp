/**
 * Item.cpp
 * --------
 * Implements the base Item class used for world pickups.
 *
 * Architectural Role:
 *   • Pure game-logic object (no SDL, no rendering).
 *   • Represents a simple pickup in the world with:
 *       - World position (float-based)
 *       - Fixed-size collision bounds
 *       - Metadata (name, spriteId)
 *   • Exposes a float-based AABB for collision with the player.
 *
 * Responsibilities:
 *   • Store item metadata and world position.
 *   • Provide an AABB for pickup detection.
 *   • Define default pickup behavior via Apply(Player&).
 *
 * Non‑Responsibilities:
 *   • Rendering (handled by Renderer/TextureManager).
 *   • Physics or movement (items are static).
 *   • Inventory logic (handled by higher-level systems).
 */

#include "Game/Systems/Item/Item.h"
#include "Game/Player/Player.h"

// ============================================================================
// Constructor
// ============================================================================
Item::Item(float xPos, float yPos, const std::string& name, int spriteId)
    : x(xPos), y(yPos), itemName(name), spriteId(spriteId)
{
}

// ============================================================================
// Position
// ============================================================================
void Item::SetPosition(float newX, float newY)
{
    x = newX;
    y = newY;
}

// ============================================================================
// AABB (float-based)
// ----------------------------------------------------------------------------
// Returns a world-space bounding box centered on the item.
// ============================================================================
AABB Item::GetAABB() const
{
    return {
        x - WIDTH  * 0.5f,   // top-left X
        y - HEIGHT * 0.5f,   // top-left Y
        WIDTH,
        HEIGHT
    };
}

// ============================================================================
// Apply (default pickup behavior)
// ----------------------------------------------------------------------------
// Called when the player collides with the item. Subclasses override this
// to implement custom effects (healing, buffs, currency, etc.).
//
// Return:
//   true  → item should be consumed/removed
//   false → item persists in the world
// ============================================================================
bool Item::Apply(Player& /*player*/)
{
    return true; // default: consumed immediately
}




