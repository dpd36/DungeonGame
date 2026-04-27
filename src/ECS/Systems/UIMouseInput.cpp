#include "UIMouseInput.h"

namespace ECS
{
    void UIMouseInput::BeginFrame()
    {
        m_prevLeftHeld = m_leftHeld;
    }

    void UIMouseInput::Update()
    {
        const Uint32 buttons = SDL_GetMouseState(&m_x, &m_y);
        m_leftHeld = (buttons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
    }

    bool UIMouseInput::IsLeftPressed() const
    {
        return m_leftHeld && !m_prevLeftHeld;
    }

    bool UIMouseInput::IsLeftHeld() const
    {
        return m_leftHeld;
    }

    bool UIMouseInput::IsLeftReleased() const
    {
        return !m_leftHeld && m_prevLeftHeld;
    }

} // namespace ECS
