#include "UIButton.h"
#include <SDL2/SDL.h>

UIButton::UIButton(int x, int y, int width, int height, const std::string& text, TTF_Font* font, SDL_Renderer* renderer)
    : Button(x, y, width, height)
{
    // Additional initialization if needed
}
UIButton::~UIButton()
{
    if (textTexture) {
        SDL_DestroyTexture(textTexture);
    }
}

void UIButton::Render(SDL_Renderer* renderer)
{
    // Set button color (gray background)
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
    SDL_RenderFillRect(renderer, &rect);
    
    // Add white border
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

bool UIButton::IsClicked(int mouseX, int mouseY) const
{
    return (mouseX >= rect.x && mouseX <= rect.x + rect.w &&
            mouseY >= rect.y && mouseY <= rect.y + rect.h);
}

bool UIButton::IsHovered(int mouseX, int mouseY) const
{
    return IsClicked(mouseX, mouseY);
}