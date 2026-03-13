#include "Game/Systems/Item/ItemDropSystem.h"
#include "Game/Systems/Item/Item.h"
#include "Game/Player/Player.h"

#include <iostream>


ItemDropSystem::ItemDropSystem()
    : items()  // Empty vector of items
{
    std::cout << "[ItemDropSystem] Initialized" << std::endl;
}

ItemDropSystem::~ItemDropSystem()
{
    std::cout << "[ItemDropSystem] Destroyed (" << items.size() << " items cleaned up)" << std::endl;
    // Vector destructor handles cleanup automatically
}

void ItemDropSystem::AddItem(std::unique_ptr<Item> item)
{
    if (!item) {
        std::cerr << "[ItemDropSystem] Warning: Attempted to add null item" << std::endl;
        return;
    }
    
    std::cout << "[ItemDropSystem] Added item (now " << items.size() + 1 << " items)" << std::endl;
    items.push_back(std::move(item));  // move = transfer ownership
}

void ItemDropSystem::Render(SDL_Renderer* renderer) const
{
    // Iterate through all items and call their Render method
    for (const auto& item : items) {
        item->Render(renderer);  // Virtual function - calls the correct type's Render
    }
}

void ItemDropSystem::CheckPlayerCollisions(Player& player)
{
    // Get player's collision rectangle
    SDL_Rect playerRect = {
        static_cast<int>(player.GetX()),
        static_cast<int>(player.GetY()),
        static_cast<int>(player.width),
        static_cast<int>(player.height)
    };

    // Check each item - using iterator to safely remove during iteration
    for (auto it = items.begin(); it != items.end(); )
    {
        SDL_Rect itemRect = (*it)->GetRect();
        
        // Check if rectangles overlap (collision detected)
        if (SDL_HasIntersection(&playerRect, &itemRect))
        {
            std::cout << "[ItemDropSystem] Collision! Player touched item" << std::endl;
            
            // Apply the item effect to the player
            bool shouldRemove = (*it)->Apply(player);
            
            // If item was consumed (Apply returned true), remove it
            if (shouldRemove) {
                std::cout << "[ItemDropSystem] Item consumed, removing from map" << std::endl;
                it = items.erase(it);  // erase returns next iterator
                continue;
            }
        }
        
        ++it;  // Move to next item
    }
}