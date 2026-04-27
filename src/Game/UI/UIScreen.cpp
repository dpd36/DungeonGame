#include "Game/UI/UIScreen.h"
#include "Game/UI/UIButton.h"
#include "Game/UI/UIButtonMouseHandler.h"
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/UIMouseInput.h"
#include "ECS/Systems/RendererSystem.h"
#include <SDL.h>

// ============================================================================
// Default Input Handling (Button Navigation)
// ============================================================================
void UIScreen::OnInput(ECS::UIInputSystem* inputSystem)
{
    if (!inputSystem)
        return;

    // Only handle button navigation if buttons exist
    if (!m_buttons.empty())
    {
        if (inputSystem->IsKeyPressed(SDL_SCANCODE_UP))
            SelectPreviousButton();

        else if (inputSystem->IsKeyPressed(SDL_SCANCODE_DOWN))
            SelectNextButton();

        else if (inputSystem->IsKeyPressed(SDL_SCANCODE_RETURN))
            ActivateSelectedButton();
    }
}

// ============================================================================
// Mouse Input Handling
// ============================================================================
void UIScreen::OnMouseInput(ECS::UIMouseInput* mouse)
{
    if (!mouse || m_buttons.empty())
        return;

    // Hover: update selection to whichever button the cursor is over.
    const int hovered = Game::UIButtonMouseHandler::HoverIndex(m_buttons, *mouse);
    if (hovered != -1)
        m_selectedButton = hovered;

    // Click: activate the button under the cursor on left press.
    const int clicked = Game::UIButtonMouseHandler::ClickedIndex(m_buttons, *mouse);
    if (clicked != -1)
    {
        m_selectedButton = clicked;
        ActivateSelectedButton();
    }
}

// ============================================================================
// Button Management
// ============================================================================
void UIScreen::AddButton(std::shared_ptr<UIButton> button)
{
    m_buttons.push_back(std::move(button));
}

void UIScreen::RenderButtons(Game::RendererSystem* rendererSystem)
{
    for (int i = 0; i < (int)m_buttons.size(); ++i)
    {
        bool selected = (i == m_selectedButton);
        m_buttons[i]->OnRender(rendererSystem, selected);
    }
}

// ============================================================================
// Navigation Helpers
// ============================================================================
void UIScreen::SelectNextButton()
{
    if (m_buttons.empty())
        return;

    m_selectedButton++;
    if (m_selectedButton >= (int)m_buttons.size())
        m_selectedButton = 0;
}

void UIScreen::SelectPreviousButton()
{
    if (m_buttons.empty())
        return;

    m_selectedButton--;
    if (m_selectedButton < 0)
        m_selectedButton = (int)m_buttons.size() - 1;
}

void UIScreen::ActivateSelectedButton()
{
    if (m_buttons.empty())
        return;

    m_buttons[m_selectedButton]->OnActivate();
}
