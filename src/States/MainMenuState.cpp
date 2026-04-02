#include "MainMenuState.h"
#include "../Buttons/UIButton.h"
#include "Engine/Rendering/Renderer.h"
#include <iostream>

MainMenuState::MainMenuState(SDL_Window* window, Renderer* renderer)
    :   renderer(renderer),
        window(window),
        selectedOption(0),
        nextState(GameState::NO_CHANGE),
        requestedAction(StateAction::NONE),
        startButton(nullptr),
        exitButton(nullptr),
        prevUpPressed(false),
        prevDownPressed(false),
        prevSelectedPressed(false),
        prevMouseLeftPressed(false)
{
    m_menuOptions = {"Start Game", "Exit"};
}

MainMenuState::~MainMenuState()
{
    delete startButton;
    delete exitButton;
}

void MainMenuState::Update(float deltaTime)
{
    // No dynamic elements to update in the main menu for now
}

void MainMenuState::Render(SDL_Renderer* sdlRenderer)
{
    // Delegate all rendering to the Renderer
    if (renderer) {
        renderer->RenderMainMenu(this);

        // Render buttons
        if (startButton) {
            startButton->Render(renderer->GetSDLRenderer());
        }
        if (exitButton) {
            exitButton->Render(renderer->GetSDLRenderer());
        }
    }
}

void MainMenuState::HandleEvents(const Uint8* keys)
{
    bool enterPressed = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER];
    bool upPressed = keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W];
    bool downPressed = keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S];

    // Handle keyboard navigation
    if (upPressed && !prevUpPressed) {
        selectedOption = (selectedOption - 1 + static_cast<int>(m_menuOptions.size())) % static_cast<int>(m_menuOptions.size());
    }

    if (downPressed && !prevDownPressed) {
        selectedOption = (selectedOption + 1) % static_cast<int>(m_menuOptions.size());
    }

    // Handle keyboard selection
    if (enterPressed && !prevSelectedPressed) {
        if (selectedOption == 0) {  // Start Game
            nextState = GameState::PLAYING;
        } else if (selectedOption == 1) {  // Exit
            requestedAction = StateAction::QUIT_APPLICATION;
        }
    }

    // Handle mouse clicks
    int mouseX, mouseY;
    SDL_GetMouseState(&mouseX, &mouseY);
    
    // Convert to logical coordinates
    int windowW, windowH;
    SDL_GetWindowSize(window, &windowW, &windowH);
    float scaleX = 800.0f / windowW;
    float scaleY = 600.0f / windowH;
    int logicalX = static_cast<int>(mouseX * scaleX);
    int logicalY = static_cast<int>(mouseY * scaleY);
    
    Uint32 mouseState = SDL_GetMouseState(nullptr, nullptr);
    bool leftClick = mouseState & SDL_BUTTON(SDL_BUTTON_LEFT);

    // Update button states
    if (startButton) {
        if (startButton->IsHovered(logicalX, logicalY)) {
            startButton->SetState(ButtonState::HOVER);
            selectedOption = 0;  // Update selection to match hover
            if (leftClick && !prevMouseLeftPressed) {
                startButton->SetState(ButtonState::CLICKED);
                nextState = GameState::PLAYING;
            }
        } else if (selectedOption == 0) {
            // Keyboard navigation - show hover state for selected option
            startButton->SetState(ButtonState::HOVER);
        } else {
            startButton->SetState(ButtonState::NORMAL);
        }
    }

    if (exitButton) {
        if (exitButton->IsHovered(logicalX, logicalY)) {
            exitButton->SetState(ButtonState::HOVER);
            selectedOption = 1;  // Update selection to match hover
            if (leftClick && !prevMouseLeftPressed) {
                exitButton->SetState(ButtonState::CLICKED);
                requestedAction = StateAction::QUIT_APPLICATION;
            }
        } else if (selectedOption == 1) {
            // Keyboard navigation - show hover state for selected option
            exitButton->SetState(ButtonState::HOVER);
        } else {
            exitButton->SetState(ButtonState::NORMAL);
        }
    }

    prevUpPressed = upPressed;
    prevDownPressed = downPressed;
    prevSelectedPressed = enterPressed;
    prevMouseLeftPressed = leftClick;
}

void MainMenuState::OnEnter()
{
    std::cout << "Entering Main Menu State" << std::endl;
    
    // Let the Renderer load and manage menu fonts
    if (renderer) {
        if (!renderer->LoadMenuFonts()) {
            std::cerr << "Failed to load menu fonts from Renderer" << std::endl;
        }

        // Get SDL_Renderer from the engine's Renderer
        SDL_Renderer* sdlRenderer = renderer->GetSDLRenderer();
        TTF_Font* menuFont = renderer->GetMenuFont();

        // Button positions
        const int buttonWidth = 250;
        const int buttonHeight = 40;
        const int centerX = 400 - buttonWidth / 2;
        const int startY = 300;
        const int exitY = 360;

        // Create buttons with the renderer's menu font
        startButton = new UIButton(centerX, startY, buttonWidth, buttonHeight, "Start Game", menuFont, sdlRenderer);
        exitButton = new UIButton(centerX, exitY, buttonWidth, buttonHeight, "Exit", menuFont, sdlRenderer);
    } else {
        std::cerr << "Renderer not initialized in MainMenuState::OnEnter" << std::endl;
    }
}

void MainMenuState::OnExit()
{
    std::cout << "Exiting Main Menu State" << std::endl;
    nextState = GameState::NO_CHANGE;
    requestedAction = StateAction::NONE;
}

GameState MainMenuState::GetNextState() const
{
    return nextState;
}

StateAction MainMenuState::GetRequestedAction() const
{
    return requestedAction;
} 