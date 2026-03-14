#include "MainMenuState.h"
#include <iostream>

MainMenuState::MainMenuState(SDL_Renderer* renderer)
    :   m_renderer(renderer),
        titleFont(nullptr),
        menuFont(nullptr),
        selectedOption(0),
        nextState(GameState::MENU),
        prevUpPressed(false),
        prevDownPressed(false),
        prevSelectedPressed(false)
{
    m_menuOptions = {"Start Game", "Exit"};
}

MainMenuState::~MainMenuState()
{
    if (titleFont) {
        TTF_CloseFont(titleFont);
    }
    if (menuFont) {
        TTF_CloseFont(menuFont);
    }
}

void MainMenuState::Update(float deltaTime)
{
    // No dynamic elements to update in the main menu for now
}

void MainMenuState::Render(SDL_Renderer* renderer)
{
    // Clear the screen
    SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 255);
    SDL_RenderClear(m_renderer);

    // TODO: Render the title and menu options
}

void MainMenuState::HandleEvents(const Uint8* keys)
{
    bool enterPressed = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER];
    bool upPressed = keys[SDL_SCANCODE_UP];
    bool downPressed = keys[SDL_SCANCODE_DOWN];

    if (enterPressed && !prevSelectedPressed) {
        nextState = GameState::PLAYING;
    }

    if (upPressed && !prevUpPressed) {
        selectedOption = (selectedOption - 1 + m_menuOptions.size()) % m_menuOptions.size();
    }

    if (downPressed && !prevDownPressed) {
        selectedOption = (selectedOption + 1) % m_menuOptions.size();
    }
}

void MainMenuState::OnEnter()
{
    std::cout << "Entering Main Menu State" << std::endl;
}

void MainMenuState::OnExit()
{
    std::cout << "Exiting Main Menu State" << std::endl;
}

GameState MainMenuState::GetNextState() const
{
    return nextState;
}