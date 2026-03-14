#ifndef UIButton_H
#define UIButton_H

#include "Button.h"

class UIButton : public Button {
public:
    UIButton(int x, int y, int width, int height);
    ~UIButton() = default;
    void Render(SDL_Renderer* renderer) override;
    bool IsClicked(int mouseX, int mouseY) const override;
    bool IsHovered(int mouseX, int mouseY) const override;
};

#endif // UIButton_H