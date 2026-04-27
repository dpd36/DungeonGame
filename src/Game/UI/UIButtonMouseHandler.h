#pragma once

#include <memory>
#include <vector>

class UIButton;

namespace ECS { class UIMouseInput; }

namespace Game
{
    // ========================================================================
    //  UIButtonMouseHandler
    // ------------------------------------------------------------------------
    //  Single Responsibility: resolves mouse input against a button list.
    //
    //  Given a mouse state and a vector of UIButtons, this class answers:
    //    • Which button (if any) is currently hovered? → HoverIndex()
    //    • Which button (if any) was clicked this frame? → ClickedIndex()
    //
    //  Hit-testing is performed via UIButton::GetHitRect(). Buttons that
    //  return nullptr from GetHitRect() are skipped — they are simply not
    //  interactive by mouse (e.g. labels, decorative buttons).
    //
    //  Open/Closed: new UIButton subclasses become mouse-interactive just by
    //  overriding GetHitRect() — no changes here are needed.
    //
    //  Usage (UIScreen::OnMouseInput):
    //      int hovered = UIButtonMouseHandler::HoverIndex(m_buttons, *mouse);
    //      int clicked = UIButtonMouseHandler::ClickedIndex(m_buttons, *mouse);
    // ========================================================================
    class UIButtonMouseHandler
    {
    public:
        // Returns the index of the first button whose hit rect contains the
        // current mouse cursor, or -1 if no button is hovered.
        static int HoverIndex(
            const std::vector<std::shared_ptr<UIButton>>& buttons,
            const ECS::UIMouseInput& mouse);

        // Returns the index of the first button that was left-clicked this
        // frame (cursor inside hit rect AND left button just pressed), or -1.
        static int ClickedIndex(
            const std::vector<std::shared_ptr<UIButton>>& buttons,
            const ECS::UIMouseInput& mouse);
    };

} // namespace Game
