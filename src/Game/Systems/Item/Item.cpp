#include "Game/Systems/Item/Item.h"


Item::Item(float xPos, float yPos)
    : x(xPos), y(yPos)
{

}

SDL_Rect Item::GetRect() const
{
    return {
        static_cast<int>(x - WIDTH / 2.0f),
        static_cast<int>(y - HEIGHT / 2.0f),
        static_cast<int>(WIDTH),
        static_cast<int>(HEIGHT)
    };
}