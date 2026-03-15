#ifndef UIButton_H
#define UIButton_H

#include "Button.h"
#include <SDL2/SDL_ttf.h>
#include <string>

enum class ButtonState {
    NORMAL,
    HOVER,
    CLICKED
};

class UIButton : public Button {
public:
    UIButton(int x, int y, int width, int height, const std::string& text, TTF_Font* font, SDL_Renderer* renderer);
    ~UIButton();
    void Render(SDL_Renderer* renderer) override;
    bool IsClicked(int mouseX, int mouseY) const override;
    bool IsHovered(int mouseX, int mouseY) const override;
    
    void SetState(ButtonState state);
    ButtonState GetState() const;

private:
    std::string text;
    TTF_Font* font;
    SDL_Texture* textTexture;
    ButtonState state;
    SDL_Renderer* renderer;
};

#endif // UIButton_H