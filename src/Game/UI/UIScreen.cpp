#include "Game/UI/UIScreen.h"
#include "Game/UI/UIButton.h"
#include "ECS/Systems/UIInputSystem.h"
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
