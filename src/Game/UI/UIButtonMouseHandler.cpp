#include "Game/UI/UIButtonMouseHandler.h"
#include "Game/UI/UIButton.h"
#include "ECS/Systems/UIMouseInput.h"
#include <SDL2/SDL.h>

namespace Game
{
    namespace
    {
        bool ContainsPoint(const SDL_Rect& rect, int x, int y)
        {
            return x >= rect.x
                && x <  rect.x + rect.w
                && y >= rect.y
                && y <  rect.y + rect.h;
        }
    }

    int UIButtonMouseHandler::HoverIndex(
        const std::vector<std::shared_ptr<UIButton>>& buttons,
        const ECS::UIMouseInput& mouse)
    {
        const int mx = mouse.GetX();
        const int my = mouse.GetY();

        for (int i = 0; i < static_cast<int>(buttons.size()); ++i)
        {
            const SDL_Rect* rect = buttons[i]->GetHitRect();
            if (rect && ContainsPoint(*rect, mx, my))
                return i;
        }

        return -1;
    }

    int UIButtonMouseHandler::ClickedIndex(
        const std::vector<std::shared_ptr<UIButton>>& buttons,
        const ECS::UIMouseInput& mouse)
    {
        if (!mouse.IsLeftPressed())
            return -1;

        return HoverIndex(buttons, mouse);
    }

} // namespace Game
