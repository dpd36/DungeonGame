#ifndef ITEM_H
#define ITEM_H
#include <SDL2/SDL.h>

class Player;

class Item
{
public: 
    Item(float xPos, float yPos);
    virtual ~Item() = default;

    virtual void Render(SDL_Renderer* renderer) const = 0;
    virtual bool Apply(Player& player) = 0;

    SDL_Rect GetRect() const;
    float GetX() const { return x; }
    float GetY() const { return y; }

protected: 
    float x = 0.0f;
    float y = 0.0f;

    static constexpr float WIDTH = 16.0f;
    static constexpr float HEIGHT = 16.0f;
};

#endif // ITEM_H