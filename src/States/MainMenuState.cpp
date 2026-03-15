#include "MainMenuState.h"
#include "../Buttons/UIButton.h"
#include <iostream>

MainMenuState::MainMenuState(SDL_Renderer* renderer)
    :   m_renderer(renderer),
        titleFont(nullptr),
        menuFont(nullptr),
        selectedOption(0),
        nextState(GameState::MENU),
        startButton(nullptr),
        exitButton(nullptr),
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
    delete startButton;
    delete exitButton;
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

    if (titleFont) {
        SDL_Color white = {255, 255, 255, 255};
        SDL_Surface* titleSurface = TTF_RenderText_Solid(titleFont, "Dungeon Game", white);
        if (titleSurface) {
            SDL_Texture* titleTexture = SDL_CreateTextureFromSurface(m_renderer, titleSurface);
            if (titleTexture) {
                SDL_Rect titleRect = {400 - titleSurface->w / 2, 100, titleSurface->w, titleSurface->h};
                SDL_RenderCopy(m_renderer, titleTexture, nullptr, &titleRect);
                SDL_DestroyTexture(titleTexture);
            }
            SDL_FreeSurface(titleSurface);
        }
    }

    // Render buttons
    if (startButton) {
        startButton->Render(renderer);
    }
    if (exitButton) {
        exitButton->Render(renderer);
    }

    // Render button text
    if (menuFont) {
        SDL_Color white = {255, 255, 255, 255};
        
        // Start Game text
        SDL_Surface* startSurface = TTF_RenderText_Solid(menuFont, "Start Game", white);
        if (startSurface) {
            SDL_Texture* startTexture = SDL_CreateTextureFromSurface(m_renderer, startSurface);
            if (startTexture) {
                SDL_Rect startRect = {350 + (100 - startSurface->w) / 2, 300 + (30 - startSurface->h) / 2, startSurface->w, startSurface->h};
                SDL_RenderCopy(m_renderer, startTexture, nullptr, &startRect);
                SDL_DestroyTexture(startTexture);
            }
            SDL_FreeSurface(startSurface);
        }
        
        // Exit text
        SDL_Surface* exitSurface = TTF_RenderText_Solid(menuFont, "Exit", white);
        if (exitSurface) {
            SDL_Texture* exitTexture = SDL_CreateTextureFromSurface(m_renderer, exitSurface);
            if (exitTexture) {
                SDL_Rect exitRect = {350 + (100 - exitSurface->w) / 2, 350 + (30 - exitSurface->h) / 2, exitSurface->w, exitSurface->h};
                SDL_RenderCopy(m_renderer, exitTexture, nullptr, &exitRect);
                SDL_DestroyTexture(exitTexture);
            }
            SDL_FreeSurface(exitSurface);
        }
    }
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

    // Handle mouse clicks
    int mouseX, mouseY;
    Uint32 mouseState = SDL_GetMouseState(&mouseX, &mouseY);
    bool leftClick = mouseState & SDL_BUTTON(SDL_BUTTON_LEFT);

    if (leftClick) {
        if (startButton && startButton->IsClicked(mouseX, mouseY)) {
            nextState = GameState::PLAYING;
        } else if (exitButton && exitButton->IsClicked(mouseX, mouseY)) {
            nextState = GameState::GAME_OVER;
        }
    }

    prevUpPressed = upPressed;
    prevDownPressed = downPressed;
    prevSelectedPressed = enterPressed;
}

void MainMenuState::OnEnter()
{
    std::cout << "Entering Main Menu State" << std::endl;
    
    // Load fonts
    titleFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 48);
    if (!titleFont) {
        std::cerr << "Failed to load title font: " << TTF_GetError() << std::endl;
    }
    
    // Load menu font
    menuFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 24);
    if (!menuFont) {
        std::cerr << "Failed to load menu font: " << TTF_GetError() << std::endl;
    }
    
    // Create buttons
    startButton = new UIButton(350, 300, 100, 30); // x, y, width, height
    exitButton = new UIButton(350, 350, 100, 30); // x, y, width, height
}

void MainMenuState::OnExit()
{
    std::cout << "Exiting Main Menu State" << std::endl;
}

GameState MainMenuState::GetNextState() const
{
    return nextState;
}