#include "Button.h"

Button::Button(int x, int y, int width, int height)
{
    rect.x = x;
    rect.y = y;
    rect.w = width;
    rect.h = height;
}

void Button::Render(SDL_Renderer* renderer)
{
    // Base implementation: draw a simple rectangle
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    SDL_RenderFillRect(renderer, &rect);
}

bool Button::IsClicked(int mouseX, int mouseY) const
{
    return (mouseX >= rect.x && mouseX <= rect.x + rect.w &&
            mouseY >= rect.y && mouseY <= rect.y + rect.h);
}

bool Button::IsHovered(int mouseX, int mouseY) const
{
    return IsClicked(mouseX, mouseY);
}