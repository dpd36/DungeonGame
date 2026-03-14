/**
 * @file Item.cpp
 * @brief Implementation of the base Item class used for world pickups.
 *
 * Items represent simple world objects that the player can collide with
 * and consume. They store:
 *   - World position (float-based)
 *   - Size (private constants)
 *   - Metadata (name, spriteId)
 *
 * @note 2026-03-13 (Rewrite)
 *       - Modernized to match Player/Enemy architecture
 *       - Removed SDL dependencies
 *       - Added float-based GetWorldRect()
 *       - Added spriteId metadata
 *       - Added Apply(Player&) for pickup behavior
 */

#include "Game/Systems/Item/Item.h"
#include "Game/Player/Player.h"

// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------

Item::Item(float xPos, float yPos, const std::string& name, int spriteId)
    : x(xPos), y(yPos), itemName(name), spriteId(spriteId)
{
}

// ------------------------------------------------------------
// Position
// ------------------------------------------------------------

void Item::SetPosition(float newX, float newY)
{
    x = newX;
    y = newY;
}

// ------------------------------------------------------------
// World Rectangle (float-based)
// ------------------------------------------------------------

void Item::GetWorldRect(float& outX, float& outY, float& outW, float& outH) const
{
    outX = x - WIDTH * 0.5f;
    outY = y - HEIGHT * 0.5f;
    outW = WIDTH;
    outH = HEIGHT;
}

// ------------------------------------------------------------
// Item Effect (default behavior)
// ------------------------------------------------------------

bool Item::Apply(Player& player)
{
    // Default behavior: item is consumed immediately.
    // Override in subclasses for custom effects.
    return true;
}


