#include "UIManager.h"

UIManager::UIManager()
{
}

UIManager::~UIManager()
{
}

void UIManager::PushScreen(std::shared_ptr<UIScreen> s)
{
}

void UIManager::PopScreen()
{
}

void UIManager::Update(float dT)
{
}

void UIManager::Render(SDL_Renderer* renderer)
{
}

bool UIManager::HandleInput(const SDL_Event& event)
{
    return false;
}