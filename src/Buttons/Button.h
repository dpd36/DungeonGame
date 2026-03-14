#ifndef BUTTON_H
#define BUTTON_H

#include <SDL2/SDL.h>

class Button {
public:
    Button(int x, int y, int width, int height);
    ~Button() = default;
    virtual void Render(SDL_Renderer* renderer);
    virtual bool IsClicked(int mouseX, int mouseY) const;
    virtual bool IsHovered(int mouseX, int mouseY) const;
protected:
    SDL_Rect rect;
};

#endif // BUTTON_H