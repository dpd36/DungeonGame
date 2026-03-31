/**
 * @file ItemDropSystem.cpp
 * @brief Implementation of the world item management subsystem.
 *
 * Responsibilities:
 *   - Maintain ownership of all active items
 *   - Perform float-based collision checks with the Player
 *   - Remove consumed items
 *   - Provide temporary rendering (simple colored boxes)
 *
 * @note 2026-03-13 (Rewrite)
 *       This file was fully modernized to remove legacy SDL usage
 *       from gameplay logic and align with the new Engine/Game architecture.
 */

#include "Game/Systems/Item/ItemDropSystem.h"
#include "Game/Systems/Item/Item.h"
#include "Game/Player/Player.h"

#include <iostream>
#include <SDL2/SDL.h> // Only used for temporary rendering

// ------------------------------------------------------------
// Constructor / Destructor
// ------------------------------------------------------------

ItemDropSystem::ItemDropSystem()
{
    std::cout << "[ItemDropSystem] Initialized\n";
}

ItemDropSystem::~ItemDropSystem()
{
    std::cout << "[ItemDropSystem] Destroyed (" 
              << items.size() << " items cleaned up)\n";
}

// ------------------------------------------------------------
// Item Management
// ------------------------------------------------------------

void ItemDropSystem::AddItem(std::unique_ptr<Item> item)
{
    if (!item)
    {
        std::cerr << "[ItemDropSystem] Warning: Attempted to add null item\n";
        return;
    }

    std::cout << "[ItemDropSystem] Added item (now " 
              << items.size() + 1 << " items)\n";

    items.push_back(std::move(item));
}
void ItemDropSystem::Clear()
{
    std::cout << "[ItemDropSystem] Clearing " << items.size() << " items\n";

    items.clear();
    // Removes all items safely using vector::clear(),
    // which automatically destroys unique_ptr elements without copy issues.
}

// ------------------------------------------------------------
// Collision Handling
// ------------------------------------------------------------
void ItemDropSystem::CheckPlayerCollisions(Player& player)
{
    // Player bounding box
    AABB pbox = player.GetAABB();
    float px = pbox.x;
    float py = pbox.y;
    float pw = pbox.w;
    float ph = pbox.h;

    // Iterate items
    for (auto it = items.begin(); it != items.end(); )
    {
        // Item bounding box
        AABB ibox = (*it)->GetAABB();
        float ix = ibox.x;
        float iy = ibox.y;
        float iw = ibox.w;
        float ih = ibox.h;

        // AABB overlap test
        bool overlap =
            px < ix + iw &&
            px + pw > ix &&
            py < iy + ih &&
            py + ph > iy;

        if (overlap)
        {
            std::cout << "[ItemDropSystem] Player touched item\n";

            bool consumed = (*it)->Apply(player);

            if (consumed)
            {
                std::cout << "[ItemDropSystem] Item consumed, removing\n";
                it = items.erase(it);
                continue;
            }
        }

        ++it;
    }
}


// ------------------------------------------------------------
// Temporary Rendering (to be replaced by SpriteRenderer)
// ------------------------------------------------------------

void ItemDropSystem::Render(SDL_Renderer* renderer) const
{
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

    for (const auto& item : items)
    {
        AABB rect = item->GetAABB();
        float x = rect.x;
        float y = rect.y;
        float w = rect.w;
        float h = rect.h;

        SDL_Rect r = {
            static_cast<int>(x),
            static_cast<int>(y),
            static_cast<int>(w),
            static_cast<int>(h)
        };

        SDL_RenderFillRect(renderer, &r);
    }
}

