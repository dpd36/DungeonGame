#ifndef ITEM_DROP_SYSTEM_H
#define ITEM_DROP_SYSTEM_H

#include <vector>
#include <memory>
#include <SDL2/SDL.h>

// Forward declarations
class Item;
class Player;

class ItemDropSystem
{
public:
    // Constructor - initializes empty item list
    ItemDropSystem();
    
    // Destructor - cleans up all items
    ~ItemDropSystem();

    // Add a newly dropped item to the system
    void AddItem(std::unique_ptr<Item> item);

    // Render all items on screen
    void Render(SDL_Renderer* renderer) const;

    // Check if player collides with any items and apply their effects
    void CheckPlayerCollisions(Player& player);

    // Debug: get count of items on map
    size_t GetItemCount() const { return items.size(); }

private:
    // Vector of unique_ptr = automatic cleanup when items are removed
    std::vector<std::unique_ptr<Item>> items;
};

#endif // ITEM_DROP_SYSTEM_H
