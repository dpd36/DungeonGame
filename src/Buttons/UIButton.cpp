#include "UIButton.h"
#include <SDL2/SDL.h>

UIButton::UIButton(int x, int y, int width, int height, const std::string& text, TTF_Font* font, SDL_Renderer* renderer)
    : Button(x, y, width, height), text(text), font(font), textTexture(nullptr), state(ButtonState::NORMAL), renderer(renderer)
{
    if (font && !text.empty()) {
        SDL_Color white = {255, 255, 255, 255};
        SDL_Surface* surface = TTF_RenderText_Solid(font, text.c_str(), white);
        if (surface) {
            textTexture = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_FreeSurface(surface);
        }
    }
}

UIButton::~UIButton()
{
    if (textTexture) {
        SDL_DestroyTexture(textTexture);
    }
}

void UIButton::Render(SDL_Renderer* renderer)
{
    // Set color based on state
    SDL_Color bgColor;
    switch (state) {
        case ButtonState::NORMAL:
            bgColor = {100, 100, 100, 255}; // Gray
            break;
        case ButtonState::HOVER:
            bgColor = {150, 150, 150, 255}; // Lighter gray
            break;
        case ButtonState::CLICKED:
            bgColor = {200, 200, 200, 255}; // Even lighter
            break;
    }
    
    SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    SDL_RenderFillRect(renderer, &rect);
    
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &rect);
    
    // Render text if available
    if (textTexture) {
        int textW, textH;
        SDL_QueryTexture(textTexture, nullptr, nullptr, &textW, &textH);
        SDL_Rect textRect = {
            rect.x + (rect.w - textW) / 2,
            rect.y + (rect.h - textH) / 2,
            textW,
            textH
        };
        SDL_RenderCopy(renderer, textTexture, nullptr, &textRect);
    }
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

void UIButton::SetState(ButtonState state)
{
    this->state = state;
}

ButtonState UIButton::GetState() const
{
    return state;
}